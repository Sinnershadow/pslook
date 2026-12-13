#include "../include/injector.h"
#include "ps5/klog.h"

extern void pslook_inject_log(const char* fmt, ...);

int attached = false;
intptr_t remote_malloc = 0;
intptr_t remote_pthread_create = 0;
void* remote_pthread_join = NULL;
SCEFunctions sce_functions = {0};


int __attribute__((section(".stager_shellcode$1")))  stager(SCEFunctions* functions)
{
    pthread_t thread;
    functions->pthread_create_ptr(&thread, 0, (void *(*)(void *)) functions->elf_main, functions->payload_args);

    asm("int3");

    return 0;
}

//
// Just used to calculate stager size
//
int __attribute__((section(".stager_shellcode$2"))) stager_end()
{
    return 0;
}

//
// Poor man function size counter, temp stuff
//
uint32_t get_shellcode_size()
{
    return &stager_end - &stager;
}   


//
// Init all remote function pointers needed for injection
//
int init_remote_function_pointers(pid_t pid)
{
    if (!attached)
    {
        if (pt_attach(pid) < 0)
        {
            printf("Error attaching PID %d! aborting...\n", pid);
            return -1;
        }
    }

    char nid[12] = {0};
    //
    // Injector/loader specifics
    //
    nid_encode("malloc", nid);
    remote_malloc = pt_resolve(pid, nid);
    pslook_inject_log("inject_elf: resolve malloc nid=%s address=%p", nid, (void*)remote_malloc);

    nid_encode("pthread_create", nid);
    remote_pthread_create = pt_resolve(pid, nid);
    pslook_inject_log("inject_elf: resolve pthread_create nid=%s address=%p", nid, (void*)remote_pthread_create);

    nid_encode("nid_pthread_join", nid);
    remote_pthread_join = (void*) pt_resolve(pid, nid);
    pslook_inject_log("inject_elf: resolve nid_pthread_join nid=%s address=%p", nid, remote_pthread_join);

    //
    // Shellcode function pointers
    //
    nid_encode("sceKernelDebugOutText", nid);
    sce_functions.sceKernelDebugOutText = (void*) pt_resolve(pid, nid);
    pslook_inject_log("inject_elf: resolve sceKernelDebugOutText nid=%s address=%p", nid, sce_functions.sceKernelDebugOutText);

    sce_functions.pthread_create_ptr = (void*) remote_pthread_create;
    return (remote_malloc != 0 && remote_pthread_create != 0) ? 0 : -1;
}


int inject_elf(struct proc_ref* proc, void* elf)
{   
    klog_puts("[+] Elevating injector...[+]");

    pslook_inject_log("inject_elf: elevating injector credentials pid=%d",proc->pid);
    set_ucred_to_debugger();
    int status = true;
    uint64_t sce_ptr_mem;
    uint64_t shellcode_size = get_shellcode_size();

    pslook_inject_log("inject_elf: pt_attach begin pid=%d",proc->pid);
    if (pt_attach(proc->pid) < 0)
    {
        pslook_inject_log("inject_elf: pt_attach FAILED pid=%d target_errno=%d",proc->pid,pt_errno(proc->pid));
        klog_printf("Error attaching into PID: %d\n", proc->pid);
        status = false;
        goto exit;
    }

    klog_printf("[+] Attached to %d! [+]\n", proc->pid);
    pslook_inject_log("inject_elf: attached pid=%d",proc->pid);
    attached = true;

    pslook_inject_log("inject_elf: resolving remote functions pid=%d",proc->pid);
    if (init_remote_function_pointers(proc->pid) != 0) {
        pslook_inject_log("inject_elf: remote function resolution FAILED pid=%d",proc->pid);
        klog_puts("[-] Could not resolve target process functions [-]");
        status = false;
        goto detach;
    }

    pslook_inject_log("inject_elf: remote functions resolved pid=%d malloc=%p pthread_create=%p",
                      proc->pid,(void*)remote_malloc,(void*)remote_pthread_create);
    klog_printf("[+] Loading ELF on %d...[+]\n", proc->pid);
    pslook_inject_log("inject_elf: elfldr_load begin pid=%d",proc->pid);
    intptr_t entry = elfldr_load(proc->pid, (uint8_t*) elf);
    pslook_inject_log("inject_elf: elfldr_load result pid=%d entry=%p",proc->pid,(void*)entry);

    if (entry <= 0)
    {
        klog_printf("[-] Failed to load ELF! [-]\n");
        status = false;
        goto detach;
    }

    pslook_inject_log("inject_elf: preparing payload args pid=%d",proc->pid);
    intptr_t args = elfldr_payload_args(proc->pid);
    pslook_inject_log("inject_elf: payload args result pid=%d args=%p",proc->pid,(void*)args);
    if (args <= 0) {
        klog_puts("[-] Failed to prepare target payload arguments [-]");
        status = false;
        goto detach;
    }
    klog_printf("[+] ELF entrypoint: %#02lx [+]\n[+] Payload Args: %#02lx [+]\n", entry, args);

    //  
    // Copy shellcode thread parameters & boot code
    //
    sce_functions.elf_main = (void*) entry;
    sce_functions.payload_args = (void*) args;


    pslook_inject_log("inject_elf: allocating bootstrap pid=%d size=%llu",proc->pid,(unsigned long long)shellcode_size);
    uint64_t bootstrap = pt_mmap(proc->pid, 0, shellcode_size, PROT_READ|PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    pslook_inject_log("inject_elf: bootstrap address pid=%d address=%p",proc->pid,(void*)bootstrap);
    
    if (bootstrap <= 0)
    {
        klog_printf("Unable to allocate bootstrap code, injection aborted!\n");
        status = false;
        goto detach;
    } 

    //
    // Make it executable
    //
    pslook_inject_log("inject_elf: preparing bootstrap executable pid=%d",proc->pid);
    if (kernel_mprotect(proc->pid, bootstrap, shellcode_size, PROT_EXEC|PROT_WRITE|PROT_READ) != 0 ||
        pt_copyin(proc->pid, stager, bootstrap, shellcode_size) != 0) {
        pslook_inject_log("inject_elf: bootstrap mprotect/copyin FAILED pid=%d",proc->pid);
        klog_puts("[-] Failed to prepare executable bootstrap [-]");
        status = false;
        goto detach;
    }

    klog_printf("[+] Bootstrap code allocated at %#02lx [+]\n", bootstrap);
    //
    // Write the sce functions data
    //
    sce_ptr_mem = pt_mmap(proc->pid, 0, sizeof(sce_functions), PROT_READ|PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (sce_ptr_mem <= 0 ||
        pt_copyin(proc->pid, &sce_functions, sce_ptr_mem, sizeof(SCEFunctions)) != 0) {
        klog_puts("[-] Failed to write bootstrap parameters [-]");
        status = false;
        goto detach;
    }

    klog_puts("[+] Triggering entrypoint... [+]");
    //
    // Call until hit a breakpoint
    //
    pslook_inject_log("inject_elf: invoking bootstrap pid=%d bootstrap=%p params=%p",
                      proc->pid,(void*)bootstrap,(void*)sce_ptr_mem);
    if (pt_call2(proc->pid, bootstrap, sce_ptr_mem) < 0) {
        pslook_inject_log("inject_elf: pt_call2 FAILED pid=%d target_errno=%d",proc->pid,pt_errno(proc->pid));
        klog_puts("[-] Failed to start injected payload [-]");
        status = false;
    } else {
        pslook_inject_log("inject_elf: pt_call2 returned pid=%d",proc->pid);
    }

detach:
    pslook_inject_log("inject_elf: detaching pid=%d",proc->pid);
    const int detach_rc=pt_detach(proc->pid, 0);
    pslook_inject_log("inject_elf: detach result pid=%d rc=%d target_errno=%d",proc->pid,detach_rc,pt_errno(proc->pid));

    klog_puts("[+] ELF injection finished! [+]");

    klog_puts("[+] Detached [+]");
exit:
    return status;

}

//
// We can't stuck sceshellui for too long or the system will kill it's process, so we will load the library in a separated thread
//

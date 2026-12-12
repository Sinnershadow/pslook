#include "../include/injector.h"
#include "ps5/klog.h"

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
    nid_encode("pthread_create", nid);
    remote_pthread_create = pt_resolve(pid, nid);
    nid_encode("nid_pthread_join", nid);
    remote_pthread_join = (void*) pt_resolve(pid, nid);

    //
    // Shellcode function pointers
    //
    nid_encode("sceKernelDebugOutText", nid);
    sce_functions.sceKernelDebugOutText = (void*) pt_resolve(pid, nid);
    sce_functions.pthread_create_ptr = (void*) remote_pthread_create;
    return (remote_malloc != 0 && remote_pthread_create != 0) ? 0 : -1;
}


int inject_elf(struct proc_ref* proc, void* elf)
{   
    klog_puts("[+] Elevating injector...[+]");

    set_ucred_to_debugger();
    int status = true;
    uint64_t sce_ptr_mem;
    uint64_t shellcode_size = get_shellcode_size();

    if (pt_attach(proc->pid) < 0)
    {
        klog_printf("Error attaching into PID: %d\n", proc->pid);
        status = false;
        goto exit;
    }

    klog_printf("[+] Attached to %d! [+]\n", proc->pid);
    attached = true;

    if (init_remote_function_pointers(proc->pid) != 0) {
        klog_puts("[-] Could not resolve target process functions [-]");
        status = false;
        goto detach;
    }

    klog_printf("[+] Loading ELF on %d...[+]\n", proc->pid);
    intptr_t entry = elfldr_load(proc->pid, (uint8_t*) elf);

    if (entry <= 0)
    {
        klog_printf("[-] Failed to load ELF! [-]\n");
        status = false;
        goto detach;
    }

    intptr_t args = elfldr_payload_args(proc->pid);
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


    uint64_t bootstrap = pt_mmap(proc->pid, 0, shellcode_size, PROT_READ|PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    
    if (bootstrap <= 0)
    {
        klog_printf("Unable to allocate bootstrap code, injection aborted!\n");
        status = false;
        goto detach;
    } 

    //
    // Make it executable
    //
    if (kernel_mprotect(proc->pid, bootstrap, shellcode_size, PROT_EXEC|PROT_WRITE|PROT_READ) != 0 ||
        pt_copyin(proc->pid, stager, bootstrap, shellcode_size) != 0) {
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
    if (pt_call2(proc->pid, bootstrap, sce_ptr_mem) < 0) {
        klog_puts("[-] Failed to start injected payload [-]");
        status = false;
    }

detach:
    pt_detach(proc->pid, 0);

    klog_puts("[+] ELF injection finished! [+]");

    klog_puts("[+] Detached [+]");
exit:
    return status;

}

//
// We can't stuck sceshellui for too long or the system will kill it's process, so we will load the library in a separated thread
//

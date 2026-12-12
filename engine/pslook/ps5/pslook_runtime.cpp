#include <ps5/kernel.h>
#include <sys/types.h>
#include <unistd.h>
#include <cstdint>

extern "C" int get_module_handle(pid_t pid,const char* basename) {
    unsigned int handle=0;
    if(kernel_dynlib_handle(pid,basename,&handle)!=0)return -1;
    return static_cast<int>(handle);
}

extern "C" uintptr_t set_proc_authid(pid_t pid,uintptr_t new_authid) {
    const auto previous=kernel_get_ucred_authid(pid);
    if(previous==0)return 0;
    if(kernel_set_ucred_authid(pid,static_cast<std::uint64_t>(new_authid))!=0)return 0;
    return static_cast<uintptr_t>(previous);
}

extern "C" uintptr_t set_ucred_to_ptrace(void) {
    return set_proc_authid(getpid(),static_cast<uintptr_t>(0x4800000000010003ULL));
}

extern "C" int sceKernelDebugOutText(int,const char*) { return 0; }

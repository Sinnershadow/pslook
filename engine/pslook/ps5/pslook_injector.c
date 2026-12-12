#include "third_party/nines/include/injector.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

extern void pslook_inject_log(const char* fmt, ...);

bool Inject_Toolbox(int pid,uint8_t* elf) {
    pslook_inject_log("Inject_Toolbox entered pid=%d elf=%p",pid,(void*)elf);
    if(pid<=1 || elf==NULL) {
        pslook_inject_log("Inject_Toolbox rejected invalid arguments pid=%d elf=%p",pid,(void*)elf);
        return false;
    }
    struct proc_ref* target=get_proc_by_pid(pid);
    if(target==NULL) {
        pslook_inject_log("get_proc_by_pid failed pid=%d",pid);
        return false;
    }
    pslook_inject_log("target proc_ref allocated pid=%d ref=%p",pid,(void*)target);
    const bool ok=inject_elf(target,elf)!=0;
    pslook_inject_log("inject_elf finished pid=%d result=%s",pid,ok?"true":"false");
    free(target);
    return ok;
}

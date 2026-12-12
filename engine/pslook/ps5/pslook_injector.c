#include "third_party/nines/include/injector.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

bool Inject_Toolbox(int pid,uint8_t* elf) {
    if(pid<=1 || elf==NULL)return false;
    struct proc* target=get_proc_by_pid(pid);
    if(target==NULL)return false;
    const bool ok=inject_elf(target,elf)!=0;
    free(target);
    return ok;
}

int sceKernelDebugOutText(int channel,const char* text) {
    (void)channel; (void)text; return 0;
}

#include "third_party/nines/include/injector.h"
#include <cstdint>
#include <cstdlib>

extern "C" bool Inject_Toolbox(int pid,std::uint8_t* elf) {
    if(pid<=1 || elf==nullptr)return false;
    struct proc* target=get_proc_by_pid(pid);
    if(target==nullptr)return false;
    const bool ok=inject_elf(target,elf)!=0;
    std::free(target);
    return ok;
}

#include "detour.h"
#include "third_party/hde64/hde64.h"
#include <ps5/kernel.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdint>
#include <cstring>
#include <limits>

namespace {
constexpr std::size_t kPage = 0x4000;
constexpr std::size_t kPatchSize = 16;
constexpr std::size_t kJumpSize = 14;
struct alignas(16) PatchBlock { std::uint64_t lo, hi; };
static_assert(sizeof(PatchBlock) == 16);

std::uintptr_t page_down(std::uintptr_t p) { return p & ~(static_cast<std::uintptr_t>(kPage)-1); }

bool make_rwx(std::uintptr_t address, std::size_t size) {
    const auto start=page_down(address);
    const auto end=page_down(address+size-1)+kPage;
    return kernel_mprotect(getpid(), static_cast<intptr_t>(start),
        static_cast<size_t>(end-start), PROT_READ|PROT_WRITE|PROT_EXEC)==0;
}

std::size_t imm_size(const hde64s& h) {
    std::size_t n=0;
    if(h.flags&F_IMM8)n+=1;
    if(h.flags&F_IMM16)n+=2;
    if(h.flags&F_IMM32)n+=4;
    if(h.flags&F_IMM64)n+=8;
    return n;
}

bool is_rip_relative(const hde64s& h) {
    return (h.flags&F_MODRM) && !(h.flags&F_SIB) &&
           h.modrm_mod==0 && h.modrm_rm==5 && h.p_67==0;
}

void absolute_jump(std::uint8_t* out, std::uintptr_t destination) {
    const std::uint8_t op[6]={0xff,0x25,0,0,0,0};
    std::memcpy(out,op,sizeof(op));
    const std::uint64_t address=destination;
    std::memcpy(out+6,&address,sizeof(address));
}

bool atomic_patch(std::uintptr_t address,const std::uint8_t expected_bytes[16],
                  const std::uint8_t desired_bytes[16]) {
    if(address%16)return false;
    PatchBlock expected{},desired{};
    std::memcpy(&expected,expected_bytes,16);
    std::memcpy(&desired,desired_bytes,16);
    unsigned char exchanged=0;
    auto* target=reinterpret_cast<volatile PatchBlock*>(address);
    __asm__ volatile("lock; cmpxchg16b %1; sete %0"
        : "=q"(exchanged), "+m"(*target), "+a"(expected.lo), "+d"(expected.hi)
        : "b"(desired.lo), "c"(desired.hi) : "cc","memory");
    return exchanged!=0;
}
}

bool InstallDetour(std::uint64_t target, void* destination, void** original) {
    if(!target || !destination || !original || (target%16)!=0)return false;
    *original=nullptr;
    auto* source=reinterpret_cast<std::uint8_t*>(target);
    if(!make_rwx(target,64))return false;

    std::size_t stolen=0;
    hde64s decoded{};
    while(stolen<kPatchSize) {
        const auto n=hde64_disasm(source+stolen,&decoded);
        if(!n || (decoded.flags&F_ERROR))return false;
        if(decoded.flags&F_RELATIVE)return false; // fail closed; never relocate an unknown branch
        stolen+=n;
        if(stolen>64)return false;
    }

    auto* trampoline=static_cast<std::uint8_t*>(
        mmap(reinterpret_cast<void*>(page_down(target)),kPage,
             PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
    if(trampoline==MAP_FAILED)return false;
    const auto tramp_addr=reinterpret_cast<std::uintptr_t>(trampoline);
    if(tramp_addr>target ? tramp_addr-target>0x7fffffffULL : target-tramp_addr>0x7fffffffULL) {
        munmap(trampoline,kPage);
        return false;
    }

    std::memcpy(trampoline,source,stolen);
    std::size_t off=0;
    while(off<stolen) {
        hde64s h{};
        const auto n=hde64_disasm(source+off,&h);
        if(!n || (h.flags&F_ERROR)){munmap(trampoline,kPage);return false;}
        if(is_rip_relative(h)) {
            const auto imm=imm_size(h);
            if(h.len<imm+4){munmap(trampoline,kPage);return false;}
            const auto disp_off=off+h.len-imm-4;
            std::int32_t old_disp=0;
            std::memcpy(&old_disp,trampoline+disp_off,4);
            const auto abs_target=static_cast<std::int64_t>(target+off+h.len)+old_disp;
            const auto new_disp=abs_target-static_cast<std::int64_t>(tramp_addr+off+h.len);
            if(new_disp<std::numeric_limits<std::int32_t>::min() ||
               new_disp>std::numeric_limits<std::int32_t>::max()) {
                munmap(trampoline,kPage);return false;
            }
            const auto d=static_cast<std::int32_t>(new_disp);
            std::memcpy(trampoline+disp_off,&d,4);
        }
        off+=n;
    }
    absolute_jump(trampoline+stolen,target+stolen);
    if(kernel_mprotect(getpid(),reinterpret_cast<intptr_t>(trampoline),kPage,
                       PROT_READ|PROT_EXEC)!=0) {
        munmap(trampoline,kPage);return false;
    }

    std::uint8_t before[16],after[16];
    std::memcpy(before,source,16);
    std::memset(after,0x90,sizeof(after));
    absolute_jump(after,reinterpret_cast<std::uintptr_t>(destination));
    if(!atomic_patch(target,before,after)) {
        munmap(trampoline,kPage);return false;
    }
    (void)kernel_mprotect(getpid(),static_cast<intptr_t>(page_down(target)),kPage,
                          PROT_READ|PROT_EXEC);
    *original=trampoline;
    return true;
}

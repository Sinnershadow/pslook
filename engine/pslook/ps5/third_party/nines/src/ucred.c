#include "../include/ucred.h"

#include <string.h>

#define UCRED_BACKUP_SIZE 0x200

/* Use PS5 Payload SDK accessors instead of local fixed ucred member offsets. */
void set_ucred_to_debugger() {
    const pid_t self = getpid();
    if (kernel_get_ucred_authid(self) != 0)
        (void)kernel_set_ucred_authid(self, PTRACE_AUTHID);
}

uint8_t* jailbreak_process(pid_t pid) {
    const uintptr_t ucred = kernel_get_proc_ucred(pid);
    if (ucred == 0) return NULL;

    uint8_t* backup = (uint8_t*)malloc(UCRED_BACKUP_SIZE);
    if (backup == NULL) return NULL;
    if (kernel_copyout((intptr_t)ucred, backup, UCRED_BACKUP_SIZE) != 0) {
        free(backup);
        return NULL;
    }

    uint8_t caps[16];
    uint8_t attrs[32];
    memset(caps, 0xff, sizeof(caps));
    memset(attrs, 0, sizeof(attrs));
    attrs[0] = 0x80;

    (void)kernel_set_ucred_uid(pid, 0);
    (void)kernel_set_ucred_ruid(pid, 0);
    (void)kernel_set_ucred_svuid(pid, 0);
    (void)kernel_set_ucred_rgid(pid, 0);
    (void)kernel_set_ucred_caps(pid, caps);
    (void)kernel_set_ucred_attrs(pid, attrs);
    return backup;
}

void jail_process(pid_t pid, uint8_t* old_ucred) {
    if (old_ucred == NULL) return;
    const uintptr_t ucred = kernel_get_proc_ucred(pid);
    if (ucred != 0)
        (void)kernel_copyin(old_ucred, (intptr_t)ucred, UCRED_BACKUP_SIZE);
}

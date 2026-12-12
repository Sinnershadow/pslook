#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>

#include "../include/proc.h"

static struct proc_ref* make_proc_ref(pid_t pid) {
    struct proc_ref* result = (struct proc_ref*)calloc(1, sizeof(*result));
    if (result != NULL) result->pid = pid;
    return result;
}

/* Return a PID reference, not a copied kernel struct. Process names come
 * from KERN_PROC; kernel_get_proc() uses the SDK's firmware-aware offsets. */
struct proc_ref* find_proc_by_name(const char* proc_name) {
    if (proc_name == NULL || proc_name[0] == '\0') return NULL;

    int mib[] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 };
    size_t bytes = 0;
    if (sysctl(mib, 4, NULL, &bytes, NULL, 0) != 0 || bytes == 0) return NULL;

    struct kinfo_proc* entries = (struct kinfo_proc*)malloc(bytes);
    if (entries == NULL) return NULL;
    if (sysctl(mib, 4, entries, &bytes, NULL, 0) != 0) {
        free(entries);
        return NULL;
    }

    struct proc_ref* result = NULL;
    const size_t count = bytes / sizeof(*entries);
    for (size_t i = 0; i < count; ++i) {
        if (strncmp(entries[i].ki_comm, proc_name, sizeof(entries[i].ki_comm)) == 0) {
            const pid_t pid = entries[i].ki_pid;
            if (kernel_get_proc(pid) != 0) result = make_proc_ref(pid);
            break;
        }
    }
    free(entries);
    return result;
}

struct proc_ref* get_proc_by_pid(pid_t pid) {
    if (pid <= 1 || kernel_get_proc(pid) == 0) return NULL;
    return make_proc_ref(pid);
}

void list_proc_modules(struct proc_ref* proc) {
    if (proc == NULL || proc->pid <= 1) return;
    size_t count = 0;
    if (syscall(SYS_dl_get_list, proc->pid, NULL, 0, &count) != 0 || count == 0) return;

    uintptr_t* handles = (uintptr_t*)calloc(count, sizeof(uintptr_t));
    if (handles == NULL) return;
    if (syscall(SYS_dl_get_list, proc->pid, handles, count, &count) == 0) {
        for (size_t i = 0; i < count; ++i) {
            module_info_t info;
            bzero(&info, sizeof(info));
            if (syscall(SYS_dl_get_info_2, proc->pid, 1, handles[i], &info) == 0)
                printf("%s - %#02lx\n", info.filename, (unsigned long)info.init);
        }
    }
    free(handles);
}

module_info_t* get_module_handle(pid_t pid, const char* module_name) {
    if (pid <= 1 || module_name == NULL) return NULL;
    size_t count = 0;
    if (syscall(SYS_dl_get_list, pid, NULL, 0, &count) != 0 || count == 0) return NULL;

    uintptr_t* handles = (uintptr_t*)calloc(count, sizeof(uintptr_t));
    module_info_t* info = (module_info_t*)calloc(1, sizeof(module_info_t));
    if (handles == NULL || info == NULL) {
        free(handles);
        free(info);
        return NULL;
    }

    if (syscall(SYS_dl_get_list, pid, handles, count, &count) == 0) {
        for (size_t i = 0; i < count; ++i) {
            bzero(info, sizeof(*info));
            if (syscall(SYS_dl_get_info_2, pid, 1, handles[i], info) == 0 &&
                strcmp(info->filename, module_name) == 0) {
                free(handles);
                return info;
            }
        }
    }
    free(handles);
    free(info);
    return NULL;
}

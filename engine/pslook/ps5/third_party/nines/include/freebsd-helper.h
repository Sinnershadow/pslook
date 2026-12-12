#ifndef __FREEBSD_HELPER_H__
#define __FREEBSD_HELPER_H__
#pragma once

#include <stdint.h>
#include <sys/types.h>

/* Userspace PID reference only; this is not a mirror of kernel struct proc.
 * The old p_comm field was fixed at a 4.03-specific offset. */
struct proc {
    pid_t pid;
};

#endif

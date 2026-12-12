#ifndef __FREEBSD_HELPER_H__
#define __FREEBSD_HELPER_H__
#pragma once

#include <stdint.h>
#include <sys/types.h>

/* Small userspace handle passed through libNineS. Not a kernel struct proc. */
struct proc_ref {
    pid_t pid;
};

#endif

#ifndef MAIN_H
#define MAIN_H

#include "types.h"

#define KiB(v) (v * 1024)

#define QUF_rdev    0b00000001
#define QUF_ndev    0b00000010
#define QUF_dev     0b00000011
#define QUF_drllf   0b00000100
#define QUF_drllfwc 0b00001000
#define flag(fl) (flags & QUF_##fl)
#define log(fl, msg, ...) if (flag(fl)) printf("\n[" #fl "] " msg "\n", ##__VA_ARGS__);
extern uint8 flags;

void throwError(const int state, const char* s, ...);

#endif

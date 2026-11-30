#ifndef _ellipsis_h
#define _ellipsis_h

#include "kernel.h"

extern CKernel *_pKernel;

inline CKernel *GetKernelP() { return _pKernel; }

void PrintF(const char *fmt, ...);
#endif

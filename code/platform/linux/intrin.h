#pragma once
#include "windows.h"

#if !defined(__x86_64__) && !defined(__i386__)
// Processors other than x86 have no CPUID; report vendor and family as unavailable.
static inline void __cpuid(int regs[4], int)
{
	regs[0] = regs[1] = regs[2] = regs[3] = 0;
}
#endif

#if !defined(__x86_64__) && !defined(__i386__)
#include <time.h>
// No cycle counter is read; the value counts nanoseconds, so a frequency estimate from it reads 1 GHz.
static inline unsigned long long __rdtsc(void)
{
	timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (unsigned long long)now.tv_sec * 1000000000ull + (unsigned long long)now.tv_nsec;
}
#endif

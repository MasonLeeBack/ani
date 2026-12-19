#pragma once

#ifdef ANI_WIN32

// Windows port: replaces the kernel and XDK headers.
#include "win32/ani_win32.h"

#define WRITE_COMBINED(pv) ((void*)(pv))

#else // ANI_WIN32

// The write-combined alias of a contiguous memory address.
#define WRITE_COMBINED(pv) ((void*)((DWORD)(pv) | 0xf0000000))

#ifdef STARTUPANIMATION

#pragma code_seg("INIT")
#pragma data_seg("INIT_RW")
#pragma bss_seg("INIT_RW")
#pragma const_seg("INIT_RD")

extern "C"
{
    #include <ntos.h>
    #include <nturtl.h>
};

#endif // STARTUPANIMATION

#include <xtl.h>
#include <xgraphics.h>

#endif // ANI_WIN32

#include <stdio.h>

// bs_app.cpp. Nothing is freed until the animation ends.
void* MemAlloc(size_t Size);
#ifdef STARTUPANIMATION
void* MemAllocContiguous(size_t Size, DWORD Alignment);
#endif // STARTUPANIMATION

#include "bs_math.h"

#include "globals.h"

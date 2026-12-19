/*

File name: animate.c

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#pragma code_seg("INIT")
#pragma data_seg("INIT_RW")
#pragma const_seg("INIT_RD")

#include <ntos.h>

// The kernel discards INIT after startup, so everything goes there.
#pragma comment(linker, "/merge:INIT_RD=INIT")
#pragma comment(linker, "/merge:INIT_RW=INIT")

// The animation is always linked in, to keep it building; this decides whether it runs.
BOOL gBootAnimation_DoAnimation = TRUE;

VOID AnipRunAnimation(VOID);
VOID AniStartAnimation2(VOID);
VOID AniTerminateAnimation2(VOID);

HANDLE g_hThread;       // the animation thread

// Starts the animation on a background thread and returns immediately.
VOID AniStartAnimation(VOID)
{
    if (gBootAnimation_DoAnimation)
        AniStartAnimation2();
}

// Blocks until the animation has finished.
VOID AniTerminateAnimation(VOID)
{
    if (gBootAnimation_DoAnimation)
        AniTerminateAnimation2();
}

VOID AnipStartAnimationThread(PKSTART_ROUTINE StartRoutine, PVOID StartContext)
{
    __try
    {
        AnipRunAnimation();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        ASSERT(FALSE);
    }

    PsTerminateSystemThread(STATUS_SUCCESS);
}

VOID AniStartAnimation2(VOID)
{
    NTSTATUS Status;

    Status = PsCreateSystemThreadEx(&g_hThread, 0, 0x4000, 0, NULL, NULL, NULL,
                                    FALSE, FALSE, AnipStartAnimationThread);
    if (!NT_SUCCESS(Status))
        g_hThread = NULL;
}

VOID AniTerminateAnimation2(VOID)
{
    if (g_hThread)
    {
        NtWaitForSingleObjectEx(g_hThread, UserMode, FALSE, NULL);
        NtClose(g_hThread);
        g_hThread = NULL;
    }
}

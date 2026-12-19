/*

File name: bs_prand.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_prand.h"

// Returns a value in [0, scale).
int BsQRand::Rand(int scale)
{
#ifdef ANI_WIN32
    seed = (int)(_rotr((DWORD)seed, 13) - ((DWORD)seed - 11));
    return (int)(((ULONGLONG)(DWORD)seed * (DWORD)scale) >> 32);
#else
    __asm
    {
        mov edi, this
        mov eax, [edi]
        mov ebx, eax
        ror eax, 13
        sub ebx, 11
        sub eax, ebx
        mov [edi], eax
        mul scale
        mov eax, edx
    }
#endif
}

int BsQRand::Rand()
{
#ifdef ANI_WIN32
    seed = (int)(_rotr((DWORD)seed, 13) - ((DWORD)seed - 11));
    return seed;
#else
    __asm
    {
        mov edi, this
        mov eax, [edi]
        mov ebx, eax
        ror eax, 13
        sub ebx, 11
        sub eax, ebx
        mov [edi], eax
    }
#endif
}

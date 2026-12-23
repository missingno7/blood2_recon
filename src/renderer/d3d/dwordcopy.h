#ifndef DWORDCOPY_H
#define DWORDCOPY_H

// Copy count DWORDs into the vertex queue. Shogo Mac retains DWordCopy at 0x1525b4 and 0x15afd8.
inline void DWordCopy(void *pDest, void *pSrc, uint32 count)
{
    __asm
    {
        mov ecx, count
        mov edi, pDest
        mov esi, pSrc
        repne movsd
    }
}

#endif

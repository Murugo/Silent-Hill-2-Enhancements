/**
* Copyright (C) 2026 Murugo
*
* This software is  provided 'as-is', without any express  or implied  warranty. In no event will the
* authors be held liable for any damages arising from the use of this software.
* Permission  is granted  to anyone  to use  this software  for  any  purpose,  including  commercial
* applications, and to alter it and redistribute it freely, subject to the following restrictions:
*
*   1. The origin of this software must not be misrepresented; you must not claim that you  wrote the
*      original  software. If you use this  software  in a product, an  acknowledgment in the product
*      documentation would be appreciated but is not required.
*   2. Altered source versions must  be plainly  marked as such, and  must not be  misrepresented  as
*      being the original software.
*   3. This notice may not be removed or altered from any source distribution.
*/

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "Patches.h"
#include "Common\Utils.h"
#include "Logging\Logging.h"

// Variables for ASM
void* jmpScrapeSfxReturnAddr = nullptr;

bool IsPyramidHeadInWater(DWORD* en_data)
{
    if (GetRoomID() != R_APT_W_STAIRCASE_N) return false;
    
    const DWORD* scp = (DWORD*)*(en_data + 8);
    const float yPos = *(float*)(scp + 8);
    return yPos > -1500.0f;
}

__declspec(naked) void __stdcall ScrapeSfxASM()
{
    __asm
    {
        push esi
        call IsPyramidHeadInWater
        add esp, 0x04
        test al, al
        jz ExitASM
        pop edi
        ret

    ExitASM:
        fld dword ptr ds : [esi + 0x90]
        jmp jmpScrapeSfxReturnAddr
    }
}

// Silences knife scraping SFX when Pyramid Head enters the water in the apartments stairwell.
void PatchPyramidHeadSfx()
{
    constexpr BYTE ScrapeSfxSearchBytes[]{ 0x83, 0xC4, 0x04, 0x66, 0x85, 0xC0, 0xB9, 0xC0, 0x12, 0x00, 0x00 };
    const DWORD ScrapeSfxInjectAddr = SearchAndGetAddresses(0x004BEEA8, 0x004BF158, 0x004BEA18, ScrapeSfxSearchBytes, sizeof(ScrapeSfxSearchBytes), 0x7F, __FUNCTION__);
    if (!ScrapeSfxInjectAddr)
    {
        Logging::Log() << __FUNCTION__ << " Error: failed to find pointer address!";
        return;
    }
    jmpScrapeSfxReturnAddr = (void*)(ScrapeSfxInjectAddr + 0x06);

    Logging::Log() << "Patching Pyramid Head SFX...";
    WriteJMPtoMemory((BYTE*)ScrapeSfxInjectAddr, *ScrapeSfxASM, 0x06);
}

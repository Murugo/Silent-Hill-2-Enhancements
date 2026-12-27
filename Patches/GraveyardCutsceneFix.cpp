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
#include <algorithm>
#include "Patches.h"
#include "Common\Settings.h"
#include "Common\Utils.h"
#include "Logging\Logging.h"

// Variables for ASM
void* ActorPosYAddr;

__declspec(naked) void __stdcall GraveyardCutsceneASM()
{
    __asm
    {
        call GetRoomID
        cmp eax, R_FOREST_CEMETERY
        jne ExitASM

        mov eax, dword ptr ds : [ActorPosYAddr]
        lea ecx, [esi + esi * 0x04]
        fld dword ptr ds : [eax + ecx * 0x04]
        fadd dword ptr ds : [graveyard_cutscene_actor_y_offs]
        fstp dword ptr ds : [eax + ecx * 0x04]

    ExitASM:
        ret
    }
}

// Adjusts the Y position of actors during cutscenes in the graveyard.
void PatchGraveyardCutsceneFix()
{
    constexpr BYTE SearchBytes[]{ 0x89, 0x5C, 0x24, 0x10, 0xD9, 0x44, 0x24, 0x10, 0xD8, 0x81 };
    const DWORD InjectAddr = SearchAndGetAddresses(0x004A016A, 0x004A041A, 0x0049FCDA, SearchBytes, sizeof(SearchBytes), 0x46, __FUNCTION__);
    if (!InjectAddr)
    {
        Logging::Log() << __FUNCTION__ << " Error: failed to find memory address!";
        return;
    }
    ActorPosYAddr = (void*)(*(DWORD*)(InjectAddr - 0x36) - 0x04);

    Logging::Log() << "Patching Graveyard Cutscene Fix...";
    WriteJMPtoMemory((BYTE*)InjectAddr, *GraveyardCutsceneASM, 0x05);
}

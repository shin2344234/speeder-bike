#pragma once
#include <cstdint>

// Byte patterns and layouts for Crimson Desert exe 1.0.0.3732 (Steam build
// 26776744, 19 November 2026). 3732 is 3663's code moved: every pattern
// below still finds one hit and the offsets hold, and only the fixed
// addresses changed (patch-dlc/catalog/3732/speeder-bike.md). Before that,
// exe 1.0.0.3663 (13 November 2026). 3424, 3446, 3460, 3462, 3479, 3527 and 3576 are 3392's code moved: every
// function the plugin uses compares equal once addresses are masked
// (patch-dlc/work/speeder-bike/3392/tools/relocate.py and asmdiff.py), so
// the offsets in the comments below are still 3392's unless they say 3424.
// 3663 recompiled the server's hire and the client's call check (registers
// and stack slots only) and renumbered the request ids.
// 2976 offsets are the exe before the DLC, kept where they explain a find;
// patch-dlc/catalog/3392 has the evidence.
// Each says what it finds and where it was on this exe; the plugin always
// searches and never trusts the offset. private/KNOWLEDGE.md has the story
// behind each one.

namespace bm::sig
{
    // Where each hooked entry is on exe 1.0.0.4014, for farhook::Locate:
    // Broomy.asi hooks the same entries first, and a pattern that starts at
    // an entry no longer matches once a hook is on it. 3663's and 3576's in
    // comments. On 3732 with the 3663 values, Broomy hid the patterns and
    // the stale addresses held no jump, so the speeder was not served.
    inline constexpr uintptr_t kRva_LoaderFindSource = 0x15A3BF0;     // 0x1579290 on 3850, 0x15793A0 on 3840, 0x14F06D0 on 3732
    inline constexpr uintptr_t kRva_LoaderIndexOf = 0x15A5190;         // 0x157A830 on 3850, 0x157A940 on 3840, 0x14F1C70 on 3732
    inline constexpr uintptr_t kRva_LoaderExists = 0x15A5200;          // 0x157A8A0 on 3850, 0x157A9B0 on 3840, 0x14F1CE0 on 3732
    inline constexpr uintptr_t kRva_ResourceRead = 0x15A3E90;          // 0x1579530 on 3850, 0x1579640 on 3840, 0x14F0970 on 3732
    inline constexpr uintptr_t kRva_AppearanceLoad = 0x27B0BD0;        // 0x2790640 on 3850, 0x2790750 on 3840, 0x26A0E30 on 3732
    inline constexpr uintptr_t kRva_SendRequest = 0x3BB7A0;            // 0x3B52C0 on 3850 and 3840, 0x3A9D70 on 3732
    inline constexpr uintptr_t kRva_ServerHire = 0x301DA00;            // 0x3000B00 on 3850, 0x3000BF0 on 3840, 0x2EBBF00 on 3732
    // Each also has its 3999, 3850, 3840 and 3732 addresses below, kept for those builds.
    inline constexpr uintptr_t kRva3999_LoaderFindSource = 0x15A3B20, kRva3999_LoaderIndexOf = 0x15A50C0,
                               kRva3999_LoaderExists = 0x15A5130, kRva3999_ResourceRead = 0x15A3DC0,
                               kRva3999_AppearanceLoad = 0x27B0B00, kRva3999_SendRequest = 0x3BB7A0,
                               kRva3999_ServerHire = 0x301D930, kRva3999_ServerMoveHandler = 0x2DAE090;
    inline constexpr uintptr_t kRva3850_LoaderFindSource = 0x1579290, kRva3850_LoaderIndexOf = 0x157A830,
                               kRva3850_LoaderExists = 0x157A8A0, kRva3850_ResourceRead = 0x1579530,
                               kRva3850_AppearanceLoad = 0x2790640, kRva3850_SendRequest = 0x3B52C0,
                               kRva3850_ServerHire = 0x3000B00, kRva3850_ServerMoveHandler = 0x2D901A0;
    inline constexpr uintptr_t kRva3840_LoaderFindSource = 0x15793A0, kRva3840_LoaderIndexOf = 0x157A940,
                               kRva3840_LoaderExists = 0x157A9B0, kRva3840_ResourceRead = 0x1579640,
                               kRva3840_AppearanceLoad = 0x2790750, kRva3840_SendRequest = 0x3B52C0,
                               kRva3840_ServerHire = 0x3000BF0, kRva3840_ServerMoveHandler = 0x2D90290;
    inline constexpr uintptr_t kRva3732_LoaderFindSource = 0x14F06D0, kRva3732_LoaderIndexOf = 0x14F1C70,
                               kRva3732_LoaderExists = 0x14F1CE0, kRva3732_ResourceRead = 0x14F0970,
                               kRva3732_AppearanceLoad = 0x26A0E30, kRva3732_SendRequest = 0x3A9D70,
                               kRva3732_ServerHire = 0x2EBBF00, kRva3732_ServerMoveHandler = 0x2C57D00;
    inline constexpr uintptr_t kRva_ServerMoveHandler = 0x2DAE160;     // 0x2D901A0 on 3850, 0x2D90290 on 3840, 0x2C57D00 on 3732

    // ---- Files -------------------------------------------------------------

    // pa::ResourceLoader (vtable +0x5AAA630). Slot 3 (+0x14A93F0) finds the
    // pack source for a path. Slot 14 (+0x14AAA00) checks that one exists,
    // as slot 13 did on 2976; 3392 put a copy at slot 13 (+0x14AA990) that
    // returns the source's index, -1 for none. Both take (loader, path),
    // neither calls the other, and which one the game's callers use is not
    // known, so gamefile hooks all three. The two share their first 51
    // bytes; the jne after the test tells them apart, and the index-of
    // returns -1 through eax (B8) where the existence check sets ebx (BB).
    inline constexpr const char* kSig_LoaderFindSource =
        "48 89 5C 24 18 48 89 54 24 10 55 56 57 41 56 41 57 48 81 EC 90 00 00 00 41 8B E9 4D";
    inline constexpr const char* kSig_LoaderExists =
        "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 33 DB 48 8B F2 48 8B F9 39 59 18 76 20 0F 1F 40 00 "
        "48 8B 47 10 48 8B D6 48 8B 0C D8 48 8B 01 FF 50 ?? 84 C0 75 0C";
    inline constexpr const char* kSig_LoaderIndexOf =
        "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 33 DB 48 8B F2 48 8B F9 39 59 18 76 20 0F 1F 40 00 "
        "48 8B 47 10 48 8B D6 48 8B 0C D8 48 8B 01 FF 50 ?? 84 C0 75 1C FF C3 3B 5F 18 72 E4 B8 FF FF FF FF";

    // Read, slot 8 (+0x14A9690): (loader, path, buffer, name, u32, u32, u32
    // flags). It finds the source and has it fill the buffer. The path is an
    // engine string: a pointer to a string object whose first field is the
    // char*. Static tables, string tables, UI xml and character
    // descriptions all come through here.
    inline constexpr const char* kSig_ResourceRead =
        "48 89 5C 24 08 57 48 83 EC 40 49 8B D9 49 8B F8 44 8B 8C 24 80 00 00 00 4C 8B C2 48 8D 54 24 30 "
        "E8 ?? ?? ?? ?? 90 48 8B 54 24 30 48 85 D2 74 ?? 48 8B 4A 20";

    // The engine path the table loader hands Read: +0x149F7E0 builds one
    // from a C string (path out, char*, u8 0), +0x3E5120 releases it. The
    // release pattern also matches +0x4F3930, the release of another string
    // type, so the one taken is the one whose empty-string global (the lea
    // at +0x15, +0x6E92D20) is the builder's (the lea at +0x27).
    inline constexpr const char* kSig_MakePath =
        "48 8B C4 48 89 58 18 48 89 48 08 55 56 57 41 54 41 55 41 56 41 57 48 81 EC 40 01 00 00 45 0F B6 C8 4C 8B C2 "
        "4C 8B F1";
    inline constexpr const char* kSig_ReleasePath =
        "48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 48 8B F9 48 8B 19 48 8D 35 ?? ?? ?? ?? 48 3B DE 74 ?? 8B 43 10 "
        "85 C0 78";
    inline constexpr unsigned kOff_MakePath_EmptyLea = 0x27;
    inline constexpr unsigned kOff_ReleasePath_EmptyLea = 0x15;

    // The game's allocation idiom, `mov edx,10h; mov ecx,18h; cmp byte
    // [r15],0; je; call A; jmp; call B`: A(size, align) when the thread
    // block's byte kOff_Block_AllocFlag is set, B when it is clear. Every
    // copy calls the same two (+0x4AF3E08, +0x4AF3D40), so the first will do.
    // The byte was +0x1FD on 2976: 3392 has 1,680 `mov r15d,1FEh` where
    // 2976 had its `mov r15d,1FDh`, and no 0x1FD form at all.
    // 0x20E from 3840, read from the buffer release's code at install.
    inline constexpr unsigned    kOff_Block_AllocFlag = 0x1FE;
    inline constexpr const char* kSig_AllocIdiom = "BA 10 00 00 00 B9 18 00 00 00 41 80 3F 00 74 07 E8 ?? ?? ?? ?? EB 05 E8";
    inline constexpr unsigned    kOff_AllocIdiom_Set = 16;
    inline constexpr unsigned    kOff_AllocIdiom_Clear = 23;
    // The read buffer's release (+0x154FE50): takes the size off the memory
    // tag's count at [rip] (+0x23, a lea) and frees the data with the free
    // matching the same byte (+0x56 set, +0x74 clear). Unique on this exe.
    inline constexpr const char* kSig_BufferRelease =
        "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 0F BE 41 10 48 8B D9 3C FF 74 15 44 8B 41 08 8B D0 41 F7 D8 "
        "48 8D 05";
    inline constexpr unsigned    kOff_BufferRelease_TagBytes = 0x23;
    inline constexpr unsigned    kOff_BufferRelease_FreeSet = 0x56;
    inline constexpr unsigned    kOff_BufferRelease_FreeClear = 0x74;

    // The appearance XML loader (+0x2625670), called from
    // AppearanceTableDataAsyncLoadingTask's execute with the task: path as
    // an engine string at +0x18, load result byte at +0x20 (2 loaded), and
    // at +0x28 the loaded buffer, whose first field is the decrypted text.
    // Appearance files stream through the loader's async slot and never
    // reach Read, so this is where the plugin hands over the broom's.
    inline constexpr const char* kSig_AppearanceLoad =
        "48 89 4C 24 08 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 08 E2 FF FF B8 F8 1E 00 00";
    inline constexpr unsigned kOff_AppTask_Path = 0x18;
    inline constexpr unsigned kOff_AppTask_Buffer = 0x28;

    // The loader's async load, vtable slot 9 (+0x14A9720): (loader, handle
    // out, u8* status, path, holder, name, three u32). Animations, their LOD
    // copies, blends and skeletons all load through it, the path an engine
    // string of the same kind the path builder makes (both use the empty
    // string at +0x6E92D20). On a job thread it queues an AsyncFileLoadTask
    // that takes its own reference to the path; otherwise it calls Read.
    inline constexpr const char* kRtti_ResourceLoader = ".?AVResourceLoader@pa@@";
    inline constexpr unsigned    kSlot_LoaderAsync = 9;

    // ---- The grant ---------------------------------------------------------

    // The client's request sender (+0x3A5470): send(ctx, buffer, 4, message,
    // u16 length, u8 0, u16 0x10), the message a u16 id, a byte, then the
    // payload. The first twelve bytes are two stores and two pushes. 3392
    // added a call before the allocator flag's `mov ebp,1FEh`.
    inline constexpr const char* kSig_SendRequest =
        "48 89 5C 24 10 4C 89 4C 24 20 55 56 57 41 54 41 55 41 56 41 57 48 83 EC 20 45 8B E0 4C 8B F2 4C 8B E9 "
        "E8 ?? ?? ?? ?? BD ?? ?? 00 00";
    // Request ids, each matched on 3392 by the one function that sends it
    // (2976 ids in brackets). 3392 gave 0x098D and 0x0AC1 to other messages.
    // 3663 renumbered them again (3576's in braces); each is the u16 at +0xC
    // of the request's static descriptor, after the kind 4 at +8, the global
    // its registration stub stores the class's vtable into.
    // 3663 and 3732 had LoadingComplete 0x0AE5, the wedge choice 0x0B3F and
    // the mount call 0x0C4F; 3840 renumbered them to 0x0AD9, 0x0A30 and
    // 0x0AC3. The plugin reads them at startup from those descriptors, as
    // Broomy does, so a renumbering no longer stops the grant.
    inline constexpr const char* kRtti_ReqLoadingComplete = ".?AVTrocTrLoadingCompleteReq@pa@@";
    inline constexpr const char* kRtti_ReqWedgeChoice = ".?AVTrocTrChangeUseItemReserveSlotReq@pa@@";
    inline constexpr const char* kRtti_ReqMountCall = ".?AVTrocTrFrameEventCallMercenaryReq@pa@@";
    inline constexpr const char* kSig_ReqRegister = "48 8D 05 ?? ?? ?? ?? 48 89 05";
    inline constexpr unsigned kOff_ReqDesc_Four = 0x08;
    inline constexpr unsigned kOff_ReqDesc_Id = 0x0C;
    // TrocTrHireMercenaryToTargetReq: u16 id, u8 0, u16 payload length 5,
    // u32 actor id, u8 0. The server hires that actor for the sender.
    inline constexpr uint16_t kReq_HireToTarget = 0x0A09;      // (0x0B8F) {0x0A63}

    // The server's hire (+0x2E42400): (clan component, u32* error, u32*
    // actor id, u8, u8). It looks the actor up by id, reads its
    // characterinfo row from the status component (status +0x30), then that
    // row's _mercenaryInfo. The first twelve bytes are two stores and two
    // pushes. 3663 dropped the store of rcx and keeps it in rsi, so the
    // first twelve bytes are a store, a store and two pushes.
    // The hire on 3840: the 3576 head again, with the lookup call at +0xB3.
    inline constexpr const char* kSig_ServerHire3840 =
        "48 89 5C 24 10 4C 89 44 24 18 48 89 4C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 C0 "
        "48 81 EC 40 01 00 00 45 0F B6 E9 49 8B F8 4C 8B F2";
    // 3999: the same function with `movzx r12d,r9b` (45 0F B6 E1) where 3850
    // had `movzx r13d,r9b`, 2,494 bytes, the lookup call at +0xAF.
    inline constexpr const char* kSig_ServerHire3999 =
        "48 89 5C 24 10 4C 89 44 24 18 48 89 4C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 C0 "
        "48 81 EC 40 01 00 00 45 0F B6 E1 49 8B F8 4C 8B F2";
    inline constexpr const char* kSig_ServerHire =
        "48 89 5C 24 10 4C 89 44 24 18 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 C0 "
        "48 81 EC 40 01 00 00 45 0F B6 E9 49 8B F8 4C 8B FA 48 8B F1";
    // The hire's actor lookup, lookup(manager, out, id), which leaves the
    // actor at out+8 and a found byte at out+0x10. The same body exists five
    // times in the exe, so the one the hire uses is taken from the hire's
    // own call (the E8 at hire+0xB0, after `mov rcx,[rcx+50h]`, +0x48 on
    // 2976) and its prologue checked.
    inline constexpr unsigned    kOff_Hire_LookupCallSig = 0xAC;
    inline constexpr unsigned    kOff_Hire_LookupCall = 0xB0;
    inline constexpr const char* kSig_HireLookupCall = "48 8B 49 50 E8";
    inline constexpr const char* kSig_ActorLookup =
        "44 89 44 24 18 48 89 54 24 10 53 55 56 57 41 56 48 83 EC 30 48 8B FA 48 8B F1";
    inline constexpr unsigned kOff_Lookup_Actor   = 0x08;
    inline constexpr unsigned kOff_Lookup_Found   = 0x10;
    inline constexpr unsigned kOff_Actor_Block    = 0x68;
    inline constexpr unsigned kOff_Actor_Kind     = 0x88;
    inline constexpr unsigned kOff_Kind_Byte      = 0x01;
    inline constexpr unsigned kOff_Block_Status   = 0x20;
    inline constexpr unsigned kOff_Block_Owner    = 0x118;
    inline constexpr unsigned kOff_Owner_Id       = 0x18;
    inline constexpr unsigned kOff_Status_CharRow = 0x30;
    // The hire takes only an actor whose kind byte is 4, 5 or 6 and whose
    // owner id is 0; anything else fails with the error at +0x6CF7AA4.
    inline constexpr uint8_t  kActorKindHireLo = 4;
    inline constexpr uint8_t  kActorKindHireHi = 6;
    inline constexpr uint8_t  kMercTypeHorse   = 1;   // _mercenaryInfo of the wild horses

    // pa::ServerMercenaryClanActorComponent, the server's roster. At +0x18 a
    // map of every owned mercenary, whose count is the component's +0x2C and
    // element pointers its +0x40; an element's entry at +0x10, and the
    // entry's characterinfo row as a u16 at +0x24, and the actor id of the
    // mercenary while it is out at +0x50 (0 while stored). A mount whose
    // entry names an actor is not spawned again when called. On 3392 the
    // map's lookup (+0x2306AA0) reads the same offsets as 2976's; the row
    // moved from +0x20 to +0x24 (vtable slot 13, +0x2E1CA90, compares
    // [entry+24h] with 0xFFFF where 2976 compared [entry+20h]), while +0x28,
    // +0x54, +0x60 and +0xC0 to +0xD8 stayed. The server's mount call
    // (+0x2E432F0, 2976 +0x2BAEB00) writes the actor id at +0x50
    // (`mov [r15+50h],eax`, +0x2E43C83) and reads it back (+0x2E43EB8),
    // beside `movzx edx,word [r15+24h]` (+0x2E43D66), so +0x50 stayed too
    // (found by the Broomy session, checked here).
    inline constexpr const char* kRtti_ServerClan = ".?AVServerMercenaryClanActorComponent@pa@@";
    inline constexpr unsigned kOff_Clan_Count   = 0x2C;
    inline constexpr unsigned kOff_Clan_Array   = 0x40;
    inline constexpr unsigned kOff_ClanEl_Entry = 0x10;
    inline constexpr unsigned kOff_ClanEnt_Row  = 0x24;
    inline constexpr unsigned kOff_ClanEnt_Actor = 0x50;

    // 3999 stripped the game's RTTI, so the vtables above are found by a
    // function each one holds (mem::FindDataPointers) when the name search
    // finds nothing. The server roster's vtable has the functions below at
    // slots 4 and 5 (the same bodies on 3850, +0x2FDA7A0 and +0x2FDA800), and
    // the vtable starts four slots before the first. Found by the Broomy port.
    inline constexpr const char* kSig_ClanSlot4 =
        "40 53 48 83 EC 20 48 8B D9 66 C7 41 11 00 00 48 83 C1 18 E8 ?? ?? ?? ?? 33 C0 C6 83 D4 00 00 00 00 89 83 90 "
        "00 00 00 89 83 A0 00 00 00 48 89 83 D8 00 00 00 89 83 F0 00 00 00 89 83 C0 00 00 00";
    inline constexpr const char* kSig_ClanSlot5 =
        "45 33 D2 44 89 91 C0 00 00 00 44 89 91 28 01 00 00 48 C7 81 38 01 00 00 FF FF FF FF 48 C7 81 40 01 00 00 FF "
        "FF FF FF 44 89 91 50 01 00 00 45 8B CA";
    inline constexpr unsigned kClan_Slot5 = 5;
    // The three request messages on 3999. Each class's vtable is three
    // qwords, (a, b, function), and the function is unique by its body: the
    // wedge choice and the mount call are deserialisers (+0x2E5DF40 and
    // +0x2E84B80), the loading complete message a jump thunk (+0x2E0BB40).
    // The registration stub loads the vtable start, two slots before the
    // function. On 3999 the first two ids were 0x0AC0 and 0x0871.
    // The bytes around that thunk are filler the protector writes anew for each
    // build, so 4014 lost the pattern that ran through them. The function the
    // thunk jumps to has constants that change the same way, but a stretch
    // 0x110 to 0x126 bytes into it is the game's own code, found once on 3732,
    // 3840, 3850, 3999 and 4014. On each of them one registered message jumps
    // to within 0x200 bytes before it, and on the three that have names its
    // name is TrocTrLoadingCompleteReq.
    inline constexpr const char* kSig_ReqBody_LoadingComplete =
        "49 8B 4F 68 44 0F B6 45 77 48 8D 55 7F 48 8B 89 A0 01 00 00 E8 ?? ?? ?? ?? 8B 5D 7F 85 DB";
    inline constexpr unsigned kReqBody_MaxIn = 0x200;
    inline constexpr const char* kSig_ReqFn_WedgeChoice =
        "48 89 5C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 30 FE FF FF 48 81 EC E0 02 00 00 4D 8B F0 48 8B "
        "DA 48 8B F1 4D 8B 78 18 41 0F B7 4F 03";
    // The mount call's pattern was the function of TrocTrFireMercenaryReq, the
    // message next to it, until the 4014 port, so id 0x0BA8 on 3999 was that
    // one. The right function is the same 266 instructions on 3732, 3840,
    // 3850, 3999 (+0x2E84B80) and 4014 (+0x2E84C50), and the pattern is found
    // once on each.
    inline constexpr const char* kSig_ReqFn_MountCall =
        "48 89 5C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 B0 48 81 EC 60 01 00 00 49 8B D8 48 8B FA 4C 8B "
        "F9 4D 8B 70 18 41 0F B7 4E 03 41 0F B7 40 10 48 83 E8 05 48 3B C1 0F 85 ?? ?? ?? ?? 41 80 78 38 00 75 0E B8 "
        "C1 7F 00 00 66 3B C1 0F 82 ?? ?? ?? ?? 41 80 7F 21 00 74 09";
    inline constexpr unsigned kReqFn_VtableBack = 0x10;

    // The server's handler of the client's movement request (0x0B24, 0x0B0C
    // on 2976; TrocTrRotateActorReq, slot 2 of its live vtable): (this, u32*
    // error, message), the sender actor at message+0. Found at +0x2BE06E0.
    inline constexpr const char* kSig_ServerMoveHandler =
        "48 89 5C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 50 FF FF FF 48 81 EC C0 01 00 00 49 8B F0 48 8B FA "
        "48 8B D9";
    // The sender actor as the hire request's handler (+0x2CACA50) reads it:
    // [+0x88]+1 the kind byte (1 the player), +0x96 a ready byte, and
    // [[+0x68]+0x110] its clan component.
    inline constexpr unsigned kOff_Sender_Kind  = 0x88;
    inline constexpr unsigned kOff_Sender_Ready = 0x96;
    inline constexpr unsigned kOff_Sender_Block = 0x68;
    inline constexpr unsigned kOff_Block_Clan   = 0x110;

    // The client's check before a mount call: it looks the mount's actor up
    // by the id its roster entry names (the E8 at +0x22 to +0x995410,
    // lookup(manager, out, id), out laid out as the hire's), then walks
    // [[[[actor+0x68]+0x118]+8]+0x68]+0x20 to a status object and refuses
    // the call with eErrNoCanCallFailedByDead while its +0x293 or +0x292 is
    // set (+0x8DE8E3, +0x8DE8EC), or with eErrNoCanCallFailedByGroggy while
    // +0x340 is above 0 (+0x8DE914) and the test at +0x18C57E0 (the E8 at
    // +0xFF, after `mov rcx,rbx`) holds. On 2976 the three bytes were
    // +0x272, +0x273 and +0x320. The E8 at +0x7E (after `lea
    // rcx,[rbp-38h]`) is +0x1611B90, which lets a lookup result go: it
    // releases the actor only while out+0x10 is set. The pattern starts at
    // +0x8DE838. On 3663 it is at +0x90E02A, and the two stack slots moved
    // ([rbp-78h] to [rbp-80h], [rbp-38h] to [rbp-50h]), so their bytes are
    // wildcards; the pattern is unique on 3576 and 3663 alike.
    inline constexpr const char* kSig_CallCheck =
        "45 8B 76 50 48 8B 4D ?? 48 8B 01 B2 01 FF 50 20 45 8B C6 48 8D 55 ?? 48 8B 0D ?? ?? ?? ?? 48 8B 49 28 "
        "E8 ?? ?? ?? ?? 48 8B D0";
    inline constexpr unsigned kOff_CallCheck_Lookup = 0x22;
    // `lea rcx,[rbp-50h]` on 3663, one byte nearer than 3576's +0x7A.
    // 3840 has it at +0x7A and the groggy test at +0xFC again, as 3576 did;
    // the first pair where both match is used.
    inline constexpr unsigned kOff_CallCheck_ReleaseSigs[3] = { 0x79, 0x7A, 0x7A };
    inline constexpr const char* kSig_CallCheckRelease = "48 8D 4D ?? E8";
    // `mov rcx,rbx; call +0x18C57E0`, the groggy test, which the game runs
    // under its own reader lock on [[status+8]+8]. The hook goes on the E8, 3
    // bytes after the start of the pattern (+0x8DE937; +0x90E124 on 3663,
    // whose pattern is at +0xF7 where 3576's was at +0xFC).
    inline constexpr unsigned kOff_CallCheck_GroggySigs[3] = { 0xF7, 0xFC, 0x10E };
    inline constexpr const char* kSig_CallCheckGroggy = "48 8B CB E8";
    inline constexpr unsigned kOff_MountComp_Actor = 0x08;
    inline constexpr unsigned kOff_Status_DeadA = 0x292;
    inline constexpr unsigned kOff_Status_DeadB = 0x293;
    inline constexpr unsigned kOff_Status_Groggy = 0x340;

    inline constexpr uint32_t kGrantDelayMs = 3000;    // after loading completes
    inline constexpr uint32_t kGrantRetryMs = 5000;    // after a hire that failed or never came
    inline constexpr int      kGrantTries   = 5;
}

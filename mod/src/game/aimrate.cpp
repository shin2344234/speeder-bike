#include "game/aimrate.h"

#include <Windows.h>
#include <cstdint>
#include <cstring>

#include "core/log.h"
#include "game/farhook.h"
#include "game/hash.h"
#include "game/mem.h"

namespace
{
    // In the AimIK apply (+0x1320DD0 on 3732, 0x1B80 above 3663's +0x131F250, the same code as +0x12E1B10 on 3576, 0x7C0 above 3527's +0x12E1350, which sat 0x1320 above 3479's +0x12E0030, which sat 0x50 below 3462's +0x12E0080,
    // 0x3110 above 3446's
    // +0x12DCF70, 0x3BA0 above 3424's +0x12DC4E0 and 0x4C90 above 3392's
    // +0x12DB3F0, the same code), with
    // rdi the modifier, xmm7 the target distance and xmm8 the smoothing rate
    // (the event's, read from [rdi+0x84] and reset there to -1 at once, or 10
    // when it holds nothing):
    //   +0x12E1E69  vxorps  xmm1, xmm1, xmm1
    //   +0x12E1E6D  vcomiss xmm7, xmm1
    //   +0x12E1E71  jbe     +0x12E1EB3        ; no distance: rate stays as it is
    //   +0x12E1E73  vcomiss xmm8, xmm10       ; ... rate += min(|lag|, 8) / 8 * (4 - rate)
    //   +0x12E1EB3  mov     r9, rbp           ; the solve, which smooths at rate xmm8
    // On 2976 the same ran at +0x111A0C5 with xmm9 and r14. [rdi+0x60] is
    // the hash of the aim's reference bone (looked up at +0x12E1B81). For the broom it is B_Body_00, which ikpatches.h puts in
    // the RideOn and body charts in place of the Wyvern's B_IK_Head_00. The
    // game used one of the two spellings' hashes, so both are checked. The
    // broom's aim gets kRate on every frame and skips the pull; every other
    // aim IK runs the shipped instructions.
    // Site, pull and solve on 4014, then on 3999, then on 3850, then on 3840, then on 3732 (0x131F5A9 on 3663, 0x12E1E69
    // on 3576). The set whose pull head is found is the one used.
    constexpr uintptr_t kSets[5][3] = { { 0x13C3399, 0x13C33A3, 0x13C33E3 },
                                        { 0x13C32C9, 0x13C32D3, 0x13C3313 }, { 0x13A2769, 0x13A2773, 0x13A27B3 },
                                        { 0x13A2879, 0x13A2883, 0x13A28C3 }, { 0x1321129, 0x1321133, 0x1321173 } };
    constexpr unsigned char kSite[] = { 0xC5, 0xF0, 0x57, 0xC9, 0xC5, 0xF8, 0x2F, 0xF9, 0x76, 0x40 };
    constexpr unsigned char kPullHead[] = { 0xC4, 0x41, 0x78, 0x2F, 0xC2 };
    constexpr float kRate = 1.0f;   // per second: a 90 degree swing is 90 percent done in 2.3 s

    unsigned AbsJump(unsigned char* p, uintptr_t to)
    {
        p[0] = 0xFF; p[1] = 0x25; p[2] = p[3] = p[4] = p[5] = 0;
        memcpy(p + 6, &to, 8);
        return 14;
    }
}

namespace bm::aimrate
{
    bool Install()
    {
        const uintptr_t base = bm::mem::Game().base;
        unsigned char pull[sizeof kPullHead] = {};
        int set = -1;
        for (int i = 0; i < 5 && set < 0; ++i)
        {
            unsigned char site[sizeof kSite] = {};
            if (bm::mem::ReadBytes(base + kSets[i][1], pull, sizeof pull) && memcmp(pull, kPullHead, sizeof pull) == 0 &&
                bm::mem::ReadBytes(base + kSets[i][0], site, sizeof site) && memcmp(site, kSite, sizeof site) == 0)
                set = i;
        }
        if (set < 0)
        {
            LOG_ERR("[aim] the aim IK's rate code is not at +0x%llX, +0x%llX, +0x%llX, +0x%llX or +0x%llX on this exe, so the "
                    "broom turns to the camera at the game's speed.", static_cast<unsigned long long>(kSets[0][1]),
                    static_cast<unsigned long long>(kSets[1][1]), static_cast<unsigned long long>(kSets[2][1]),
                    static_cast<unsigned long long>(kSets[3][1]), static_cast<unsigned long long>(kSets[4][1]));
            return false;
        }
        const uintptr_t kRva_Site = kSets[set][0], kRva_Pull = kSets[set][1], kRva_Solve = kSets[set][2];
        const uint32_t body = bm::hash::Little("b_body_00");
        const uint32_t bodyAsWritten = bm::hash::Little("B_Body_00");
        uint32_t rate;
        memcpy(&rate, &kRate, 4);

        unsigned char c[96];
        memset(c, 0xCC, sizeof c);
        const unsigned char head[] = {
            0xC5, 0xF0, 0x57, 0xC9,                     // vxorps  xmm1, xmm1, xmm1
            0x81, 0x7F, 0x60, 0, 0, 0, 0,               // cmp     dword [rdi+0x60], hash(B_Body_00)
            0x74, 9,                                    // je      broom
            0x81, 0x7F, 0x60, 0, 0, 0, 0,               // cmp     dword [rdi+0x60], hash(b_body_00)
            0x75, 0,                                    // jne     other
        };
        memcpy(c, head, sizeof head);
        memcpy(c + 7, &bodyAsWritten, 4);
        memcpy(c + 16, &body, 4);
        unsigned n = sizeof head;
        const unsigned jneAt = n - 1;
        // broom: the rate is kRate, and the pull is skipped.
        c[n++] = 0xB8; memcpy(c + n, &rate, 4); n += 4;                      // mov     eax, kRate
        c[n++] = 0xC5; c[n++] = 0x79; c[n++] = 0x6E; c[n++] = 0xC0;          // vmovd   xmm8, eax
        n += AbsJump(c + n, base + kRva_Solve);
        // other: the shipped instructions.
        c[jneAt] = static_cast<unsigned char>(n - (jneAt + 1));
        c[n++] = 0xC5; c[n++] = 0xF8; c[n++] = 0x2F; c[n++] = 0xF9;          // vcomiss xmm7, xmm1
        c[n++] = 0x76; c[n++] = 14;                                         // jbe     solve
        n += AbsJump(c + n, base + kRva_Pull);
        n += AbsJump(c + n, base + kRva_Solve);

        char why[160] = {};
        if (!bm::farhook::InstallBranch("aim rate", base + kRva_Site, kSite, sizeof kSite, c, n, nullptr, why,
                                        sizeof why))
        {
            LOG_ERR("[aim] could not patch the aim IK's rate: %s", why);
            return false;
        }
        LOG("[aim] the broom's aim (B_Body_00, hash %08X or %08X) turns to the camera at %.2f per second, without the "
            "distance pull.", bodyAsWritten, body, kRate);
        return true;
    }
}

// RamGore v1.3 - plugin AML untuk GTA SA Android
// Dua varian dari satu kode:
//  Blood : darah muncrat saja (tipe damage katana)
//  Cut   : lebih brutal, mencoba memicu pemutusan badan (-DMODE_CUT)

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <math.h>
#include <stdint.h>

#ifdef MODE_CUT
MYMODCFG(net.user.ramgorecut, Ram Gore Cut, 1.3, Kamu)
#define WEAPON_FAKE         25     // shotgun (ada di daftar Weapons ActiveMotion)
#define MAX_HITS            6
#define KMH_PER_EXTRA_HIT   10.0f
#else
MYMODCFG(net.user.ramgoreblood, Ram Gore Blood, 1.3, Kamu)
#define WEAPON_FAKE         8      // katana
#define MAX_HITS            4
#define KMH_PER_EXTRA_HIT   15.0f
#endif

// ---------------- PENGATURAN ----------------
#define SPEED_KMH_MIN        60.0f
#define OFF_CALC_DAMAGER     0x0
#define OFF_CALC_WEAPON      0xC
#define OFF_VEH_MOVESPEED    0x44
#define WEAPON_RAMMEDBYCAR   49
#define WEAPON_RUNOVERBYCAR  50
// --------------------------------------------

static void* hGTASA = nullptr;

DECL_HOOKv(ComputeDamageResponse, void* calc, void* ped, void* resp, bool flag)
{
    if (calc && ped)
    {
        int* pWeapon = (int*)((uintptr_t)calc + OFF_CALC_WEAPON);
        int weapon = *pWeapon;

        if (weapon == WEAPON_RAMMEDBYCAR || weapon == WEAPON_RUNOVERBYCAR)
        {
            uintptr_t veh = *(uintptr_t*)((uintptr_t)calc + OFF_CALC_DAMAGER);
            if (veh)
            {
                float* mv = (float*)(veh + OFF_VEH_MOVESPEED);
                float kmh = sqrtf(mv[0]*mv[0] + mv[1]*mv[1] + mv[2]*mv[2]) * 180.0f;

                if (kmh >= SPEED_KMH_MIN)
                {
                    int hits = (int)((kmh - SPEED_KMH_MIN) / KMH_PER_EXTRA_HIT) + 1;
                    if (hits > MAX_HITS) hits = MAX_HITS;

                    *pWeapon = WEAPON_FAKE;
                    for (int i = 0; i < hits; i++)
                        ComputeDamageResponse(calc, ped, resp, flag);
                    *pWeapon = weapon;
                    return;
                }
            }
        }
    }

    ComputeDamageResponse(calc, ped, resp, flag);
}

extern "C" void OnModLoad()
{
    logger->SetTag("RamGore");

    hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA) { logger->Error("libGTASA.so tidak ditemukan"); return; }

    uintptr_t aDmg = aml->GetSym(hGTASA,
        "_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
    if (!aDmg) { logger->Error("Simbol tidak ketemu"); return; }

    HOOK(ComputeDamageResponse, aDmg);
    logger->Info("RamGore aktif");
}

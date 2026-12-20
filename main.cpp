// RamGore v1.4 - plugin AML untuk GTA SA Android
// Tipe senjata palsu dan jumlah hantaman dipilih menurut kecepatan kendaraan.
//  Blood : katana terus, jumlah hantaman naik sesuai kecepatan
//  Cut   : makin cepat -> senjata makin "berat" (-DMODE_CUT)

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <math.h>
#include <stdint.h>

typedef struct { float minKmh; int weapon; int hits; } Tier;

#ifdef MODE_CUT
MYMODCFG(net.user.ramgorecut, Ram Gore Cut, 1.4, Kamu)
static const Tier TIERS[] = {
    {  60.0f,  8, 1 },   // katana
    {  80.0f, 25, 3 },   // shotgun
    { 100.0f, 38, 5 },   // minigun
    { 130.0f, 51, 1 },   // ledakan
};
#else
MYMODCFG(net.user.ramgoreblood, Ram Gore Blood, 1.4, Kamu)
static const Tier TIERS[] = {
    {  60.0f, 8, 1 },
    {  80.0f, 8, 2 },
    { 100.0f, 8, 3 },
    { 130.0f, 8, 4 },
};
#endif

// ---------------- PENGATURAN ----------------
#define OFF_CALC_DAMAGER     0x0
#define OFF_CALC_WEAPON      0xC
#define OFF_VEH_MOVESPEED    0x44
#define WEAPON_RAMMEDBYCAR   49
#define WEAPON_RUNOVERBYCAR  50
// --------------------------------------------

static void* hGTASA = nullptr;

static const Tier* PickTier(float kmh)
{
    const Tier* t = nullptr;
    for (unsigned i = 0; i < sizeof(TIERS) / sizeof(TIERS[0]); i++)
        if (kmh >= TIERS[i].minKmh) t = &TIERS[i];
    return t;
}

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

                const Tier* t = PickTier(kmh);
                if (t)
                {
                    *pWeapon = t->weapon;
                    for (int i = 0; i < t->hits; i++)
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

// RamGore - plugin AML untuk GTA SA Android
// Ped yang ditabrak kendaraan di atas kecepatan tertentu -> bagian tubuh terlepas.
// STATUS: BELUM DIUJI. Nilai di bagian "PENGATURAN" mungkin perlu disesuaikan.

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <math.h>
#include <stdint.h>

MYMODCFG(net.user.ramgore, Ram Gore, 1.0, Kamu)

// ---------------- PENGATURAN (cek saat tes) ----------------
#define SPEED_KMH_MIN        60.0f
#define OFF_CALC_DAMAGER     0x0   // CPedDamageResponseCalculator::m_pDamager (CEntity*)
#define OFF_CALC_WEAPON      0xC   // CPedDamageResponseCalculator::m_weaponType
#define OFF_VEH_MOVESPEED    0x44  // CPhysical::m_vecMoveSpeed (3 float) - VERIFIKASI
#define WEAPON_RAMMEDBYCAR   49
#define WEAPON_RUNOVERBYCAR  50
// ID bagian tubuh (urutan ePedNode: kepala, lengan kiri/kanan, kaki kiri/kanan)
static const int PARTS[] = { 1, 2, 3, 4, 5 };
// ------------------------------------------------------------

typedef void (*RemoveBodyPart_t)(void* ped, int node, signed char dir);

static void* hGTASA = nullptr;
static RemoveBodyPart_t RemoveBodyPart = nullptr;

DECL_HOOKv(ComputeDamageResponse, void* calc, void* ped, void* resp, bool flag)
{
    // Jalankan logika asli dulu
    ComputeDamageResponse(calc, ped, resp, flag);

    if (!calc || !ped || !RemoveBodyPart) return;

    int weapon = *(int*)((uintptr_t)calc + OFF_CALC_WEAPON);
    if (weapon != WEAPON_RAMMEDBYCAR && weapon != WEAPON_RUNOVERBYCAR) return;

    uintptr_t veh = *(uintptr_t*)((uintptr_t)calc + OFF_CALC_DAMAGER);
    if (!veh) return;

    float* mv = (float*)(veh + OFF_VEH_MOVESPEED);
    float kmh = sqrtf(mv[0]*mv[0] + mv[1]*mv[1] + mv[2]*mv[2]) * 180.0f;
    if (kmh < SPEED_KMH_MIN) return;

    for (int p : PARTS) RemoveBodyPart(ped, p, 0);
}

extern "C" void OnModLoad()
{
    logger->SetTag("RamGore");

    hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA) { logger->Error("libGTASA.so tidak ditemukan"); return; }

    uintptr_t aDmg = aml->GetSym(hGTASA,
        "_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
    uintptr_t aRem = aml->GetSym(hGTASA, "_ZN4CPed14RemoveBodyPartEia");

    if (!aDmg || !aRem) { logger->Error("Simbol tidak ketemu"); return; }

    RemoveBodyPart = (RemoveBodyPart_t)aRem;
    HOOK(ComputeDamageResponse, aDmg);
    logger->Info("RamGore aktif");
}

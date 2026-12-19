// RamGore - plugin AML untuk GTA SA Android
// Ped ditabrak kendaraan di atas kecepatan tertentu -> bagian tubuh terlepas.
// TEST_MODE 1: tiap ped baru mencoba ID bagian tubuh yang berbeda.
// TEST_MODE 0: makin cepat makin banyak bagian yang lepas.

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <math.h>
#include <stdint.h>

MYMODCFG(net.user.ramgore, Ram Gore, 1.1, Kamu)

// ---------------- PENGATURAN ----------------
#define TEST_MODE            1
#define SPEED_KMH_MIN        60.0f
#define KMH_PER_EXTRA_PART   12.0f
#define OFF_CALC_DAMAGER     0x0
#define OFF_CALC_WEAPON      0xC
#define OFF_VEH_MOVESPEED    0x44
#define WEAPON_RAMMEDBYCAR   49
#define WEAPON_RUNOVERBYCAR  50

// Mode uji: ID yang dicoba bergiliran
static const int TEST_IDS[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
// Mode final: urutan bagian yang lepas (isi setelah tes)
static const int PARTS[] = { 1, 2, 3, 4, 5 };
// --------------------------------------------

typedef void (*RemoveBodyPart_t)(void* ped, int node, signed char dir);

static void* hGTASA = nullptr;
static RemoveBodyPart_t RemoveBodyPart = nullptr;
static void* lastPed = nullptr;
static int hitCounter = 0;

DECL_HOOKv(ComputeDamageResponse, void* calc, void* ped, void* resp, bool flag)
{
    ComputeDamageResponse(calc, ped, resp, flag);

    if (!calc || !ped || !RemoveBodyPart) return;

    int weapon = *(int*)((uintptr_t)calc + OFF_CALC_WEAPON);
    if (weapon != WEAPON_RAMMEDBYCAR && weapon != WEAPON_RUNOVERBYCAR) return;

    uintptr_t veh = *(uintptr_t*)((uintptr_t)calc + OFF_CALC_DAMAGER);
    if (!veh) return;

    float* mv = (float*)(veh + OFF_VEH_MOVESPEED);
    float kmh = sqrtf(mv[0]*mv[0] + mv[1]*mv[1] + mv[2]*mv[2]) * 180.0f;
    if (kmh < SPEED_KMH_MIN) return;

#if TEST_MODE
    if (ped != lastPed) { lastPed = ped; hitCounter++; }
    int total = sizeof(TEST_IDS) / sizeof(int);
    RemoveBodyPart(ped, TEST_IDS[hitCounter % total], 0);
#else
    int n = (int)((kmh - SPEED_KMH_MIN) / KMH_PER_EXTRA_PART) + 1;
    int total = sizeof(PARTS) / sizeof(int);
    if (n > total) n = total;
    for (int i = 0; i < n; i++) RemoveBodyPart(ped, PARTS[i], 0);
#endif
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

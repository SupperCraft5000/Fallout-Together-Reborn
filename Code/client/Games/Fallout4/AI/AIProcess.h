#pragma once

struct MiddleProcess;

struct AIProcess
{
    // WEAPON_CULL_TYPE
    enum WeaponCullType : int32_t
    {
        kWeaponCullAnimation = 1,
        kWeaponCullWeaponSwitch = 2,
    };

    void KnockExplosion(Actor* apActor, const NiPoint3* aSourceLocation, float afMagnitude);
    void SetWeaponBonesCulled(Actor* apActor, bool aCulled, WeaponCullType aType) noexcept;

    uint8_t unk0[0x8];
    MiddleProcess* middleProcess;
};

static_assert(offsetof(AIProcess, middleProcess) == 0x8);

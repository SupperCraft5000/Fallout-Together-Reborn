#pragma once

struct bhkCharRigidBodyController;

struct MiddleProcess
{
    uint8_t unk0[0xB8];
    float pitch;     // B8 rotation.x, read by the behavior graph's Pitch channel (aim)
    float roll;      // BC rotation.y
    float direction; // C0
    uint8_t unkC4[0x3D0 - 0xC4];
    bhkCharRigidBodyController* rigidBodyController;
    uint8_t unk3D8[0x408 - 0x3D8];
    NiPoint3 lookAtLocation; // 408, where the head looks while lookAt is set
    uint8_t unk414[0x4AA - 0x414];
    bool lookAt; // 4AA
};

static_assert(offsetof(MiddleProcess, pitch) == 0xB8);
static_assert(offsetof(MiddleProcess, direction) == 0xC0);
static_assert(offsetof(MiddleProcess, rigidBodyController) == 0x3D0);
static_assert(offsetof(MiddleProcess, lookAtLocation) == 0x408);
static_assert(offsetof(MiddleProcess, lookAt) == 0x4AA);

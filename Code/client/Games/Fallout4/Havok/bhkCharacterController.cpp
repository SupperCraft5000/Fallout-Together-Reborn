#include <Havok/bhkCharacterController.h>

bool bhkCharacterController::UpdateStepTiming(float aMovementDeltaTime) noexcept
{
    // bhkWorld::fStepTimeS, the step bhkCharRigidBodyController::Init gives new controllers.
    // Next-gen only (AGENTS.md rule 3), NG id 2704758.
    if (!VersionDb::Get().IsFallout4NextGen())
        return false;

    static VersionDbPtr<float> s_physicsDeltaTime(0xF0000015);
    return stepInfo.UpdateDeltaTime(*s_physicsDeltaTime.Get(), aMovementDeltaTime);
}

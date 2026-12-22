#include <ExtraData/ExtraFactionChanges.h>
#include <Forms/TESFaction.h>
#include <Forms/TESNPC.h>
#include <Games/Memory.h>
#include <Games/References.h>
#include <PlayerCharacter.h>
#include <Games/Fallout4/EquipManager.h>
#include <Forms/BGSObjectInstance.h>
#include <Games/Misc/ActorKnowledge.h>
#include <ExtraData/ExtraDataList.h>

#include <Services/PapyrusService.h>
#include <World.h>

#include <Effects/ValueModifierEffect.h>

#include <Events/HealthChangeEvent.h>
#include <Events/DialogueEvent.h>

#include <Games/Overrides.h>
#include <AI/AIProcess.h>
#include <Events/InventoryChangeEvent.h>
#include <Events/DroppedItemPickupEvent.h>
#include <Forms/BGSInventoryList.h>
#include <Havok/bhkCharacterController.h>

TP_THIS_FUNCTION(TActorConstructor, Actor*, Actor, uint8_t aUnk);
TP_THIS_FUNCTION(TActorConstructor2, Actor*, Actor, volatile int** aRefCount, uint8_t aUnk);
TP_THIS_FUNCTION(TActorDestructor, void*, Actor);

static TActorConstructor* RealActorConstructor;
static TActorConstructor2* RealActorConstructor2;
static TActorDestructor* RealActorDestructor;

Actor* TP_MAKE_THISCALL(HookActorContructor, Actor, uint8_t aUnk)
{
    TP_EMPTY_HOOK_PLACEHOLDER;

    const auto pActor = TiltedPhoques::ThisCall(RealActorConstructor, apThis, aUnk);

    return pActor;
}

Actor* TP_MAKE_THISCALL(HookActorContructor2, Actor, volatile int** aRefCount, uint8_t aUnk)
{
    TP_EMPTY_HOOK_PLACEHOLDER;

    const auto pActor = TiltedPhoques::ThisCall(RealActorConstructor2, apThis, aRefCount, aUnk);

    return pActor;
}

void* TP_MAKE_THISCALL(HookActorDestructor, Actor)
{
    // TODO: Actor dtor sometimes has garbage actor, causing a crash
    return TiltedPhoques::ThisCall(RealActorDestructor, apThis);
}

GamePtr<Actor> Actor::New() noexcept
{
    const auto pActor = Memory::Allocate<Actor>();

    TiltedPhoques::ThisCall(HookActorContructor, pActor, uint8_t(1));

    return pActor;
}

TESForm* Actor::GetEquippedWeapon(uint32_t aSlotId) const noexcept
{
    using TGetEquippedWeapon = TESForm*(__fastcall)(void*, void*, const Actor*, uint32_t);

    POINTER_FALLOUT4(TGetEquippedWeapon, s_getEquippedWeapon, 811139);

    return s_getEquippedWeapon(nullptr, nullptr, this, aSlotId);
}

Factions Actor::GetFactions() const noexcept
{
    Factions result;

    auto& modSystem = World::Get().GetModSystem();

    auto* pNpc = Cast<TESNPC>(baseForm);
    if (pNpc)
    {
        auto& factions = pNpc->actorData.factions;

        for (auto i = 0u; i < factions.length; ++i)
        {
            if (!factions[i].faction)
                continue;

            Faction faction;

            modSystem.GetServerModId(factions[i].faction->formID, faction.Id);
            faction.Rank = factions[i].rank;

            result.NpcFactions.push_back(faction);
        }
    }

    auto* pFactionExtras = extraData ? Cast<ExtraFactionChanges>(extraData->GetByType(ExtraDataType::Faction)) : nullptr;
    if (pFactionExtras)
    {
        for (auto i = 0u; i < pFactionExtras->entries.length; ++i)
        {
            if (!pFactionExtras->entries[i].faction)
                continue;

            Faction faction;

            modSystem.GetServerModId(pFactionExtras->entries[i].faction->formID, faction.Id);
            faction.Rank = pFactionExtras->entries[i].rank;

            result.ExtraFactions.push_back(faction);
        }
    }

    return result;
}

ActorValues Actor::GetEssentialActorValues() noexcept
{
    ActorValues actorValues;

    int essentialValues[] = {ActorValueInfo::kHealth};

    for (auto i : essentialValues)
    {
        ActorValueInfo* pActorValueInfo = GetActorValueInfo(i);
        float value = actorValueOwner.GetValue(pActorValueInfo);
        actorValues.ActorValuesList.insert({i, value});
        float maxValue = actorValueOwner.GetMaxValue(pActorValueInfo);
        actorValues.ActorMaxValuesList.insert({i, maxValue});
    }

    ActorValueInfo* pActorValueInfoRads = GetActorValueInfo(ActorValueInfo::kRads);
    float valueRads = actorValueOwner.GetValue(pActorValueInfoRads);
    actorValues.ActorValuesList.insert({ActorValueInfo::kRads, valueRads});
    ActorValueInfo* pActorValueInfoRadsMax = GetActorValueInfo(ActorValueInfo::kRadHealthMax);
    float valueRadsMax = actorValueOwner.GetValue(pActorValueInfoRadsMax);
    actorValues.ActorValuesList.insert({ActorValueInfo::kRadHealthMax, valueRadsMax});

    return actorValues;
}

// use this for fallout 4 projectile launching
void* Actor::GetCurrentWeapon(void* apResult, uint32_t aEquipIndex) noexcept
{
    TP_THIS_FUNCTION(TGetCurrentWeapon, void*, Actor, void* apResult, uint32_t aEquipIndex);
    POINTER_FALLOUT4(TGetCurrentWeapon, getCurrentWeapon, 1277201);
    return TiltedPhoques::ThisCall(getCurrentWeapon, this, apResult, aEquipIndex);
}

float Actor::GetActorValue(uint32_t aId) const noexcept
{
    ActorValueInfo* pActorValueInfo = GetActorValueInfo(aId);
    return actorValueOwner.GetValue(pActorValueInfo);
}

float Actor::GetActorPermanentValue(uint32_t aId) const noexcept
{
    ActorValueInfo* pActorValueInfo = GetActorValueInfo(aId);
    return actorValueOwner.GetMaxValue(pActorValueInfo);
}

Inventory Actor::GetActorInventory() const noexcept
{
    return GetInventory();
}

Inventory Actor::GetEquipment() const noexcept
{
    Inventory inventory = GetInventory();
    inventory.RemoveByFilter([](const auto& entry) { return !entry.IsWorn(); });
    return inventory;
}

void Actor::SetActorValue(uint32_t aId, float aValue) noexcept
{
    ActorValueInfo* pActorValueInfo = GetActorValueInfo(aId);
    if (!pActorValueInfo)
        return;

    // The engine sets the base value here, so leave room for the modifiers on top of it
    const float cModifiers = actorValueOwner.GetValue(pActorValueInfo) - actorValueOwner.GetBaseValue(pActorValueInfo);
    actorValueOwner.SetValue(pActorValueInfo, aValue - cModifiers);
}

void Actor::ForceActorValue(ActorValueOwner::ForceMode aMode, uint32_t aId, float aValue) noexcept
{
    ActorValueInfo* pActorValueInfo = GetActorValueInfo(aId);
    if (!pActorValueInfo)
        return;

    const float cCurrent = actorValueOwner.GetValue(pActorValueInfo);
    if (aMode != ActorValueOwner::ForceMode::PERMANENT)
    {
        actorValueOwner.ForceCurrent(aMode, pActorValueInfo, aValue - cCurrent);
        return;
    }

    // The maximum is the permanent value. Measured against the current one, a wounded actor would gain its damage as
    // extra maximum. The permanent modifier moves the current value too, so put that back afterwards.
    actorValueOwner.ForceCurrent(aMode, pActorValueInfo, aValue - actorValueOwner.GetMaxValue(pActorValueInfo));
    actorValueOwner.ForceCurrent(ActorValueOwner::ForceMode::DAMAGE, pActorValueInfo, cCurrent - actorValueOwner.GetValue(pActorValueInfo));
}

void Actor::SetActorValues(const ActorValues& acActorValues) noexcept
{
    for (auto& value : acActorValues.ActorMaxValuesList)
    {
        ActorValueInfo* pActorValueInfo = GetActorValueInfo(value.first);
        if (!pActorValueInfo)
            continue;

        const float cMax = actorValueOwner.GetMaxValue(pActorValueInfo);
        actorValueOwner.ForceCurrent(ActorValueOwner::ForceMode::PERMANENT, pActorValueInfo, value.second - cMax);
    }

    for (auto& value : acActorValues.ActorValuesList)
    {
        ActorValueInfo* pActorValueInfo = GetActorValueInfo(value.first);
        if (!pActorValueInfo)
            continue;

        if (value.first == ActorValueInfo::kRads || value.first == ActorValueInfo::kRadHealthMax)
            actorValueOwner.SetValue(pActorValueInfo, value.second);
        float current = actorValueOwner.GetValue(pActorValueInfo);
        actorValueOwner.ForceCurrent(ActorValueOwner::ForceMode::DAMAGE, pActorValueInfo, value.second - current);
    }
}

void Actor::SetFactions(const Factions& acFactions) noexcept
{
    RemoveFromAllFactions();

    auto& modSystem = World::Get().GetModSystem();

    for (const auto& entry : acFactions.NpcFactions)
    {
        auto* pForm = GetById(modSystem.GetGameId(entry.Id));
        auto* pFaction = Cast<TESFaction>(pForm);
        if (pFaction)
        {
            SetFactionRank(pFaction, entry.Rank);
        }
    }

    for (const auto& entry : acFactions.ExtraFactions)
    {
        auto* pForm = GetById(modSystem.GetGameId(entry.Id));
        auto* pFaction = Cast<TESFaction>(pForm);
        if (pFaction)
        {
            SetFactionRank(pFaction, entry.Rank);
        }
    }
}

void Actor::SetFactionRank(const TESFaction* acpFaction, int8_t aRank) noexcept
{
    PAPYRUS_FUNCTION(void, Actor, SetFactionRank, const TESFaction*, int8_t);
    s_pSetFactionRank(this, acpFaction, aRank);
}

void Actor::SetActorInventory(const Inventory& acInventory) noexcept
{
    spdlog::info("Setting actor inventory, form id: {:X}", formID);

    UnEquipAll();

    SetInventory(acInventory);
}

void Actor::UnEquipAll() noexcept
{
    TP_THIS_FUNCTION(TUnEquipAll, void, Actor);
    POINTER_FALLOUT4(TUnEquipAll, s_unequipAll, 1260317);
    TiltedPhoques::ThisCall(s_unequipAll, this);
}

void Actor::RemoveFromAllFactions() noexcept
{
    PAPYRUS_FUNCTION(void, Actor, RemoveFromAllFactions);
    s_pRemoveFromAllFactions(this);
}

bool Actor::IsDead() const noexcept
{
    PAPYRUS_FUNCTION(bool, Actor, IsDead);
    return s_pIsDead(this);
}

void Actor::Kill() noexcept
{
    PAPYRUS_FUNCTION(void, Actor, Kill, void*);
    s_pKill(this, NULL);
}

void Actor::Reset() noexcept
{
    using ObjectReference = TESObjectREFR;
    PAPYRUS_FUNCTION(void, ObjectReference, Reset, int, TESObjectREFR*);
    s_pReset(this, 0, nullptr);
}

void Actor::Respawn() noexcept
{
    Resurrect(false, true);
    Reset();
}

// TODO(cosideci): this is flawed, since we need to equip specific stacks.
void Actor::ProcessScriptedEquip(TESBoundObject* apObj, bool abEquipLockState, bool abSilent) noexcept
{
    ScopedEquipOverride _;

    TP_THIS_FUNCTION(TProcessScriptedEquip, void, Actor, TESBoundObject*, bool, bool);
    POINTER_FALLOUT4(TProcessScriptedEquip, processScriptedEquip, 868002);
    TiltedPhoques::ThisCall(processScriptedEquip, this, apObj, abEquipLockState, abSilent);
}

void Actor::DropOrPickUpObject(const Inventory::Entry& arEntry, NiPoint3* apPoint, NiPoint3* apRotate) noexcept
{
    ModSystem& modSystem = World::Get().GetModSystem();

    uint32_t objectId = modSystem.GetGameId(arEntry.BaseId);
    TESBoundObject* pObject = Cast<TESBoundObject>(TESForm::GetById(objectId));
    if (!pObject)
    {
        spdlog::warn("Object to drop not found, {:X}:{:X}.", arEntry.BaseId.ModId, arEntry.BaseId.BaseId);
        return;
    }

    if (arEntry.Count < 0)
        DropObject(pObject, -arEntry.Count, apPoint, apRotate);
    // TODO: pick up
}

void Actor::DropObject(TESBoundObject* apObject, int32_t aCount, NiPoint3* apPoint, NiPoint3* apRotate) noexcept
{
    BGSObjectInstance object(apObject, nullptr);

    TP_THIS_FUNCTION(TDropObject, BSPointerHandle<TESObjectREFR>*, Actor, BSPointerHandle<TESObjectREFR>*, BGSObjectInstance*, void*, int32_t, NiPoint3*, NiPoint3*);
    POINTER_FALLOUT4(TDropObject, dropObject, 1482293);

    BSPointerHandle<TESObjectREFR> result{};
    TiltedPhoques::ThisCall(dropObject, this, &result, &object, nullptr, aCount, apPoint, apRotate);
}

void Actor::UnequipItem(TESBoundObject* apObject) noexcept
{
    ScopedEquipOverride _;

    PAPYRUS_FUNCTION(void, Actor, UnequipItem, TESBoundObject*, bool, bool);
    s_pUnequipItem(this, apObject, false, true);
}

TP_THIS_FUNCTION(TDamageActor, bool, Actor, float aDamage, Actor* apHitter);
static TDamageActor* RealDamageActor = nullptr;

bool TP_MAKE_THISCALL(HookDamageActor, Actor, float aDamage, Actor* apHitter)
{
    const auto pExHittee = apThis->GetExtension();
    if (pExHittee->IsLocalPlayer())
    {
        World::Get().GetRunner().Trigger(HealthChangeEvent(apThis->formID, -aDamage));
        return TiltedPhoques::ThisCall(RealDamageActor, apThis, aDamage, apHitter);
    }
    else if (pExHittee->IsRemotePlayer())
    {
        return false;
    }

    if (apHitter)
    {
        const auto pExHitter = apHitter->GetExtension();
        if (pExHitter->IsLocalPlayer())
        {
            World::Get().GetRunner().Trigger(HealthChangeEvent(apThis->formID, -aDamage));
            return TiltedPhoques::ThisCall(RealDamageActor, apThis, aDamage, apHitter);
        }
        if (pExHitter->IsRemotePlayer())
        {
            return false;
        }
    }

    if (pExHittee->IsLocal())
    {
        World::Get().GetRunner().Trigger(HealthChangeEvent(apThis->formID, -aDamage));
        return TiltedPhoques::ThisCall(RealDamageActor, apThis, aDamage, apHitter);
    }
    else
    {
        return false;
    }
}

TP_THIS_FUNCTION(TApplyActorEffect, void, ActiveEffect, Actor* apTarget, float aEffectValue, ActorValueInfo* apActorValueInfo);
static TApplyActorEffect* RealApplyActorEffect = nullptr;

void TP_MAKE_THISCALL(HookApplyActorEffect, ActiveEffect, Actor* apTarget, float aEffectValue, ActorValueInfo* apActorValueInfo)
{
    const auto* pValueModEffect = Cast<ValueModifierEffect>(apThis);

    if (pValueModEffect && apTarget)
    {
        ActorValueInfo* pHealthActorValueInfo = apTarget->GetActorValueInfo(ActorValueInfo::kHealth);
        if (pValueModEffect->actorValueInfo == pHealthActorValueInfo && aEffectValue > 0.0f)
        {
            if (apTarget->GetExtension())
            {
                const auto pExTarget = apTarget->GetExtension();
                if (pExTarget->IsLocal())
                {
                    World::Get().GetRunner().Trigger(HealthChangeEvent(apTarget->formID, aEffectValue));
                    return TiltedPhoques::ThisCall(RealApplyActorEffect, apThis, apTarget, aEffectValue, apActorValueInfo);
                }
                return;
            }
        }
    }

    return TiltedPhoques::ThisCall(RealApplyActorEffect, apThis, apTarget, aEffectValue, apActorValueInfo);
}

TP_THIS_FUNCTION(TRunDetection, void, void, ActorKnowledge*);
static TRunDetection* RealRunDetection = nullptr;

void TP_MAKE_THISCALL(HookRunDetection, void, ActorKnowledge* apTarget)
{
    auto pOwner = TESObjectREFR::GetByHandle(apTarget->hOwner);
    auto pTarget = TESObjectREFR::GetByHandle(apTarget->hTarget);

    if (pOwner && pTarget)
    {
        auto pOwnerActor = Cast<Actor>(pOwner);
        auto pTargetActor = Cast<Actor>(pTarget);
        if (pOwnerActor && pTargetActor)
        {
            if (pOwnerActor->GetExtension()->IsRemotePlayer() && pTargetActor->GetExtension()->IsLocalPlayer())
            {
                spdlog::debug("Cancelling detection from remote player to local player");
                return;
            }
        }
    }

    return TiltedPhoques::ThisCall(RealRunDetection, apThis, apTarget);
}

TP_THIS_FUNCTION(TSpeakSoundFunction, float, Actor, const char* apName, uint32_t* aSoundHand, void* apArchTypeAnimation, int32_t aiStringLength, bool abSetEmotion, void* apOutputModel, bool abQueue, bool abLip, bool abPCapcall);
static TSpeakSoundFunction* RealSpeakSoundFunction = nullptr;

float TP_MAKE_THISCALL(HookSpeakSoundFunction, Actor, const char* apName, uint32_t* aSoundHand, void* apArchTypeAnimation, int32_t aiStringLength, bool abSetEmotion, void* apOutputModel, bool abQueue, bool abLip, bool abPCapcall)
{
    if (apName && apThis->GetExtension()->IsLocal())
        World::Get().GetRunner().Trigger(DialogueEvent(apThis->formID, apName));

    return TiltedPhoques::ThisCall(RealSpeakSoundFunction, apThis, apName, aSoundHand, apArchTypeAnimation, aiStringLength, abSetEmotion, apOutputModel, abQueue, abLip, abPCapcall);
}

void Actor::SpeakSound(const char* pFile)
{
    uint32_t handle[4]{};
    handle[0] = -1;
    TiltedPhoques::ThisCall(RealSpeakSoundFunction, this, pFile, handle, nullptr, 0, false, nullptr, false, true, false);
}

TP_THIS_FUNCTION(TProcessTracking, void, Actor, float aDelta, NiAVObject* apHead);
static TProcessTracking* RealProcessTracking = nullptr;

// Remote players get their head track target from the owner, see InterpolationSystem (after upstream dev-ft c99b3483).
void TP_MAKE_THISCALL(HookProcessTracking, Actor, float aDelta, NiAVObject* apHead)
{
    if (apThis->GetExtension()->IsRemotePlayer())
        return;

    TiltedPhoques::ThisCall(RealProcessTracking, apThis, aDelta, apHead);
}

TP_THIS_FUNCTION(TUpdateMovementPrimary, void, Actor, float);
static TUpdateMovementPrimary* RealUpdateMovementPrimary = nullptr;

// Remote actors replay the owner's movement, so skip local movement but keep the
// controller step valid for ForcePosition (after upstream dev-ft 0a5e80bf).
void TP_MAKE_THISCALL(HookUpdateMovementPrimary, Actor, float aDeltaTime)
{
    if (apThis->GetExtension()->IsRemote())
    {
        if (apThis->currentProcess)
        {
            if (auto* pController = apThis->currentProcess->GetCharController())
                pController->UpdateStepTiming(aDeltaTime);
        }
        return;
    }

    TiltedPhoques::ThisCall(RealUpdateMovementPrimary, apThis, aDeltaTime);
}

// WeaponHandlerHelper, run by the weaponDraw and weaponSheathe animation events
using TWeaponHandler = void(Actor*);
static TWeaponHandler* RealWeaponDrawHandler = nullptr;
static TWeaponHandler* RealWeaponSheatheHandler = nullptr;

// The handlers only show or hide the weapon while the actor state is still mid draw or sheathe.
// Remote actors get that state from their owner, usually already past it, so their weapon would
// stay hidden after drawing and visible after sheathing.
static void HookWeaponDrawHandler(Actor* apActor)
{
    RealWeaponDrawHandler(apActor);

    if (apActor->currentProcess && apActor->GetExtension()->IsRemote())
        apActor->currentProcess->SetWeaponBonesCulled(apActor, false, AIProcess::kWeaponCullWeaponSwitch);
}

static void HookWeaponSheatheHandler(Actor* apActor)
{
    RealWeaponSheatheHandler(apActor);

    if (apActor->currentProcess && apActor->GetExtension()->IsRemote())
        apActor->currentProcess->SetWeaponBonesCulled(apActor, true, AIProcess::kWeaponCullWeaponSwitch);
}

// Inventory changes of actors (after upstream dev-ft 06da006e, f36289ae and 365c369c). AI updates run on job threads,
// so ownership is resolved when the runner hands the event to the main thread, see InventoryService.
static void QueueActorInventoryChange(InventoryChangeEvent aEvent, TESObjectREFR* apTransferReference)
{
    aEvent.IsPlayerTransfer = apTransferReference && apTransferReference == PlayerCharacter::Get();
    World::Get().GetRunner().Trigger(std::move(aEvent));
}

static Inventory::Entry MakeInventoryEntry(const TESBoundObject* apObject, int32_t aCount)
{
    Inventory::Entry item{};
    World::Get().GetModSystem().GetServerModId(apObject->formID, item.BaseId);
    item.Count = aCount;
    return item;
}

TP_THIS_FUNCTION(TAddObjectToContainer, void, Actor, TESBoundObject*, ExtraDataList**, int32_t, TESObjectREFR*, TESObjectREFR::ITEM_REMOVE_REASON);
static TAddObjectToContainer* RealAddObjectToContainer = nullptr;

// Picking up, buying, crafting and transfers all end up here.
void TP_MAKE_THISCALL(HookAddObjectToContainer, Actor, TESBoundObject* apObject, ExtraDataList** apExtra, int32_t aCount, TESObjectREFR* apOldContainer,
                      TESObjectREFR::ITEM_REMOVE_REASON aReason)
{
    // The local player is sent from HookAddInventoryItem, which this also ends up in.
    if (apObject && aCount > 0 && apThis != PlayerCharacter::Get() && !ScopedInventoryOverride::IsOverriden())
        QueueActorInventoryChange(InventoryChangeEvent(apThis->formID, MakeInventoryEntry(apObject, aCount)), apOldContainer);

    TiltedPhoques::ThisCall(RealAddObjectToContainer, apThis, apObject, apExtra, aCount, apOldContainer, aReason);
}

TP_THIS_FUNCTION(TRemoveItem, BSPointerHandle<TESObjectREFR>*, Actor, BSPointerHandle<TESObjectREFR>*, TESObjectREFR::RemoveItemData*);
static TRemoveItem* RealRemoveItem = nullptr;

BSPointerHandle<TESObjectREFR>* TP_MAKE_THISCALL(HookRemoveItem, Actor, BSPointerHandle<TESObjectREFR>* apResult, TESObjectREFR::RemoveItemData* apData)
{
    if (!apData || !apData->pObject || apData->iNumber <= 0 || ScopedInventoryOverride::IsOverriden())
    {
        ScopedEquipOverride _;
        return TiltedPhoques::ThisCall(RealRemoveItem, apThis, apResult, apData);
    }

    const bool drop = apData->eReason == TESObjectREFR::IRR_DROPPING;
    // The engine asks for INT_MAX to mean "all of them".
    const auto count = static_cast<int32_t>(std::min<int64_t>(apData->iNumber, apThis->GetItemCountInInventory(apData->pObject)));
    auto* pObject = apData->pObject;
    auto* pOtherContainer = apData->pOtherContainer;

    BSPointerHandle<TESObjectREFR>* pResult = nullptr;
    {
        ScopedEquipOverride _;
        pResult = TiltedPhoques::ThisCall(RealRemoveItem, apThis, apResult, apData);
    }

    if (count > 0)
    {
        InventoryChangeEvent event(apThis->formID, MakeInventoryEntry(pObject, -count), drop);
        // A drop returns the reference it put in the world
        if (drop && pResult)
        {
            if (auto* pDropped = TESObjectREFR::GetByHandle(pResult->handle.iBits))
                event.DroppedRefId = pDropped->formID;
        }
        QueueActorInventoryChange(std::move(event), pOtherContainer);
    }

    return pResult;
}

TP_THIS_FUNCTION(TPickUpObject, void, Actor, TESObjectREFR*, int32_t, bool);
TP_THIS_FUNCTION(TPlayerPickUpObject, bool, Actor, TESObjectREFR*, int32_t, bool);
static TPickUpObject* RealPickUpObject = nullptr;
static TPlayerPickUpObject* RealPlayerPickUpObject = nullptr;

// Non temporary objects exist on every client and are removed there through activation sync.
static void QueuePickUp(Actor* apActor, TESObjectREFR* apObject, int32_t aCount)
{
    if (!apObject || aCount <= 0 || ScopedInventoryOverride::IsOverriden())
        return;

    auto* pBase = Cast<TESBoundObject>(apObject->baseForm);
    if (!pBase)
        return;

    const bool updateClients = apObject->IsTemporary() && !ScopedActivateOverride::IsOverriden();
    QueueActorInventoryChange(InventoryChangeEvent(apActor->formID, MakeInventoryEntry(pBase, aCount), false, updateClients), nullptr);

    // Other clients have their own copy of a dropped item, see InventoryService
    if (updateClients && apActor->GetExtension()->IsLocal())
        World::Get().GetRunner().Trigger(DroppedItemPickupEvent{apObject->formID, pBase->formID, aCount});
}

void TP_MAKE_THISCALL(HookPickUpObject, Actor, TESObjectREFR* apObject, int32_t aCount, bool aPlaySounds)
{
    QueuePickUp(apThis, apObject, aCount);
    ScopedInventoryOverride _;
    TiltedPhoques::ThisCall(RealPickUpObject, apThis, apObject, aCount, aPlaySounds);
}

bool TP_MAKE_THISCALL(HookPlayerPickUpObject, Actor, TESObjectREFR* apObject, int32_t aCount, bool aPlaySounds)
{
    QueuePickUp(apThis, apObject, aCount);
    ScopedInventoryOverride _;
    return TiltedPhoques::ThisCall(RealPlayerPickUpObject, apThis, apObject, aCount, aPlaySounds);
}

static TiltedPhoques::Initializer s_specificReferencesHooks(
    []()
    {
        POINTER_FALLOUT4(TActorConstructor, s_actorCtor, 1027500);
        POINTER_FALLOUT4(TActorConstructor2, s_actorCtor2, 1331728);
        POINTER_FALLOUT4(TActorDestructor, s_actorDtor, 1104082);
        POINTER_FALLOUT4(TDamageActor, s_damageActor, 1539010);
        // TODO: not sure about this ID, seems to interfere with jump when hooked?
        POINTER_FALLOUT4(TApplyActorEffect, s_applyActorEffect, 703726);
        POINTER_FALLOUT4(TRunDetection, s_runDetection, 906784);
        POINTER_FALLOUT4(TSpeakSoundFunction, s_speakSoundFunction, 1567996);

        RealActorConstructor = s_actorCtor.Get();
        RealActorConstructor2 = s_actorCtor2.Get();
        RealActorDestructor = s_actorDtor.Get();
        RealDamageActor = s_damageActor.Get();
        RealApplyActorEffect = s_applyActorEffect.Get();
        RealRunDetection = s_runDetection.Get();
        RealSpeakSoundFunction = s_speakSoundFunction.Get();

        TP_HOOK(&RealActorConstructor, HookActorContructor);
        TP_HOOK(&RealActorConstructor2, HookActorContructor2);
        TP_HOOK(&RealActorDestructor, HookActorDestructor);
        TP_HOOK(&RealDamageActor, HookDamageActor);
        TP_HOOK(&RealApplyActorEffect, HookApplyActorEffect);
        TP_HOOK(&RealRunDetection, HookRunDetection);
        TP_HOOK(&RealSpeakSoundFunction, HookSpeakSoundFunction);

        // These have no known 1.10.163 ID, see AGENTS.md rule 3.
        if (VersionDb::Get().IsFallout4NextGen())
        {
            POINTER_FALLOUT4(TWeaponHandler, s_weaponDrawHandler, 0xF0000006);
            POINTER_FALLOUT4(TWeaponHandler, s_weaponSheatheHandler, 0xF0000007);

            RealWeaponDrawHandler = s_weaponDrawHandler.Get();
            RealWeaponSheatheHandler = s_weaponSheatheHandler.Get();

            TP_HOOK(&RealWeaponDrawHandler, HookWeaponDrawHandler);
            TP_HOOK(&RealWeaponSheatheHandler, HookWeaponSheatheHandler);

            // Actor::AddObjectToContainer, Actor::RemoveItem, Actor::PickUpObject, PlayerCharacter::PickUpObject
            POINTER_FALLOUT4(TAddObjectToContainer, s_addObjectToContainer, 0xF0000008);
            POINTER_FALLOUT4(TRemoveItem, s_removeItem, 0xF0000009);
            POINTER_FALLOUT4(TPickUpObject, s_pickUpObject, 0xF000000A);
            POINTER_FALLOUT4(TPlayerPickUpObject, s_playerPickUpObject, 0xF000000B);

            RealAddObjectToContainer = s_addObjectToContainer.Get();
            RealRemoveItem = s_removeItem.Get();
            RealPickUpObject = s_pickUpObject.Get();
            RealPlayerPickUpObject = s_playerPickUpObject.Get();

            TP_HOOK(&RealAddObjectToContainer, HookAddObjectToContainer);
            TP_HOOK(&RealRemoveItem, HookRemoveItem);
            TP_HOOK(&RealPickUpObject, HookPickUpObject);
            TP_HOOK(&RealPlayerPickUpObject, HookPlayerPickUpObject);

            // Actor::ProcessTracking, vtable slot 301, PlayerCharacter does not override it
            POINTER_FALLOUT4(TProcessTracking, s_processTracking, 0xF0000012);
            RealProcessTracking = s_processTracking.Get();
            TP_HOOK(&RealProcessTracking, HookProcessTracking);

            // Actor::UpdateMovementPrimary, NG id 2229759
            POINTER_FALLOUT4(TUpdateMovementPrimary, s_updateMovementPrimary, 0xF0000014);
            RealUpdateMovementPrimary = s_updateMovementPrimary.Get();
            TP_HOOK(&RealUpdateMovementPrimary, HookUpdateMovementPrimary);
        }
    });

#include <TiltedOnlinePCH.h>
#include <Games/References.h>
#include <World.h>

#include <Events/ActivateEvent.h>
#include <Events/InventoryChangeEvent.h>

#include <Forms/TESBoundObject.h>
#include <Forms/TESObjectARMO.h>
#include <Forms/TESObjectWEAP.h>
#include <Forms/BGSObjectInstance.h>

#include <EquipManager.h>

#include <Games/Overrides.h>

TP_THIS_FUNCTION(TActivate, bool, TESObjectREFR, TESObjectREFR* apActivator, TESBoundObject* apObjectToGet, int32_t aCount, bool aDefaultProcessing, bool aFromScript, bool aIsLooping);
TP_THIS_FUNCTION(TAddInventoryItem, void, TESObjectREFR, TESBoundObject* apObject, ExtraDataList* apExtraData, uint32_t aCount, TESObjectREFR* apOldContainer, void* apUnk1, void* apUnk2);
TP_THIS_FUNCTION(TRemoveInventoryItem, uint32_t*, TESObjectREFR, uint32_t* apUnk1, void* apUnk2);

static TActivate* RealActivate = nullptr;
static TAddInventoryItem* RealAddInventoryItem = nullptr;
static TRemoveInventoryItem* RealRemoveInventoryItem = nullptr;

Inventory TESObjectREFR::GetInventory() const noexcept
{
    // TODO: inventory list has RWLock, should probably use?

    Inventory inventory{};
    if (!pInventoryList)
        return inventory;

    auto& modSystem = World::Get().GetModSystem();

    for (auto& item : pInventoryList->DataA)
    {
        if (!item.pObject || !item.spStackData)
            continue;

        GameId baseId{};
        modSystem.GetServerModId(item.pObject->formID, baseId);

        for (auto* pStack = item.spStackData; pStack; pStack = pStack->spNextStack)
        {
            Inventory::Entry entry{};
            entry.BaseId = baseId;
            entry.Count = pStack->uiCount;

            // If an item with multiple copies is equipped, they will be in the same stack.
            // The stacks only make distinctions between modified items.
            if (pStack->usFlags != BGSInventoryItem::Stack::Flag::INV_SLOT_INDEX_1)
                entry.ExtraWorn = true;

            for (const uint32_t modId : GetStackMods(pStack))
                modSystem.GetServerModId(modId, entry.Mods.emplace_back());

            inventory.Entries.push_back(std::move(entry));
        }
    }

    return inventory;
}

void TESObjectREFR::SetInventory(const Inventory& aInventory) noexcept
{
    ScopedInventoryOverride _;

    RemoveAllItems();

    for (const Inventory::Entry& entry : aInventory.Entries)
    {
        if (entry.Count != 0)
            AddOrRemoveItem(entry);
    }
}

void TESObjectREFR::RemoveAllItems() noexcept
{
    using TRemoveAllItems = void(void*, void*, TESObjectREFR*, TESObjectREFR*, bool);
    POINTER_FALLOUT4(TRemoveAllItems, s_removeAllItems, 534058);
    s_removeAllItems(nullptr, nullptr, this, nullptr, false);
}

int64_t TESObjectREFR::GetItemCountInInventory(const TESBoundObject* apObject) const noexcept
{
    if (!pInventoryList || !apObject)
        return 0;

    BSReadLockGuard _(pInventoryList->RWLock);

    int64_t count = 0;
    for (auto& item : pInventoryList->DataA)
    {
        if (item.pObject != apObject)
            continue;

        for (auto* pStack = item.spStackData; pStack; pStack = pStack->spNextStack)
            count += pStack->uiCount;
    }

    return count;
}

// Object mods, after upstream dev-ft b50da583. Layouts as in CommonLibF4: BGSObjectInstanceExtra::values (0x18) is a
// BSTDataBuffer<1> { buffer, size } whose block table follows the data; block 0 holds BGSMod::ObjectIndexData.
Vector<uint32_t> TESObjectREFR::GetStackMods(const BGSInventoryItem::Stack* apStack) noexcept
{
    struct ObjectIndexData
    {
        uint32_t formId;
        uint8_t index;
        uint8_t rank;
        uint8_t disabled;
    };
    static_assert(sizeof(ObjectIndexData) == 8);

    struct DataBuffer
    {
        const uint8_t* buffer;
        uint32_t size;
    };

    Vector<uint32_t> mods;
    if (!apStack || !apStack->spExtra)
        return mods;

    const auto* pInstance = apStack->spExtra->GetByType(ExtraDataType::ObjectInstance);
    if (!pInstance)
        return mods;

    const auto* pValues = *reinterpret_cast<const DataBuffer* const*>(reinterpret_cast<const uint8_t*>(pInstance) + 0x18);
    if (!pValues || !pValues->buffer)
        return mods;

    // Block { size : 24, id : 8 }
    const uint32_t block = *reinterpret_cast<const uint32_t*>(pValues->buffer + pValues->size);
    if ((block >> 24) != 0)
        return mods;

    const auto* pData = reinterpret_cast<const ObjectIndexData*>(pValues->buffer);
    const uint32_t count = (block & 0xFFFFFF) / sizeof(ObjectIndexData);
    for (uint32_t i = 0; i < count; ++i)
    {
        if (!pData[i].disabled)
            mods.push_back(pData[i].formId);
    }

    return mods;
}

Vector<uint32_t> TESObjectREFR::GetItemMods(const TESBoundObject* apItem, uint32_t aStackId) const noexcept
{
    if (!pInventoryList || !apItem)
        return {};

    BSReadLockGuard _(pInventoryList->RWLock);

    for (auto& item : pInventoryList->DataA)
    {
        if (item.pObject != apItem)
            continue;

        auto* pStack = item.spStackData;
        for (uint32_t i = 0; pStack && i < aStackId; ++i)
            pStack = pStack->spNextStack;

        return GetStackMods(pStack);
    }

    return {};
}

// Same steps as Papyrus ObjectReference.AttachModToInventoryItem, which only mods singular items.
void TESObjectREFR::AttachItemMods(TESBoundObject* apItem, const Vector<GameId>& acMods) noexcept
{
    // The Papyrus helper only has a next-gen ID, see AGENTS.md rule 3.
    if (!apItem || acMods.empty() || !VersionDb::Get().IsFallout4NextGen() || GetItemCountInInventory(apItem) != 1)
        return;

    using TModifyInventoryItemMod = bool(void*, uint32_t, TESObjectREFR*, TESBoundObject*, TESForm*, bool);
    POINTER_FALLOUT4(TModifyInventoryItemMod, s_modifyInventoryItemMod, 0xF000000C);

    ScopedInventoryOverride inventoryOverride;
    ScopedEquipOverride equipOverride;

    auto& modSystem = World::Get().GetModSystem();
    for (const auto& modId : acMods)
    {
        if (auto* pMod = TESForm::GetById(modSystem.GetGameId(modId)))
            s_modifyInventoryItemMod.Get()(nullptr, 0, this, apItem, pMod, true);
    }
}

void TESObjectREFR::AddOrRemoveItem(const Inventory::Entry& arEntry) noexcept
{
    ModSystem& modSystem = World::Get().GetModSystem();

    uint32_t objectId = modSystem.GetGameId(arEntry.BaseId);
    TESBoundObject* pObject = Cast<TESBoundObject>(TESForm::GetById(objectId));
    if (!pObject)
    {
        spdlog::warn("{}: Object to add not found, {:X}:{:X}.", __FUNCTION__, arEntry.BaseId.ModId, arEntry.BaseId.BaseId);
        return;
    }

    if (arEntry.Count > 0)
    {
        ExtraDataList list{};
        AddObjectToContainer(pObject, &list, arEntry.Count, nullptr);
        AttachItemMods(pObject, arEntry.Mods);

        if (arEntry.IsWorn())
        {
            if (Actor* pActor = Cast<Actor>(this))
            {
                BGSObjectInstance object(pObject, nullptr);
                EquipManager::Get()->EquipObject(pActor, object, 0, arEntry.Count, nullptr, false, true, false, false, false);
            }
        }
    }
    else if (arEntry.Count < 0)
    {
        RemoveItemData data{};
        data.pObject = pObject;
        // RemoveItemData takes the number to remove, not the signed change
        data.iNumber = -arEntry.Count;
        // TODO(cosideci): is NONE valid?
        data.eReason = ITEM_REMOVE_REASON::IRR_NONE;
        data.pOtherContainer = nullptr;
        data.pDropLoc = nullptr;
        data.pRotate = nullptr;

        RemoveItem(&data);
    }
}

ActorValueInfo* TESObjectREFR::GetActorValueInfo(uint32_t aId) const noexcept
{
    using TGetActorValueInfoArray = ActorValueInfo**();

    POINTER_FALLOUT4(TGetActorValueInfoArray, s_getActorValueInfoArray, 405390);

    // Ids also come from the network
    if (aId >= ActorValueInfo::kActorValueCount)
        return nullptr;

    ActorValueInfo** actorValueInfoArray = s_getActorValueInfoArray.Get()();

    return actorValueInfoArray[aId];
}

const BGSEquipSlot* TESObjectREFR::GetEquipSlot(uint32_t aEquipIndex) const noexcept
{
    TP_THIS_FUNCTION(TGetEquipSlot, const BGSEquipSlot*, const TESObjectREFR, uint32_t);

    POINTER_FALLOUT4(TGetEquipSlot, getEquipSlot, 180923);

    return TiltedPhoques::ThisCall(getEquipSlot, this, aEquipIndex);
}

bool TESObjectREFR::Activate(TESObjectREFR* apActivator, TESBoundObject* apObjectToGet, int32_t aCount, bool aDefaultProcessing, bool aFromScript, bool aIsLooping) noexcept
{
    return TiltedPhoques::ThisCall(RealActivate, this, apActivator, apObjectToGet, aCount, aDefaultProcessing, aFromScript, aIsLooping);
}

bool TP_MAKE_THISCALL(HookActivate, TESObjectREFR, TESObjectREFR* apActivator, TESBoundObject* apObjectToGet, int aCount, bool aDefaultProcessing, bool aFromScript, bool aIsLooping)
{
    auto* pActivator = Cast<Actor>(apActivator);
    if (pActivator)
        World::Get().GetRunner().Trigger(ActivateEvent(apThis, pActivator, apObjectToGet, aCount, aDefaultProcessing, aFromScript, aIsLooping));

    return TiltedPhoques::ThisCall(RealActivate, apThis, apActivator, apObjectToGet, aCount, aDefaultProcessing, aFromScript, aIsLooping);
}

void TP_MAKE_THISCALL(HookAddInventoryItem, TESObjectREFR, TESBoundObject* apObject, ExtraDataList* apExtraData, uint32_t aCount, TESObjectREFR* apOldContainer, void* apUnk1, void* apUnk2)
{
    // Console and script AddItem, quest rewards and crafting add to the player here directly, without going through
    // Actor::AddObjectToContainer (after upstream dev-ft 365c369c). Other actors are sent from that hook in Actor.cpp.
    if (apThis == PlayerCharacter::Get() && apObject && aCount > 0 && !ScopedInventoryOverride::IsOverriden())
    {
        Inventory::Entry item{};
        World::Get().GetModSystem().GetServerModId(apObject->formID, item.BaseId);
        item.Count = static_cast<int32_t>(aCount);

        InventoryChangeEvent event(apThis->formID, std::move(item));
        event.IsPlayerTransfer = apOldContainer == PlayerCharacter::Get();
        World::Get().GetRunner().Trigger(std::move(event));
    }

    TiltedPhoques::ThisCall(RealAddInventoryItem, apThis, apObject, apExtraData, aCount, apOldContainer, apUnk1, apUnk2);
}

uint32_t* TP_MAKE_THISCALL(HookRemoveInventoryItem, TESObjectREFR, uint32_t* apUnk1, void* apUnk2)
{
    // TODO: ft
#if TP_SKYRIM64
    World::Get().GetRunner().Trigger(InventoryChangeEvent(apThis->formID));
#endif
    return TiltedPhoques::ThisCall(RealRemoveInventoryItem, apThis, apUnk1, apUnk2);
}

static TiltedPhoques::Initializer s_objectReferencesHooks(
    []()
    {
        POINTER_FALLOUT4(TActivate, s_activate, 753531);
        POINTER_FALLOUT4(TAddInventoryItem, s_addItem, 78185);
        POINTER_FALLOUT4(TRemoveInventoryItem, s_removeItem, 943233);

        RealActivate = s_activate.Get();
        RealAddInventoryItem = s_addItem.Get();
        RealRemoveInventoryItem = s_removeItem.Get();

        TP_HOOK(&RealActivate, HookActivate);
        TP_HOOK(&RealAddInventoryItem, HookAddInventoryItem);
        TP_HOOK(&RealRemoveInventoryItem, HookRemoveInventoryItem);
    });

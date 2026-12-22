#include <Services/InventoryService.h>

#include <Messages/RequestObjectInventoryChanges.h>
#include <Messages/NotifyObjectInventoryChanges.h>
#include <Messages/RequestInventoryChanges.h>
#include <Messages/NotifyInventoryChanges.h>
#include <Messages/RequestEquipmentChanges.h>
#include <Messages/NotifyEquipmentChanges.h>
#include <Messages/DrawWeaponRequest.h>
#include <Messages/NotifyDrawWeapon.h>
#include <Messages/RequestDroppedItemPickup.h>
#include <Messages/NotifyDroppedItemPickup.h>
#include <Messages/NotifyDroppedItem.h>

#include <Events/UpdateEvent.h>
#include <Events/InventoryChangeEvent.h>
#include <Events/EquipmentChangeEvent.h>
#include <Events/DroppedItemPickupEvent.h>
#include <Events/DisconnectedEvent.h>
#include <Forms/TESBoundObject.h>

#include <random>

#include <World.h>
#include <PlayerCharacter.h>
#include <Forms/TESObjectCELL.h>
#include <Actor.h>
#include <Structs/ObjectData.h>
#include <Forms/TESWorldSpace.h>
#include <Games/TES.h>
#include <Games/Overrides.h>
#include <EquipManager.h>
#include <Games/ActorExtension.h>
#include <Forms/TESNPC.h>

#if TP_FALLOUT4
#include <Forms/BGSObjectInstance.h>
#endif

#include <DefaultObjectManager.h>

InventoryService::InventoryService(World& aWorld, entt::dispatcher& aDispatcher, TransportService& aTransport) noexcept
    : m_world(aWorld)
    , m_dispatcher(aDispatcher)
    , m_transport(aTransport)
    // Ids from an earlier session must not match drops on another server
    , m_nextDropId(std::random_device{}())
{
    m_updateConnection = m_dispatcher.sink<UpdateEvent>().connect<&InventoryService::OnUpdate>(this);
    m_inventoryConnection = m_dispatcher.sink<InventoryChangeEvent>().connect<&InventoryService::OnInventoryChangeEvent>(this);
    m_droppedItemPickupConnection = m_dispatcher.sink<DroppedItemPickupEvent>().connect<&InventoryService::OnDroppedItemPickupEvent>(this);
    m_notifyDroppedItemPickupConnection = m_dispatcher.sink<NotifyDroppedItemPickup>().connect<&InventoryService::OnNotifyDroppedItemPickup>(this);
    m_notifyDroppedItemConnection = m_dispatcher.sink<NotifyDroppedItem>().connect<&InventoryService::OnNotifyDroppedItem>(this);
    m_disconnectedConnection = m_dispatcher.sink<DisconnectedEvent>().connect<&InventoryService::OnDisconnected>(this);
    m_equipmentConnection = m_dispatcher.sink<EquipmentChangeEvent>().connect<&InventoryService::OnEquipmentChangeEvent>(this);
    m_inventoryChangeConnection = m_dispatcher.sink<NotifyInventoryChanges>().connect<&InventoryService::OnNotifyInventoryChanges>(this);
    m_equipmentChangeConnection = m_dispatcher.sink<NotifyEquipmentChanges>().connect<&InventoryService::OnNotifyEquipmentChanges>(this);
}

void InventoryService::OnUpdate(const UpdateEvent& acUpdateEvent) noexcept
{
    RunWeaponStateUpdates();
}

void InventoryService::OnInventoryChangeEvent(const InventoryChangeEvent& acEvent) noexcept
{
    if (!m_transport.IsConnected())
        return;

    auto view = m_world.view<FormIdComponent>();

    const auto iter = std::find_if(std::begin(view), std::end(view), [view, formId = acEvent.FormId](auto entity) { return view.get<FormIdComponent>(entity).Id == formId; });

    if (iter == std::end(view))
        return;

    uint32_t serverId = 0;
    uint32_t ownershipEpoch = acEvent.OwnershipEpoch;
    if (acEvent.OwnershipEpoch != 0)
    {
        const auto* pLocalComponent = m_world.try_get<LocalComponent>(*iter);
        const auto* pRemoteComponent = m_world.try_get<RemoteComponent>(*iter);
        const bool ownershipMatches = (pLocalComponent && pLocalComponent->Id == acEvent.ServerId && pLocalComponent->OwnershipEpoch == acEvent.OwnershipEpoch)
            || (pRemoteComponent && pRemoteComponent->Id == acEvent.ServerId && pRemoteComponent->OwnershipEpoch == acEvent.OwnershipEpoch);

        if (!ownershipMatches)
        {
            spdlog::debug("Discarded an inventory change for actor {:X} because ownership changed after it was queued (epoch {})", acEvent.ServerId, acEvent.OwnershipEpoch);
            return;
        }

        serverId = acEvent.ServerId;
    }
    else if (Cast<Actor>(TESForm::GetById(acEvent.FormId)))
    {
        // The Fallout 4 hooks queue actor changes without an owner. Events reach this on the main thread, so the owner
        // is looked up here (the idea of upstream 21d85fa6): only actors we own at a current epoch are sent.
        const auto* pLocalComponent = m_world.try_get<LocalComponent>(*iter);
        const auto* pRemoteComponent = m_world.try_get<RemoteComponent>(*iter);
        if (pLocalComponent && pLocalComponent->OwnershipEpoch != 0)
        {
            serverId = pLocalComponent->Id;
            ownershipEpoch = pLocalComponent->OwnershipEpoch;
        }
        // The player's own changes to someone else's actor (looting, pickpocketing) are relayed to its owner.
        else if (acEvent.IsPlayerTransfer && pRemoteComponent && pRemoteComponent->OwnershipEpoch != 0)
        {
            serverId = pRemoteComponent->Id;
            ownershipEpoch = pRemoteComponent->OwnershipEpoch;
        }
        else
        {
            spdlog::debug("Discarded an inventory change for actor {:X} because it is not owned here", acEvent.FormId);
            return;
        }
    }
    else
    {

        const std::optional<uint32_t> serverIdRes = Utils::GetServerId(*iter);
        if (!serverIdRes)
        {
            spdlog::warn(
                "Discarded inventory change for form {:X} because it has no server entity (item {:X}, count {})", acEvent.FormId, acEvent.Item.BaseId.BaseId, acEvent.Item.Count);
            return;
        }
        serverId = *serverIdRes;
    }

    RequestInventoryChanges request;
    request.ServerId = serverId;
    request.OwnershipEpoch = ownershipEpoch;
    request.Item = acEvent.Item;
    request.Drop = acEvent.Drop;
    request.UpdateClients = acEvent.UpdateClients;

    if (acEvent.Drop && acEvent.DroppedRefId)
    {
        auto* pDropped = Cast<TESObjectREFR>(TESForm::GetById(acEvent.DroppedRefId));
        if (pDropped && pDropped->baseForm)
        {
            // The server sends it back on reconnect, a saved copy would be a duplicate
            pDropped->SetSkipSaveFlag(true);
            request.DropId = ++m_nextDropId;
            request.DropPosition = glm::vec3(pDropped->position.x, pDropped->position.y, pDropped->position.z);
            m_droppedItems[acEvent.DroppedRefId] = {serverId, request.DropId, pDropped->baseForm->formID};
        }
    }

    m_transport.Send(request);

    spdlog::info("Sending item request, item: {:X}, count: {}, target object: {:X}", acEvent.Item.BaseId.BaseId, acEvent.Item.Count, acEvent.FormId);
}

void InventoryService::OnEquipmentChangeEvent(const EquipmentChangeEvent& acEvent) noexcept
{
    if (!m_transport.IsConnected())
        return;

    auto view = m_world.view<FormIdComponent>();

    const auto iter = std::find_if(std::begin(view), std::end(view), [view, formId = acEvent.ActorId](auto entity) { return view.get<FormIdComponent>(entity).Id == formId; });

    if (iter == std::end(view))
        return;

    const auto* pLocalComponent = m_world.try_get<LocalComponent>(*iter);
    if (!pLocalComponent || pLocalComponent->OwnershipEpoch == 0)
    {
        spdlog::debug("Discarded an equipment change for actor {:X} because it is not owned here", acEvent.ActorId);
        return;
    }

    // The Fallout 4 hooks queue the change without an owner, it is looked up here on the main thread
    // (the idea of upstream 21d85fa6). A change queued with an owner must still match it.
    if (acEvent.OwnershipEpoch != 0 && (pLocalComponent->Id != acEvent.ServerId || pLocalComponent->OwnershipEpoch != acEvent.OwnershipEpoch))
    {
        spdlog::debug("Discarded an equipment change for actor {:X} because ownership changed after it was queued (epoch {})", acEvent.ServerId, acEvent.OwnershipEpoch);
        return;
    }

    Actor* pActor = Cast<Actor>(TESForm::GetById(acEvent.ActorId));
    if (!pActor)
        return;

    auto& modSystem = World::Get().GetModSystem();

    RequestEquipmentChanges request;
    request.ServerId = pLocalComponent->Id;
    request.OwnershipEpoch = pLocalComponent->OwnershipEpoch;

    if (!modSystem.GetServerModId(acEvent.EquipSlotId, request.EquipSlotId))
        return;
    if (!modSystem.GetServerModId(acEvent.ItemId, request.ItemId))
        return;

    request.Count = acEvent.Count;
    request.Unequip = acEvent.Unequip;
    request.IsSpell = acEvent.IsSpell;
    request.IsShout = acEvent.IsShout;
    request.IsAmmo = acEvent.IsAmmo;
    request.CurrentInventory = pActor->GetEquipment();
    for (const uint32_t modId : acEvent.Mods)
        modSystem.GetServerModId(modId, request.Mods.emplace_back());

    m_transport.Send(request);

    spdlog::info("Sending equipment request, item: {:X}, count: {}, target object: {:X}", acEvent.ItemId, acEvent.Count, acEvent.ActorId);
}

void InventoryService::OnNotifyInventoryChanges(const NotifyInventoryChanges& acMessage) noexcept
{
    if (acMessage.OwnershipEpoch != 0)
    {
        Actor* pActor = nullptr;

        const auto remoteEntity = Utils::FindRemoteEntityAtEpoch(acMessage.ServerId, acMessage.OwnershipEpoch);
        if (remoteEntity)
        {
            if (const auto* pFormIdComponent = m_world.try_get<FormIdComponent>(*remoteEntity))
                pActor = Cast<Actor>(TESForm::GetById(pFormIdComponent->Id));
        }
        else
        {
            // Remote interactions with our own actor, e.g. a player looting it, are relayed back to the owner.
            auto localView = m_world.view<LocalComponent, FormIdComponent>();
            const auto localIt = std::find_if(localView.begin(), localView.end(), [localView, &acMessage](const entt::entity aEntity)
            {
                const auto& localComponent = localView.get<LocalComponent>(aEntity);
                return localComponent.Id == acMessage.ServerId && localComponent.OwnershipEpoch == acMessage.OwnershipEpoch;
            });

            if (localIt != localView.end())
                pActor = Cast<Actor>(TESForm::GetById(localView.get<FormIdComponent>(*localIt).Id));
        }

        if (!pActor)
        {
            spdlog::debug("Discarded an inventory update for actor {:X} because epoch {} is no longer current", acMessage.ServerId, acMessage.OwnershipEpoch);
            return;
        }

        ScopedInventoryOverride _;

        if (acMessage.Drop)
            pActor->DropOrPickUpObject(acMessage.Item, nullptr, nullptr);
        else
            pActor->AddOrRemoveItem(acMessage.Item);

        return;
    }

    TESObjectREFR* pObject = Utils::GetByServerId<TESObjectREFR>(acMessage.ServerId);
    if (!pObject)
        return;

    ScopedInventoryOverride _;
    pObject->AddOrRemoveItem(acMessage.Item);
}

void InventoryService::OnNotifyEquipmentChanges(const NotifyEquipmentChanges& acMessage) noexcept
{
    const auto entity = Utils::FindRemoteEntityAtEpoch(acMessage.ServerId, acMessage.OwnershipEpoch);
    const auto* pFormIdComponent = entity ? m_world.try_get<FormIdComponent>(*entity) : nullptr;
    if (!pFormIdComponent)
    {
        spdlog::debug("Discarded an equipment update for actor {:X} because epoch {} is no longer current", acMessage.ServerId, acMessage.OwnershipEpoch);
        return;
    }

    Actor* pActor = Cast<Actor>(TESForm::GetById(pFormIdComponent->Id));
    if (!pActor)
        return;

    auto& modSystem = World::Get().GetModSystem();

    uint32_t itemId = modSystem.GetGameId(acMessage.ItemId);
    TESForm* pItem = TESForm::GetById(itemId);

    if (!pItem)
    {
        spdlog::error("Could not find inventory item {:X}:{:X}", acMessage.ItemId.ModId, acMessage.ItemId.BaseId);
        return;
    }

    uint32_t equipSlotId = modSystem.GetGameId(acMessage.EquipSlotId);
    TESForm* pEquipSlot = TESForm::GetById(equipSlotId);

#if TP_SKYRIM64
    uint32_t slotId = 0;
    if (pEquipSlot == DefaultObjectManager::Get().rightEquipSlot)
        slotId = 1;
#endif

    auto* pEquipManager = EquipManager::Get();

#if TP_SKYRIM64
    if (acMessage.IsSpell)
    {
        if (acMessage.Unequip)
            pEquipManager->UnEquipSpell(pActor, pItem, slotId);
        else
            pEquipManager->EquipSpell(pActor, pItem, slotId);

        return;
    }
    else if (acMessage.IsShout)
    {
        if (acMessage.Unequip)
            pEquipManager->UnEquipShout(pActor, pItem);
        else
            pEquipManager->EquipShout(pActor, pItem);

        return;
    }
#endif

#if TP_FALLOUT4
    auto* pObject = Cast<TESBoundObject>(pItem);
#endif

    // TODO: ExtraData necessary? probably
    if (acMessage.Unequip)
    {
#if TP_SKYRIM64
        pEquipManager->UnEquip(pActor, pItem, nullptr, acMessage.Count, pEquipSlot, false, true, false, false, nullptr);
#elif TP_FALLOUT4
        // TODO: this is flawed, little control over slots and extra data
        if (pObject)
            pActor->UnequipItem(pObject);
#endif
    }
    else
    {
        // Unequip all armor first, since the game won't auto unequip armor
#if TP_SKYRIM64
        Inventory wornArmor{};
        if (pItem->formType == FormType::Armor)
        {
            wornArmor = pActor->GetWornArmor();
            for (const auto& armor : wornArmor.Entries)
            {
                uint32_t armorId = modSystem.GetGameId(armor.BaseId);
                TESForm* pArmor = TESForm::GetById(armorId);
                if (pArmor)
                    pEquipManager->UnEquip(pActor, pArmor, nullptr, 1, pEquipSlot, false, true, false, false, nullptr);
            }
        }

        pEquipManager->Equip(pActor, pItem, nullptr, acMessage.Count, pEquipSlot, false, true, false, false);

        for (const auto& armor : wornArmor.Entries)
        {
            uint32_t armorId = modSystem.GetGameId(armor.BaseId);
            TESForm* pArmor = TESForm::GetById(armorId);
            if (pArmor)
                pEquipManager->Equip(pActor, pArmor, nullptr, 1, pEquipSlot, false, true, false, false);
        }
#elif TP_FALLOUT4
        // TODO(cosideci): same armor trick required for fallout 4?
        if (!pObject)
        {
            spdlog::warn("Cannot equip {:X}, it is not an item", itemId);
            return;
        }

        // A modded item needs the same mods here, the engine only attaches them to a single carried item
        if (!acMessage.Mods.empty())
        {
            if (!pActor->GetItemCountInInventory(pObject))
            {
                ScopedInventoryOverride _;
                ExtraDataList list{};
                pActor->AddObjectToContainer(pObject, &list, 1, nullptr);
            }
            pActor->AttachItemMods(pObject, acMessage.Mods);
        }

        BGSObjectInstance object(pObject, nullptr);
        EquipManager::Get()->EquipObject(pActor, object, 0, acMessage.Count, nullptr, false, true, false, false, false);
#endif
    }
}

void InventoryService::ApplyRemoteInventory(World& aWorld, const entt::entity aEntity, const Inventory& acInventory) noexcept
{
    // The spawn request's inventory is applied once the 3D loads, anything applied before that would be overwritten
    if (auto* pWaitingFor3D = aWorld.try_get<WaitingFor3D>(aEntity))
    {
        pWaitingFor3D->SpawnRequest.InventoryContent = acInventory;
        return;
    }

    const auto* pFormIdComponent = aWorld.try_get<FormIdComponent>(aEntity);
    Actor* pActor = pFormIdComponent ? Cast<Actor>(TESForm::GetById(pFormIdComponent->Id)) : nullptr;
    if (!pActor || !pActor->GetNiNode())
        return;

    const Inventory currentInventory = pActor->GetActorInventory();
    if (currentInventory.Entries != acInventory.Entries || currentInventory.CurrentMagicEquipment != acInventory.CurrentMagicEquipment)
        pActor->SetActorInventory(acInventory);
}

void InventoryService::RunWeaponStateUpdates() noexcept
{
    if (!m_transport.IsConnected())
        return;

    static std::chrono::steady_clock::time_point lastSendTimePoint;
    constexpr auto cDelayBetweenUpdates = 500ms;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastSendTimePoint < cDelayBetweenUpdates)
        return;

    lastSendTimePoint = now;

    auto view = m_world.view<FormIdComponent, LocalComponent>();

    for (auto entity : view)
    {
        const auto& formIdComponent = view.get<FormIdComponent>(entity);
        Actor* const pActor = Cast<Actor>(TESForm::GetById(formIdComponent.Id));
        if (!pActor)
            continue;

        auto& localComponent = view.get<LocalComponent>(entity);

        bool isWeaponDrawn = pActor->actorState.IsWeaponDrawn();
        if (isWeaponDrawn != localComponent.IsWeaponDrawn)
        {
            localComponent.IsWeaponDrawn = isWeaponDrawn;

            DrawWeaponRequest request;
            request.Id = localComponent.Id;
            request.IsWeaponDrawn = isWeaponDrawn;

            m_transport.Send(request);
        }
    }
}

void InventoryService::OnDroppedItemPickupEvent(const DroppedItemPickupEvent& acEvent) noexcept
{
    const auto it = m_droppedItems.find(acEvent.RefId);
    if (it == m_droppedItems.end())
    {
        spdlog::debug("Picked up temporary reference {:X} that is not a synced drop", acEvent.RefId);
        return;
    }

    const DroppedItem item = it->second;
    m_droppedItems.erase(it);

    if (item.BaseId != acEvent.BaseId || !m_transport.IsConnected())
        return;

    // Kept until the server confirms, it gets taken back if someone else got there first
    Inventory::Entry entry{};
    World::Get().GetModSystem().GetServerModId(acEvent.BaseId, entry.BaseId);
    entry.Count = acEvent.Count;
    m_pendingPickups[MakeDropKey(item.DropperId, item.DropId)] = entry;

    RequestDroppedItemPickup request;
    request.DropperId = item.DropperId;
    request.DropId = item.DropId;
    m_transport.Send(request);

    spdlog::info("Picked up dropped item {:X}:{:X}", item.DropperId, item.DropId);
}

void InventoryService::OnNotifyDroppedItemPickup(const NotifyDroppedItemPickup& acMessage) noexcept
{
    if (acMessage.Result != NotifyDroppedItemPickup::kTaken)
    {
        const auto pending = m_pendingPickups.find(MakeDropKey(acMessage.DropperId, acMessage.DropId));
        if (pending == m_pendingPickups.end())
            return;

        if (acMessage.Result == NotifyDroppedItemPickup::kDenied)
        {
            Inventory::Entry entry = pending->second;
            entry.Count = -entry.Count;
            // Not overridden, so the removal is synced like any other
            PlayerCharacter::Get()->AddOrRemoveItem(entry);
            spdlog::info("Dropped item {:X}:{:X} was already picked up by someone else", acMessage.DropperId, acMessage.DropId);
        }
        m_pendingPickups.erase(pending);
        return;
    }

    const auto it = FindDroppedItem(acMessage.DropperId, acMessage.DropId);
    if (it == m_droppedItems.end())
        return;

    // Temporary form ids get reused once the reference is gone, so check it is still the same item
    if (auto* pDropped = GetDroppedReference(*it))
        pDropped->Delete();

    m_droppedItems.erase(it);
}

void InventoryService::OnNotifyDroppedItem(const NotifyDroppedItem& acMessage) noexcept
{
#if defined(TP_FALLOUT4)
    // Sent again on every cell entry, keep the copy we already have
    if (const auto it = FindDroppedItem(acMessage.DropperId, acMessage.DropId); it != m_droppedItems.end())
    {
        if (GetDroppedReference(*it))
        {
            spdlog::debug("Dropped item {:X}:{:X} is already placed", acMessage.DropperId, acMessage.DropId);
            return;
        }
        m_droppedItems.erase(it);
    }

    auto& modSystem = World::Get().GetModSystem();
    auto* pBase = Cast<TESBoundObject>(TESForm::GetById(modSystem.GetGameId(acMessage.Item.BaseId)));
    auto* pCell = acMessage.CellId ? Cast<TESObjectCELL>(TESForm::GetById(modSystem.GetGameId(acMessage.CellId))) : nullptr;
    auto* pWorld = acMessage.WorldSpaceId ? Cast<TESWorldSpace>(TESForm::GetById(modSystem.GetGameId(acMessage.WorldSpaceId))) : nullptr;
    if (!pBase || (!pCell && !pWorld))
    {
        spdlog::warn("Cannot place dropped item {:X}:{:X}, base {}, cell {}, worldspace {}", acMessage.DropperId, acMessage.DropId, fmt::ptr(pBase), fmt::ptr(pCell), fmt::ptr(pWorld));
        return;
    }

    NiPoint3 position{};
    position.x = acMessage.Position.x;
    position.y = acMessage.Position.y;
    position.z = acMessage.Position.z;
    NiPoint3 rotation{};

    auto* pDropped = TESObjectREFR::GetByHandle(ModManager::Get()->Spawn(position, rotation, pCell, pWorld, pBase));
    if (!pDropped)
        return;

    // The item belongs to whoever dropped it, not to this client's save
    pDropped->SetSkipSaveFlag(true);
    if (acMessage.Item.Count > 1 && pDropped->extraData)
        pDropped->extraData->SetCount(static_cast<int16_t>(std::min(acMessage.Item.Count, 0x7FFF)));

    m_droppedItems[pDropped->formID] = {acMessage.DropperId, acMessage.DropId, pBase->formID};
    spdlog::info("Placed dropped item {:X}:{:X} ({:X} x{}) as {:X}", acMessage.DropperId, acMessage.DropId, pBase->formID, acMessage.Item.Count, pDropped->formID);
#endif
}

TiltedPhoques::Map<uint32_t, InventoryService::DroppedItem>::iterator InventoryService::FindDroppedItem(uint32_t aDropperId, uint32_t aDropId) noexcept
{
    return std::find_if(m_droppedItems.begin(), m_droppedItems.end(), [aDropperId, aDropId](const auto& acPair)
                        { return acPair.second.DropperId == aDropperId && acPair.second.DropId == aDropId; });
}

TESObjectREFR* InventoryService::GetDroppedReference(const std::pair<const uint32_t, DroppedItem>& acEntry) noexcept
{
    auto* pDropped = Cast<TESObjectREFR>(TESForm::GetById(acEntry.first));
    if (!pDropped || pDropped->IsDeleted() || !pDropped->baseForm || pDropped->baseForm->formID != acEntry.second.BaseId)
        return nullptr;
    return pDropped;
}

// Dropped items stay known, so that the ones the server sends again on reconnect are not placed twice
void InventoryService::OnDisconnected(const DisconnectedEvent&) noexcept
{
    m_pendingPickups.clear();
}

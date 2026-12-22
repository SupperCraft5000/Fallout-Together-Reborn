#pragma once

#include <ExtraData/ExtraDataList.h>
#include <Forms/TESBoundObject.h>

struct BGSInventoryItem
{
    struct Stack : BSIntrusiveRefCounted
    {
        // Bit flags, same as CommonLibF4. The field is only 16 bits wide, the two bytes behind it are padding.
        enum Flag : uint16_t
        {
            INV_SLOT_INDEX_1 = 1 << 0,
            INV_SLOT_INDEX_2 = 1 << 1,
            INV_SLOT_INDEX_3 = 1 << 2,
            INV_EQUIP_STATE_LOCKED = 1 << 3,
            INV_SHOULD_EQUIP = 1 << 4,
            INV_TEMPORARY = 1 << 5,
            INV_SLOT_MASK = INV_SLOT_INDEX_1 | INV_SLOT_INDEX_2 | INV_SLOT_INDEX_3,
        };

        bool IsEquipped() const noexcept { return (usFlags & INV_SLOT_MASK) != 0; }

        virtual ~Stack();

        Stack* spNextStack;
        ExtraDataList* spExtra;
        uint32_t uiCount;
        uint16_t usFlags;

        // TODO(cosideci): impl range based loop
#if 0
        struct Iterator 
        {
            Iterator(Stack* apEntry) : m_pEntry(apEntry) {}
            Iterator operator++() { m_pEntry = m_pEntry->spNextStack; return *this; }
            bool operator!=(const Iterator& acRhs) const { return m_pEntry != acRhs.m_pEntry; }
            T* operator*() const { return m_pEntry->data; }
        private:
            Stack* m_pEntry;
        };

        Iterator begin() 
        {
            return Iterator(&entry);
        }

        Iterator end()
        {
            return Iterator(nullptr);
        }
#endif
    };

    TESBoundObject* pObject;
    Stack* spStackData;
};

static_assert(offsetof(BGSInventoryItem::Stack, usFlags) == 0x24);
static_assert(sizeof(BGSInventoryItem::Stack) == 0x28);

static_assert(sizeof(BGSInventoryItem) == 0x10);

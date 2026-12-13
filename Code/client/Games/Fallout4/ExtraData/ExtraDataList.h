#pragma once

#include "ExtraData.h"

struct BaseExtraList
{
    BSExtraData* pHead;
    BSExtraData** ppTail;
    uint8_t* pFlags; // pFlags is 0x1B large
};

struct ExtraDataList : BSIntrusiveRefCounted
{
    static ExtraDataList* New() noexcept;

    bool Contains(ExtraDataType aType) const;
    void Set(ExtraDataType aType, bool aSet);

    bool Add(ExtraDataType aType, BSExtraData* apNewData);
    bool Remove(ExtraDataType aType, BSExtraData* apNewData);

    uint32_t GetCount() const;
    // ExtraDataList::SetCount, 1 or less removes the count. Next-gen only, see AGENTS.md rule 3.
    void SetCount(int16_t aCount) noexcept;

    void SetType(ExtraDataType aType, bool aClear);
    BSExtraData* GetByType(ExtraDataType type) const;

    BaseExtraList ExtraData;
    mutable BSReadWriteLock ExtraRWLock;
};

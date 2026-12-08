#pragma once

#if RMC

#  include "import/mkw/item/ItemType.hpp"
#  include "import/mkw/net/NetManager.hpp"
#  include "wwfcLibC.hpp"

namespace wwfc::mkw
{

// https://github.com/SeekyCt/mkw-structures/blob/master/eventhandler.h
class NetEventHandler
{
public:
    struct __attribute__((packed)) Packet {
        struct EventInfo {
            enum class EEventType : u8 {
                NO_EVENT        = 0,
                ITEM_USED       = 1,
                ITEM_THROWN     = 2,
                ITEM_OBJECT_HIT = 3,
                UNKNOWN_4       = 4,
                ITEM_LOCKED_ON  = 5,
                UNKNOWN_6       = 6,
                ITEM_DROPPED    = 7,
            };

            bool isItemObjectValid() const
            {
                EItemGeoObjType item = static_cast<EItemGeoObjType>(itemObject);

                if (item == EItemGeoObjType::EMPTY) {
                    return true;
                }

                return ItemDefaults::isObjectValid(item);
            }

            bool isValid() const
            {
                if (!isItemObjectValid()) {
                    return false;
                }

                EItemGeoObjType item = static_cast<EItemGeoObjType>(itemObject);

                switch (eventType) {
                case EEventType::NO_EVENT:
                    return item == EItemGeoObjType::EMPTY;
                case EEventType::ITEM_USED:
                    return ItemDefaults::canUse(ItemDefaults::ItemTypeFromGeoObjType(item));
                case EEventType::ITEM_THROWN:
                    return ItemDefaults::canThrow(ItemDefaults::ItemTypeFromGeoObjType(item));
                case EEventType::ITEM_OBJECT_HIT:
                    return ItemDefaults::canHitObject(item);
                case EEventType::ITEM_LOCKED_ON:
                    return ItemDefaults::canObjectLockOn(item);
                case EEventType::ITEM_DROPPED:
                    return ItemDefaults::canDropObject(item);
                default:
                    return true;
                }
            }

            u8 getEventDataSize() const
            {
                return GetEventDataSize(itemObject, eventType);
            }

            /* 0x00 */ EEventType eventType : 3;
            /* 0x00 */ u8         itemObject : 5;
        };

        static_assert(sizeof(EventInfo) == 0x01);

        struct ItemUsedEvent {
            bool isValid(u8 itemObject, u8 playerAid) const
            {
                EItemGeoObjType item = static_cast<EItemGeoObjType>(itemObject);

                switch (item) {
                case EItemGeoObjType::KUMO: {
                    u8 aid = NetManager::Instance()->m_playerNumToAidMap[playerNum];
                    return aid != 0xFF && aid == playerAid;
                }
                default: {
                    return true;
                }
                }
            }

            /* 0x00 */ u8 _00[0x02 - 0x00];
            /* 0x02 */ u8 playerNum;
        };

        static_assert(sizeof(ItemUsedEvent) == 0x03);

        bool containsInvalidItemObject() const
        {
            for (std::size_t n = 0; n < sizeof(eventInfo); n++) {
                if (!eventInfo[n].isItemObjectValid()) {
                    return true;
                }
            }

            return false;
        }

        bool isValid(u8 packetSize, u8 playerAid) const
        {
            std::size_t expectedPacketSize = sizeof(eventInfo);

            for (std::size_t n = 0; n < sizeof(eventInfo); n++) {
                if (!eventInfo[n].isValid()) {
                    return false;
                }

                expectedPacketSize += eventInfo[n].getEventDataSize();
            }

            if (expectedPacketSize != packetSize) {
                return false;
            }

            expectedPacketSize = 0;
            for (std::size_t n = 0; n < sizeof(eventInfo); n++) {
                EventInfo info       = eventInfo[n];
                u8        itemObject = info.itemObject;
                const u8* data       = eventData + expectedPacketSize;

                switch (info.eventType) {
                case EventInfo::EEventType::ITEM_USED: {
                    const ItemUsedEvent* itemUsedEvent =
                        reinterpret_cast<const ItemUsedEvent*>(data);

                    if (!itemUsedEvent->isValid(itemObject, playerAid)) {
                        return false;
                    }
                }
                default: {
                }
                }

                expectedPacketSize += info.getEventDataSize();
            }

            return true;
        }

        /* 0x00 */ EventInfo eventInfo[0x18];
        /* 0x18 */ u8        eventData[0xF8 - 0x18];
    };

    static_assert(sizeof(Packet) == 0xF8);

    static u8 GetEventDataSize(u8 itemObject, Packet::EventInfo::EEventType eventType)
    {
        using enum Packet::EventInfo::EEventType;
        using enum EItemGeoObjType;

        switch (eventType) {
        default:
        case NO_EVENT:
            return 0x0;

        case ITEM_USED:
            return 0x3;

        case ITEM_THROWN:
            switch (static_cast<EItemGeoObjType>(itemObject)) {
            default:
                return 0x14;

            case KOURA_RED:
            case KOURA_BLUE:
            case BOMHEI:
                return 0x15;
            }

        case UNKNOWN_4:
            return 0x5;

        case ITEM_OBJECT_HIT:
        case ITEM_DROPPED:
            return 0x14;

        case ITEM_LOCKED_ON:
            return 0x5;

        case UNKNOWN_6:
            return 0x4;
        }
    }

    static NetEventHandler* Instance()
    {
        return s_instance;
    }

private:
    /* 0x0000 */ u8 _0000[0x2B88 - 0x0000];

    static NetEventHandler*
        s_instance AT(RMCXD_PORT(0x809C20F0, 0x809BD928, 0x809C1150, 0x809B0730, 0x809C2988));
};

static_assert(sizeof(NetEventHandler) == 0x2B88);

} // namespace wwfc::mkw

#endif // RMC

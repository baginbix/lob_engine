#include <span>
#include <cstring>
#include <assert.h>
#include <bit>
#include "lobs/types.hpp"
#include "lobs/itch_parser.hpp"
 

template<typename T>
inline T extract_value(const uint8_t* ptr) noexcept{
    T raw_length = 0;
    std::memcpy(&raw_length, &ptr[1], sizeof(raw_length));
    return std::byteswap(raw_length);
}

inline uint64_t extract_u48(const uint8_t* ptr) noexcept{
    uint64_t raw = 0;
    std::memcpy(&raw, ptr, sizeof(raw));
    return std::byteswap(raw) >> 16;
}

namespace lob{
    std::optional<NoramlizedOrder> ItchParser::parse_message(std::span<const uint8_t> payload) const noexcept{
        if(payload.empty()) [[unlikely]]{
            return std::nullopt;
        }
        const auto message_type = static_cast<MessageType>(payload[0]);
        switch(message_type){
            case MessageType::AddOrder:
            case MessageType::AddOrderMpid:
                return add_order(payload);
            case MessageType::OrderCancel:
                return cancel_order(payload);
         
            default:
                return std::nullopt;
        }
    }

    lob::NoramlizedOrder ItchParser::add_order(std::span<const uint8_t> payload) const noexcept{
        assert(payload.size() >= 36);
        uint16_t stock_locate       = extract_value<uint16_t>(&payload[1]);
        uint64_t timestamp          = extract_u48(&payload[5]);
        uint64_t order_id           = extract_value<uint64_t>(&payload[11]);
        Side     side               = static_cast<Side>(payload[19]);
        uint32_t shares             = extract_value<uint32_t>(&payload[20]);
        uint32_t price              = extract_value<uint32_t>(&payload[32]);

        return lob::NoramlizedOrder{
            timestamp,
            order_id,
            0,
            price, 
            shares,
            stock_locate,
            EventType::Add,
            side
        };
    }

    lob::NoramlizedOrder ItchParser::cancel_order(std::span<const uint8_t> payload) const noexcept{
        assert(payload.size() >= 23);
        uint16_t stock_locate       = extract_value<uint16_t>(&payload[1]);
        uint64_t timestamp          = extract_u48(&payload[5]);
        uint64_t order_id           = extract_value<uint64_t>(&payload[11]);
        uint32_t shares             = extract_value<uint32_t>(&payload[19]);

        return lob::NoramlizedOrder{
            .timestamp = timestamp,
            .order_id = order_id,
            .new_order_id = 0, 
            .price = 0,
            .shares = shares,
            .stock_locate = stock_locate,
            .type = EventType::Cancel,
            .side = lob::Side::None
        };
    }
        
};
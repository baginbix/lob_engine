#pragma once
#include <cstdint>
#include <limits>
#include <type_traits>

namespace lob {
    using OrderId  = uint64_t;
    using Price    = uint32_t;
    using Quantity = uint32_t;
    using ArenaIdx = uint32_t;

    inline constexpr ArenaIdx kNullIdx = std::numeric_limits<ArenaIdx>::max();

    enum class Side: uint8_t{
        None = 0,
        Buy  = 'B', 
        Sell = 'S'
    };

    struct Order{
        OrderId  id{0};
        Price    price{0};
        ArenaIdx prev_idx{kNullIdx};  // Intrusive doubly-linked list inside PriceLevel
        ArenaIdx next_idx{kNullIdx};
        ArenaIdx level_idx{kNullIdx}; // Direct O(1) back-reference to parent PriceLevel
        Quantity qty{0};
        Side     side{Side::Buy};
    };

    struct alignas(64) PriceLevel{
        OrderId  id{0};
        Price    price{0};
        Quantity shares{0};
        uint32_t order_count{0};
        ArenaIdx head_idx{kNullIdx};
        ArenaIdx tail_idx{kNullIdx};
    };

    enum class EventType: uint8_t{
        None = 0,
        Add,
        Execute,
        Delete,
        Cancel,
        Replace
    };
    enum class SystemEventMessage : uint8_t{
        StartOfMessages     = 'O',
        StartOfSystemHours  = 'S',
        StartOfMarketHours  = 'Q',
        EndOfMarketHours    = 'M',
        EndOfSystemHours    = 'E',
        EndOfMessages       = 'C'
    };

    enum class MessageType : uint8_t {
        SystemEvent    = 'S',
        StockDirectory = 'R',
        AddOrder       = 'A',
        AddOrderMpid   = 'F',
        OrderExecuted  = 'E',
        OrderExecPrice = 'C',
        OrderCancel    = 'X',
        OrderDelete    = 'D',
        OrderReplace   = 'U',
    };

    struct NoramlizedOrder
    {
        uint64_t  timestamp;
        uint64_t  order_id;
        uint64_t  new_order_id;
        uint32_t  price;
        uint32_t  shares;
        uint16_t  stock_locate;
        EventType type;
        Side      side;
    };
    
    
    static_assert(sizeof(NoramlizedOrder) == 40);
    static_assert(std::is_trivially_copyable_v<NoramlizedOrder>);

    static_assert(sizeof(Order) == 32, "Order must fit cleanly in one cache line");
}
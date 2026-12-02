#pragma once
#include <cstdint>
#include <limits>

namespace lob {
    using OrderId  = uint64_t;
    using Price    = int64_t;
    using Quantity = uint32_t;
    using ArenaIdx = uint32_t;

    inline constexpr ArenaIdx kNullIdx = std::numeric_limits<ArenaIdx>::max();

    enum class Side: uint8_t{Buy = 0, Sell = 1};

    struct alignas(64) Order{
        OrderId  id{0};
        Price    price{0};
        Quantity qty{0};
        Side     side{Side::Buy};
        uint8_t  pad_[3]{};
        ArenaIdx prev_idx{kNullIdx};  // Intrusive doubly-linked list inside PriceLevel
        ArenaIdx next_idx{kNullIdx};
        ArenaIdx level_idx{kNullIdx}; // Direct O(1) back-reference to parent PriceLevel
        uint32_t reserved[7]{};
    };

    static_assert(sizeof(Order) == 64, "Order must fit cleanly in one cache line");
}
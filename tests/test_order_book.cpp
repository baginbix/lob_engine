#include <catch2/catch_test_macros.hpp>
#include <optional>
#include "lobs/order_book.hpp"
#include "lobs/types.hpp"
using namespace lob;
namespace lob {

    struct OrderBookInspector {
        const OrderBook& book;

        const auto& bids() const noexcept { return book.m_bids; }
        const auto& asks() const noexcept { return book.m_asks; }
        const Order& order(ArenaIdx idx) const noexcept { return book.m_order_buffer[idx]; }
        const PriceLevel& level(ArenaIdx idx) const noexcept { return book.m_price_level_buffer[idx]; }
        ArenaIdx lookup(OrderId id) const { return book.m_order_lookup.at(id); }
    };
}

namespace {

    NoramlizedOrder make_add(OrderId id, Side side, uint32_t price, uint32_t shares) {
        return NoramlizedOrder{
            .timestamp    = 0,
            .order_id     = id,
            .new_order_id = 0,
            .price        = price,
            .shares       = shares,
            .stock_locate = 1,
            .type         = EventType::Add,
            .side         = side,
        };
    }

}


TEST_CASE("OrderBook::add manages FIFO levels and BBO ordering", "[orderbook][add]"){
    OrderBook book;
    OrderBookInspector inspect{book};

    SECTION("Single bid order initializes level and BBO"){
        book.add(make_add(100, Side::Buy, 15000, 50));
        REQUIRE(book.best_bid() == 15000);
        CHECK(book.best_ask() == std::nullopt);
        REQUIRE(inspect.bids().size() == 1);

        const ArenaIdx lvl_idx = inspect.bids().at(15000);
        const auto& lvl = inspect.level(lvl_idx);
        CHECK(lvl.order_count == 1);
        CHECK(lvl.shares == 50);
        REQUIRE(lvl.head_idx != kNullIdx);
        CHECK(lvl.head_idx == lvl.tail_idx);

        const auto& ord = inspect.order(lvl.head_idx);
        CHECK(ord.prev_idx == kNullIdx);
        CHECK(ord.next_idx == kNullIdx);
        CHECK(inspect.lookup(100) == lvl.head_idx);
    }
}

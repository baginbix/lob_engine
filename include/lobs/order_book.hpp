#pragma once
#include <vector>
#include <map>
#include <unordered_map>
#include <optional>
#include "lobs/types.hpp"
namespace lob
{
    class OrderBook{
        public:
            OrderBook() noexcept;
            void add    (const NoramlizedOrder&) noexcept;
            void cancel (const NoramlizedOrder&) noexcept;
            void del (const NoramlizedOrder&) noexcept;
            void replace(const NoramlizedOrder&) noexcept;
            void execute(const NoramlizedOrder&) noexcept;
            
            [[nodiscard]] std::optional<Price> best_bid() const noexcept;
            [[nodiscard]] std::optional<Price> best_ask() const noexcept;

            [[nodiscard]] size_t bid_level_count() const noexcept;
            [[nodiscard]] size_t ask_level_count() const noexcept;
        private:

            friend struct OrderBookInspector;

            ArenaIdx alloc_order() noexcept;
            void     free_order(ArenaIdx) noexcept;
            
            ArenaIdx alloc_price_level() noexcept;
            void     free_price_level(ArenaIdx) noexcept;

            void     append_to_level(ArenaIdx order_idx, ArenaIdx level_idx) noexcept;
            void     unlink_from_level(ArenaIdx order_idx) noexcept;
            ArenaIdx m_head_order;
            ArenaIdx m_head_price_level;
            std::vector<Order>      m_order_buffer;
            std::vector<PriceLevel> m_price_level_buffer;

            std::map<Price, ArenaIdx, std::greater<Price>> m_bids;
            std::map<Price, ArenaIdx, std::less<Price>>    m_asks;
            std::unordered_map<OrderId, ArenaIdx>       m_order_lookup; 
            
    };
} 

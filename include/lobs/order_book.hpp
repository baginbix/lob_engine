#pragma once
#include <vector>
#include "lobs/types.hpp"
namespace lob
{
    class OrderBook{
        public:
            OrderBook() noexcept;
            void add(NoramlizedOrder) noexcept;
            void Cancel(NoramlizedOrder) noexcept;
            void Delete(NoramlizedOrder) noexcept;
            void Replace(NoramlizedOrder) noexcept;
            void Execute();
            
        private:
            ArenaIdx alloc_order() noexcept;
            void     free_order(ArenaIdx) noexcept;
            
            ArenaIdx alloc_price_level() noexcept;
            void     free_price_level(ArenaIdx) noexcept;

            void     append_to_level(ArenaIdx level_idx, ArenaIdx order_idx) noexcept;
            void     unlink_from_level(ArenaIdx order_idx);
            ArenaIdx m_head_order;
            ArenaIdx m_head_price_level;
            std::vector<Order>      m_order_buffer;
            std::vector<PriceLevel> m_price_level_buffer;
            
    };
} 

#pragma once
#include <vector>
#include "lobs/order_book.hpp"
#include "lobs/types.hpp"
namespace lob{
    OrderBook::OrderBook() noexcept{
        constexpr ArenaIdx kMaxOrder = 1'000'000;
        m_order_buffer.resize(kMaxOrder);
        for(ArenaIdx i = 0; i < kMaxOrder; ++i){
            ArenaIdx next_free = i+1;
            m_order_buffer[i].next_idx = (next_free< kMaxOrder) ? next_free: kNullIdx; 
        }

        m_head_order = 0;
    }

    void OrderBook::add(NoramlizedOrder new_order) noexcept{
        auto idx = alloc_order();
        m_order_buffer[idx].price = new_order.price;
        m_order_buffer[idx].qty   = new_order.shares;
        m_order_buffer[idx].side  = new_order.side;

    }



    ArenaIdx OrderBook::alloc_order() noexcept{
        // If the list is full, abort for now
        if(m_head_order == kNullIdx) [[unlikely]] {
            return kNullIdx;
        }
        const ArenaIdx idx = m_head_order;
        auto& order = m_order_buffer[m_head_order];
         m_head_order = order.next_idx;
        order.prev_idx = kNullIdx;
        order.prev_idx = kNullIdx;
        order.level_idx = kNullIdx;

        return idx;
    }

    void OrderBook::free_order(const ArenaIdx idx) noexcept{
        m_order_buffer[idx].next_idx = m_head_order;
        m_head_order = idx;
    }

    ArenaIdx OrderBook::alloc_price_level() noexcept{
        if(m_head_price_level == kNullIdx) [[unlikely]]{
            return kNullIdx;
        }

        const ArenaIdx idx = m_head_price_level;
        auto& price_level = m_price_level_buffer[idx];
        m_head_price_level = price_level.head_idx;
        price_level.head_idx = kNullIdx;
        price_level.tail_idx = kNullIdx;

        return idx;
    }

    void OrderBook::free_price_level(const ArenaIdx idx) noexcept{
        m_price_level_buffer[idx].head_idx = m_head_price_level;
        m_head_price_level = idx;
    }
}
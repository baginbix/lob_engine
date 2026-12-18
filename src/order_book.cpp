#pragma once
#include <vector>
#include <assert.h>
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

    void OrderBook::add(const NoramlizedOrder& new_order) noexcept{
        assert(new_order.side == Side::Buy || new_order.side == Side::Sell);
        
        const auto order_idx = alloc_order();
        if(order_idx == kNullIdx)[[unlikely]]{
            return;
        }

        auto& order = m_order_buffer[order_idx];
        order.id    = new_order.order_id;
        order.price = new_order.price;
        order.qty   = new_order.shares;
        order.side  = new_order.side;

        ArenaIdx level_idx = kNullIdx;
        if(new_order.side == Side::Buy){
            auto[it, inserted] = m_bids.try_emplace(new_order.price, kNullIdx);

            if(inserted){
                level_idx = alloc_price_level();
                // Roll back the map insertion and order slot if the level pool is exhausted
                if(level_idx == kNullIdx)[[unlikely]]{
                    m_bids.erase(it);
                    free_order(order_idx);
                    return;
                }
                m_price_level_buffer[level_idx].price = new_order.price;
                it->second = level_idx;
            }
            else{
                level_idx = it->second;
            }
        }
        else{
            auto [it, inserted] = m_asks.try_emplace(new_order.price, kNullIdx);
            if(inserted){
                level_idx = alloc_price_level();
                if(level_idx == kNullIdx) [[unlikely]]{
                    m_asks.erase(it);
                    free_order(order_idx);
                    return;
                }
                m_price_level_buffer[level_idx].price = new_order.price;
                it->second = level_idx;
            }
            else{
                level_idx = it->second;
            }
        }

        append_to_level(order_idx, level_idx);

        // Register order_id for Cancel/Execute/Delete/Replace
        m_order_lookup.emplace(new_order.order_id, order_idx);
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

    void OrderBook::append_to_level(ArenaIdx order_idx, ArenaIdx level_idx) noexcept{

        assert(level_idx < m_price_level_buffer.size());
        assert(order_idx < m_order_buffer.size());
        
        auto& order = m_order_buffer[order_idx];
        auto& level = m_price_level_buffer[level_idx];

        assert(order.level_idx == kNullIdx && "Order is already attached to a level");
        assert(order.qty > 0 && "Cannot add a zero-quantity order");
        order.level_idx = level_idx;
        order.prev_idx = level.tail_idx;
        order. next_idx = kNullIdx;

        if(level.tail_idx != kNullIdx){
            assert(level.head_idx != kNullIdx);
            assert(level.order_count > 0);
            m_order_buffer[level.tail_idx].next_idx = order_idx;
        }
        else{
            assert(level.head_idx == kNullIdx);
            assert(level.order_count == 0);
            level.head_idx = order_idx;
        }

        level.tail_idx = order_idx;
        level.shares += order.qty;
        level.order_count += 1;

    }

    void OrderBook::unlink_from_level(ArenaIdx order_idx) noexcept{
        auto& order = m_order_buffer[order_idx];
        auto& level = m_price_level_buffer[order.level_idx];

        if(order.prev_idx != kNullIdx){
            m_order_buffer[order.prev_idx].next_idx = order.next_idx;
        }
        else{
            level.head_idx = order.next_idx;
        }

        if(order.next_idx != kNullIdx){
            m_order_buffer[order.next_idx].prev_idx = order.prev_idx;
        }
        else{
            level.tail_idx = order.prev_idx;
        }

        level.shares -= order.qty;
        level.order_count -= 1;

        order.prev_idx = kNullIdx;
        order.next_idx = kNullIdx;
        order.level_idx = kNullIdx;
    }

    [[nodiscard]] std::optional<Price> OrderBook::best_bid() const noexcept{
        return m_bids.empty() ? std::nullopt : std::optional{m_bids.begin()->first};
    }

    [[nodiscard]]  std::optional<Price> OrderBook::best_ask() const noexcept{
        return m_asks.empty() ? std::nullopt : std::optional{m_asks.begin()->first};
    }

    [[nodiscard]] size_t OrderBook::ask_level_count() const noexcept{ return m_bids.size();}

    [[nodiscard]] size_t OrderBook::bid_level_count() const noexcept{ return m_asks.size();}
}
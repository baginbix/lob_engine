#pragma once
#include <atomic>
#include <cstddef>
#include <array>
#include <new>
#include <type_traits>
namespace lob{
    inline constexpr size_t kCacheLineSize = 64;
    template<typename T, size_t Capacity>
    class RingBuffer{
        static_assert((Capacity & (Capacity - 1)) == 0);
        static_assert(std::is_trivially_copyable_v<T>);
        static constexpr size_t kMask = Capacity - 1;
    public:

        bool try_push(const T& item) noexcept{
            const auto head = _head.load(std::memory_order_relaxed);
            if(head - _cached_tail == Capacity){
                _cached_tail = _tail.load(std::memory_order_acquire);
                if(head - _cached_tail == Capacity){
                    return false;
                }
            }

            _buffer[head & kMask] = item;
            _head.store(head + 1, std::memory_order_release);

            return true;
        }

        bool try_pop(T& out) noexcept{
            const auto tail = _tail.load(std::memory_order_relaxed);
            if(_cached_head == tail){
                _cached_head = _head.load(std::memory_order_acquire);
                if(_cached_head == tail){
                    return false;
                }
            }

            out = _buffer[tail & kMask];
            _tail.store(tail + 1, std::memory_order_release);
            return true;
        }
    private:
        alignas(kCacheLineSize) std::atomic<size_t> _head{0};
        size_t _cached_head{0};

        alignas(kCacheLineSize) std::atomic<size_t> _tail{0};
        size_t _cached_tail{0};

        alignas(kCacheLineSize) std::array<T, Capacity> _buffer{};
    };
}


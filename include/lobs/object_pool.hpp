#pragma once
#include <array>
#include <cstdint>
#include <stddef.h>

namespace lob{
    //                      1kb     1mb  1gb    3gb
    constexpr size_t Size = 1024ll * 1024ll * 1024ll * 3ll;
   
    class ObjectPool{
        public:
            auto* Allocate();
        private:
            std::array<uint8_t, Size> _buffer;
    };
}
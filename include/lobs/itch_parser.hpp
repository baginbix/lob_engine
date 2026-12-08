#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include "lobs/types.hpp"

namespace lob{

    

    class ItchParser{
    public:
    
        ItchParser() = default;

        [[nodiscard]] std::optional<NoramlizedOrder> parse_message(std::span<const uint8_t> payload) const noexcept;

    private:
        [[nodiscard]] NoramlizedOrder add_order(std::span<const uint8_t> payload) const noexcept;

        [[nodiscard]] NoramlizedOrder cancel_order(std::span<const uint8_t> payload) const noexcept;
    };
}
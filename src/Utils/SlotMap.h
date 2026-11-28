/*
 * @file SlotMap.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>

namespace vaeron::algorithm {
    template <typename T> struct SlotMap {
        struct Key {
            uint32_t id;
        };

        Key Insert(T&& data) {
            slots_.emplace_back({std::forward(data)});
            keys_.emplace_back({static_cast<uint32_t>(slots_.size(), 0)});
        }

        Key Remove(const uint32_t id) {
            if (static_cast<size_t>(id) > slots_.size()) {
                // handle
            }

            keys_.at(id).gen += 1;
            slots_.at(id).isValid = false;
        }

    private:
        struct Slot {
            T        data;
            uint32_t gen     = 0;
            bool     isValid = true;
        };

        std::vector<Key>  keys_;
        std::vector<Slot> slots_;
    };
} // namespace vaeron::algorithm

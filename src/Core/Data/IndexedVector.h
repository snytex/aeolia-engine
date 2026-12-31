/**
 * @file IndexedVector.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <vector>

namespace aeo {
    template <typename ID, typename T> struct IndexedVector {
        const T& operator[](ID id) const { return data_[static_cast<uint32_t>(id)]; }
        T&       operator[](ID id) { return data_[static_cast<uint32_t>(id)]; }

        auto begin() { return data_.begin(); }
        auto end() { return data_.end(); }

        auto begin() const { return data_.begin(); }
        auto end() const { return data_.end(); }

        [[nodiscard]] size_t Size() const { return data_.size(); }
        [[nodiscard]] bool   Empty() const { return data_.empty(); }
        void                 PushBack(T data) { data_.push_back(std::move(data)); }
        void                 Reserve(const size_t n) { data_.reserve(n); }

    private:
        std::vector<T> data_;
    };
} // namespace aeo

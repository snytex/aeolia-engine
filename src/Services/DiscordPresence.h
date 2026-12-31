/*
 * @file DiscordPresence.h
 * @copyright Copyright (c) 2026 snytex.
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace aeo::services {
    class DiscordPresence {
    public:
        explicit DiscordPresence(const uint64_t appId);
        ~DiscordPresence();

        void SetActivity(const std::string& details, const std::string& state);
        void Update();

#ifdef AEOLIA_DISCORD

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;

        const uint64_t appId_ = 0;
#endif
    };
} // namespace aeo::services

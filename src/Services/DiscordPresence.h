/*
 * @file DiscordPresence.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

namespace aeo::services {
    class DiscordPresence {
    public:
        DiscordPresence();
        ~DiscordPresence();

        DiscordPresence(const DiscordPresence&)                = delete;
        DiscordPresence& operator=(const DiscordPresence&)     = delete;
        DiscordPresence(DiscordPresence&&) noexcept            = delete;
        DiscordPresence& operator=(DiscordPresence&&) noexcept = delete;

    private:
        void Connect();
    };
} // namespace aeo::services

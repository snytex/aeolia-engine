/**
 * @file DiscordPresence.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Core/Logger.h>
#include <Services/DiscordPresence.h>
#include <string>

#ifdef AEOLIA_DISCORD
#define DISCORDPP_IMPLEMENTATION
#include <discordpp.h>

namespace aeo::services {
    struct DiscordPresence::Impl {
        std::shared_ptr<discordpp::Client> client;
    };

    DiscordPresence::DiscordPresence(const uint64_t appId) : impl_(std::make_unique<Impl>()), appId_(appId) {
        impl_->client = std::make_shared<discordpp::Client>();
        impl_->client->SetApplicationId(appId);

        logger::Get(logger::Channel::Discord).debug("Discord RPC initialized");
    }

    DiscordPresence::~DiscordPresence() = default;

    void DiscordPresence::SetActivity(const std::string& details, const std::string& state) {
        discordpp::Activity activity;
        activity.SetType(discordpp::ActivityTypes::Playing);
        activity.SetDetails(details);
        activity.SetState(state);

        impl_->client->UpdateRichPresence(activity, [](const discordpp::ClientResult& result) {
            if (!result.Successful()) {
                logger::Get(logger::Channel::Discord)
                    .error("DiscordPresence::SetActivity failed: '{}'", result.Error());
            }
        });
    }

    void DiscordPresence::Update() {
        discordpp::RunCallbacks();
    }
} // namespace aeo::services
#endif

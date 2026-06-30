#include "theater/ExperiencePolicy.h"

#include <algorithm>
#include <cstdint>

namespace postale::theater {
namespace {

constexpr std::uint16_t classicAnimationLimitMs = 120;
constexpr std::uint16_t powerSaverAnimationLimitMs = 120;

std::uint16_t limitedDuration(
    const std::uint16_t preferred,
    const std::uint16_t limit)
{
    return std::min(preferred, limit);
}

} // namespace

ExperienceCapabilities ExperiencePolicy::resolve(
    const ExperiencePreferences& preferences,
    const MessageContext& message)
{
    ExperienceCapabilities capabilities;

    // Remote content is deny-by-default in every experience mode. Explicit
    // per-message or per-sender grants belong to the security subsystem.
    capabilities.remoteContentAutoLoadEnabled = false;

    if (preferences.mode == ExperienceMode::Safe) {
        return capabilities;
    }

    const bool riskyMessage =
        message.suspectedPhishing || message.spamFolder;
    capabilities.richMessagePresentationEnabled = !riskyMessage;
    capabilities.soundsEnabled = preferences.soundsEnabled;

    if (preferences.mode == ExperienceMode::Classic) {
        capabilities.animationsEnabled = !preferences.reduceMotion;
        capabilities.maximumAnimationDurationMs =
            capabilities.animationsEnabled
            ? limitedDuration(
                  preferences.preferredAnimationDurationMs,
                  classicAnimationLimitMs)
            : 0;
        return capabilities;
    }

    capabilities.animationsEnabled = !preferences.reduceMotion;
    capabilities.complexAnimationsEnabled =
        capabilities.animationsEnabled
        && !preferences.powerSaver
        && !riskyMessage;
    capabilities.externalThemesEnabled =
        preferences.externalThemesEnabled;
    capabilities.customPostmenEnabled =
        preferences.customPostmenEnabled
        && !preferences.powerSaver
        && !riskyMessage;
    capabilities.messageSceneEnabled = !riskyMessage;

    if (capabilities.animationsEnabled) {
        capabilities.maximumAnimationDurationMs = limitedDuration(
            preferences.preferredAnimationDurationMs,
            preferences.powerSaver
                ? powerSaverAnimationLimitMs
                : ExperiencePolicy::hardAnimationLimitMs);
    }

    return capabilities;
}

} // namespace postale::theater

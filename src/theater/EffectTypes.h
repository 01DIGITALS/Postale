#pragma once

#include "theater/ExperiencePolicy.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace postale::theater {

enum class EffectCategory {
    Notification,
    Transition,
    Message,
    Security,
    Ambient
};

enum class ScenicEventType {
    Unknown,
    NewMailReceived,
    MessageSent,
    DraftSaved,
    AccountOffline,
    SecurityWarning,
    MailOpened,
    MailDeleted
};

enum class FolderType {
    Unknown,
    Inbox,
    Sent,
    Drafts,
    Archive,
    Trash,
    Spam
};

enum class MessageTrustLevel {
    Trusted,
    Unknown,
    Suspicious
};

struct EffectDescriptor {
    std::string effectId;
    std::string name;
    EffectCategory category{EffectCategory::Notification};
    std::uint16_t maximumDurationMs{0};
    bool requiresSound{false};
    bool requiresAnimation{false};
    bool requiresRemoteContent{false};
    bool allowedInSafeMode{false};
    bool allowedInClassicMode{false};
    bool allowedInScenicMode{true};
    bool respectsReducedMotion{true};
    bool respectsBatterySaver{true};
    bool blockedForSpam{true};
    bool blockedForPhishing{true};
};

struct EffectRequest {
    std::string effectId;
    ScenicEventType eventType{ScenicEventType::Unknown};
    std::string accountId;
    FolderType folderType{FolderType::Unknown};
    MessageTrustLevel messageTrustLevel{MessageTrustLevel::Unknown};
    std::uint32_t unreadCount{0};
    bool isSpam{false};
    bool isPhishingSuspected{false};
    ExperiencePreferences experience;
};

enum class EffectDecisionCode {
    Allow,
    AllowReduced,
    AllowSilent,
    DenySafeMode,
    DenyClassicMode,
    DenyScenicMode,
    DenyReducedMotion,
    DenyBattery,
    DenySpam,
    DenyPhishing,
    DenyRemoteContent,
    DenyDurationLimit,
    DenyUnknownEffect,
    DenyUnknownEvent
};

enum class EffectVariant {
    Full,
    Reduced,
    Silent,
    Static
};

struct EffectDecision {
    EffectDecisionCode code{EffectDecisionCode::DenyUnknownEffect};
    bool shouldRun{false};
    bool reduced{false};
    bool soundEnabled{false};
    std::uint16_t durationMs{0};
    std::uint16_t animationDurationMs{0};
    EffectVariant variant{EffectVariant::Static};
};

struct EffectCommand {
    std::string effectId;
    ScenicEventType eventType{ScenicEventType::Unknown};
    bool reduced{false};
    bool soundEnabled{false};
    std::uint16_t durationMs{0};
    std::uint16_t animationDurationMs{0};
    EffectVariant variant{EffectVariant::Static};
};

struct TheaterAuditEvent {
    std::string effectId;
    ScenicEventType eventType{ScenicEventType::Unknown};
    EffectDecisionCode decision{EffectDecisionCode::DenyUnknownEffect};
};

[[nodiscard]] std::string_view toString(EffectDecisionCode code) noexcept;
[[nodiscard]] std::string_view toString(EffectVariant variant) noexcept;
[[nodiscard]] std::string_view toString(ScenicEventType type) noexcept;
[[nodiscard]] bool isAllowed(EffectDecisionCode code) noexcept;

} // namespace postale::theater

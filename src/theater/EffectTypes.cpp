#include "theater/EffectTypes.h"

namespace postale::theater {

std::string_view toString(const EffectDecisionCode code) noexcept
{
    switch (code) {
    case EffectDecisionCode::Allow:
        return "ALLOW";
    case EffectDecisionCode::AllowReduced:
        return "ALLOW_REDUCED";
    case EffectDecisionCode::AllowSilent:
        return "ALLOW_SILENT";
    case EffectDecisionCode::DenySafeMode:
        return "DENY_SAFE_MODE";
    case EffectDecisionCode::DenyClassicMode:
        return "DENY_CLASSIC_MODE";
    case EffectDecisionCode::DenyScenicMode:
        return "DENY_SCENIC_MODE";
    case EffectDecisionCode::DenyReducedMotion:
        return "DENY_REDUCED_MOTION";
    case EffectDecisionCode::DenyBattery:
        return "DENY_BATTERY";
    case EffectDecisionCode::DenySpam:
        return "DENY_SPAM";
    case EffectDecisionCode::DenyPhishing:
        return "DENY_PHISHING";
    case EffectDecisionCode::DenyRemoteContent:
        return "DENY_REMOTE_CONTENT";
    case EffectDecisionCode::DenyDurationLimit:
        return "DENY_DURATION_LIMIT";
    case EffectDecisionCode::DenyUnknownEffect:
        return "DENY_UNKNOWN_EFFECT";
    case EffectDecisionCode::DenyUnknownEvent:
        return "DENY_UNKNOWN_EVENT";
    }
    return "DENY_UNKNOWN_EFFECT";
}

bool isAllowed(const EffectDecisionCode code) noexcept
{
    return code == EffectDecisionCode::Allow
        || code == EffectDecisionCode::AllowReduced
        || code == EffectDecisionCode::AllowSilent;
}

std::string_view toString(const EffectVariant variant) noexcept
{
    switch (variant) {
    case EffectVariant::Full:
        return "full";
    case EffectVariant::Reduced:
        return "reduced";
    case EffectVariant::Silent:
        return "silent";
    case EffectVariant::Static:
        return "static";
    }
    return "static";
}

std::string_view toString(const ScenicEventType type) noexcept
{
    switch (type) {
    case ScenicEventType::Unknown:
        return "unknown";
    case ScenicEventType::NewMailReceived:
        return "new_mail_received";
    case ScenicEventType::MessageSent:
        return "message_sent";
    case ScenicEventType::DraftSaved:
        return "draft_saved";
    case ScenicEventType::AccountOffline:
        return "account_offline";
    case ScenicEventType::SecurityWarning:
        return "security_warning";
    case ScenicEventType::MailOpened:
        return "mail_opened";
    case ScenicEventType::MailDeleted:
        return "mail_deleted";
    }
    return "unknown";
}

} // namespace postale::theater

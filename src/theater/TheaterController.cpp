#include "theater/TheaterController.h"

#include "theater/ExperiencePolicy.h"

#include <algorithm>
#include <utility>

namespace postale::theater {
namespace {

EffectDecision denied(const EffectDecisionCode code)
{
    return {
        .code = code,
        .shouldRun = false,
        .reduced = false,
        .soundEnabled = false,
        .durationMs = 0,
        .animationDurationMs = 0,
        .variant = EffectVariant::Static,
    };
}

bool modeAllowed(
    const EffectDescriptor& descriptor,
    const ExperienceMode mode)
{
    switch (mode) {
    case ExperienceMode::Safe:
        return descriptor.allowedInSafeMode;
    case ExperienceMode::Classic:
        return descriptor.allowedInClassicMode;
    case ExperienceMode::Scenic:
        return descriptor.allowedInScenicMode;
    }
    return false;
}

EffectDecisionCode modeDenial(const ExperienceMode mode)
{
    switch (mode) {
    case ExperienceMode::Safe:
        return EffectDecisionCode::DenySafeMode;
    case ExperienceMode::Classic:
        return EffectDecisionCode::DenyClassicMode;
    case ExperienceMode::Scenic:
        return EffectDecisionCode::DenyScenicMode;
    }
    return EffectDecisionCode::DenyScenicMode;
}

} // namespace

TheaterController::TheaterController(
    const EffectRegistry& registry,
    AuditSink auditSink)
    : registry_{registry}
    , auditSink_{std::move(auditSink)}
{
}

EffectDecision TheaterController::evaluate(
    const EffectRequest& request) const
{
    const auto decision = decide(request);
    audit(request, decision);
    return decision;
}

EffectDecision TheaterController::dispatch(
    const EffectRequest& request,
    const CommandSink& commandSink) const
{
    const auto decision = evaluate(request);
    if (decision.shouldRun && commandSink) {
        commandSink(EffectCommand{
            .effectId = request.effectId,
            .eventType = request.eventType,
            .reduced = decision.reduced,
            .soundEnabled = decision.soundEnabled,
            .durationMs = decision.durationMs,
            .animationDurationMs = decision.animationDurationMs,
            .variant = decision.variant,
        });
    }
    return decision;
}

EffectDecision TheaterController::decide(
    const EffectRequest& request) const
{
    if (request.eventType == ScenicEventType::Unknown) {
        return denied(EffectDecisionCode::DenyUnknownEvent);
    }

    const EffectDescriptor* descriptor = registry_.find(request.effectId);
    if (descriptor == nullptr) {
        return denied(EffectDecisionCode::DenyUnknownEffect);
    }
    if (!modeAllowed(*descriptor, request.experience.mode)) {
        return denied(modeDenial(request.experience.mode));
    }

    const bool spam =
        request.isSpam || request.folderType == FolderType::Spam;
    if (spam
        && (descriptor->blockedForSpam
            || descriptor->category != EffectCategory::Security)) {
        return denied(EffectDecisionCode::DenySpam);
    }

    const bool phishing =
        request.isPhishingSuspected
        || request.messageTrustLevel == MessageTrustLevel::Suspicious;
    if (phishing
        && (descriptor->blockedForPhishing
            || descriptor->category != EffectCategory::Security)) {
        return denied(EffectDecisionCode::DenyPhishing);
    }
    if (descriptor->requiresRemoteContent) {
        return denied(EffectDecisionCode::DenyRemoteContent);
    }

    const auto capabilities = ExperiencePolicy::resolve(
        request.experience,
        MessageContext{
            .suspectedPhishing = phishing,
            .spamFolder = spam,
        });

    bool reduced = false;
    EffectVariant variant = EffectVariant::Full;
    const std::uint16_t duration = descriptor->maximumDurationMs;
    std::uint16_t animationDuration = descriptor->requiresAnimation
        ? descriptor->maximumDurationMs
        : 0;
    if (descriptor->requiresAnimation) {
        if (request.experience.reduceMotion) {
            if (!descriptor->respectsReducedMotion) {
                return denied(EffectDecisionCode::DenyReducedMotion);
            }
            reduced = true;
            variant = EffectVariant::Static;
            animationDuration = 0;
        } else if (request.experience.powerSaver) {
            if (!descriptor->respectsBatterySaver) {
                return denied(EffectDecisionCode::DenyBattery);
            }
            reduced = true;
            variant = EffectVariant::Static;
            animationDuration = 0;
        } else if (request.experience.mode == ExperienceMode::Classic) {
            reduced = true;
            variant = EffectVariant::Reduced;
            animationDuration = std::min(
                descriptor->maximumDurationMs,
                capabilities.maximumAnimationDurationMs);
        } else if (!capabilities.animationsEnabled) {
            return denied(EffectDecisionCode::DenySafeMode);
        } else if (descriptor->maximumDurationMs
                   > capabilities.maximumAnimationDurationMs) {
            return denied(EffectDecisionCode::DenyDurationLimit);
        }
    }

    const bool soundEnabled =
        descriptor->requiresSound && capabilities.soundsEnabled;
    EffectDecisionCode code = EffectDecisionCode::Allow;
    if (reduced) {
        code = EffectDecisionCode::AllowReduced;
    } else if (descriptor->requiresSound && !soundEnabled) {
        code = EffectDecisionCode::AllowSilent;
        variant = EffectVariant::Silent;
    }

    return {
        .code = code,
        .shouldRun = true,
        .reduced = reduced,
        .soundEnabled = soundEnabled,
        .durationMs = duration,
        .animationDurationMs = animationDuration,
        .variant = variant,
    };
}

void TheaterController::audit(
    const EffectRequest& request,
    const EffectDecision& decision) const
{
    if (!auditSink_) {
        return;
    }
    auditSink_(TheaterAuditEvent{
        .effectId = request.effectId,
        .eventType = request.eventType,
        .decision = decision.code,
    });
}

} // namespace postale::theater

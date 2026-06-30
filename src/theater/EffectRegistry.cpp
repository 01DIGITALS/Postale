#include "theater/EffectRegistry.h"

#include "theater/ExperiencePolicy.h"

#include <algorithm>
#include <utility>

namespace postale::theater {
namespace {

bool validEffectId(const std::string_view identifier)
{
    return !identifier.empty()
        && std::ranges::all_of(identifier, [](const char character) {
               return (character >= 'a' && character <= 'z')
                   || (character >= '0' && character <= '9')
                   || character == '.'
                   || character == '-'
                   || character == '_';
           });
}

} // namespace

RegistrationResult EffectRegistry::registerEffect(
    EffectDescriptor descriptor)
{
    if (!validEffectId(descriptor.effectId)) {
        return RegistrationResult::InvalidId;
    }
    if (descriptor.name.empty()) {
        return RegistrationResult::MissingName;
    }
    if (descriptor.maximumDurationMs == 0) {
        return RegistrationResult::MissingDuration;
    }
    if (descriptor.maximumDurationMs
        > ExperiencePolicy::hardAnimationLimitMs) {
        return RegistrationResult::DurationTooLong;
    }
    if (descriptor.requiresRemoteContent) {
        return RegistrationResult::RemoteContentRequired;
    }
    if (!descriptor.allowedInSafeMode
        && !descriptor.allowedInClassicMode
        && !descriptor.allowedInScenicMode) {
        return RegistrationResult::NoAllowedMode;
    }
    if (descriptor.requiresAnimation
        && (!descriptor.respectsReducedMotion
            || !descriptor.respectsBatterySaver)) {
        return RegistrationResult::IncompatiblePolicy;
    }
    if (descriptor.allowedInSafeMode
        && (descriptor.requiresAnimation
            || descriptor.requiresSound
            || descriptor.requiresRemoteContent)) {
        return RegistrationResult::IncompatiblePolicy;
    }
    if (effects_.contains(descriptor.effectId)) {
        return RegistrationResult::DuplicateId;
    }

    effects_.emplace(descriptor.effectId, std::move(descriptor));
    return RegistrationResult::Success;
}

const EffectDescriptor* EffectRegistry::find(
    const std::string_view effectId) const
{
    const auto iterator = effects_.find(std::string{effectId});
    return iterator == effects_.end() ? nullptr : &iterator->second;
}

std::vector<EffectDescriptor> EffectRegistry::effects() const
{
    std::vector<EffectDescriptor> result;
    result.reserve(effects_.size());
    for (const auto& [identifier, descriptor] : effects_) {
        static_cast<void>(identifier);
        result.push_back(descriptor);
    }
    std::ranges::sort(result, {}, &EffectDescriptor::effectId);
    return result;
}

std::size_t EffectRegistry::size() const noexcept
{
    return effects_.size();
}

} // namespace postale::theater

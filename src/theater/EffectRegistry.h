#pragma once

#include "theater/EffectTypes.h"

#include <string_view>
#include <unordered_map>
#include <vector>

namespace postale::theater {

enum class RegistrationResult {
    Success,
    InvalidId,
    MissingName,
    MissingDuration,
    DurationTooLong,
    RemoteContentRequired,
    NoAllowedMode,
    IncompatiblePolicy,
    DuplicateId
};

class EffectRegistry {
public:
    [[nodiscard]] RegistrationResult registerEffect(
        EffectDescriptor descriptor);
    [[nodiscard]] const EffectDescriptor* find(
        std::string_view effectId) const;
    [[nodiscard]] std::vector<EffectDescriptor> effects() const;
    [[nodiscard]] std::size_t size() const noexcept;

private:
    std::unordered_map<std::string, EffectDescriptor> effects_;
};

} // namespace postale::theater

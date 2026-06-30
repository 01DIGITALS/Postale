#pragma once

#include "theater/EffectRegistry.h"
#include "theater/EffectTypes.h"

#include <string_view>

namespace postale::theater {

inline constexpr std::string_view newMailEnvelopeEffectId =
    "new_mail_envelope";

[[nodiscard]] EffectDescriptor newMailEnvelopeDescriptor();
[[nodiscard]] RegistrationResult registerBuiltInEffects(
    EffectRegistry& registry);

} // namespace postale::theater

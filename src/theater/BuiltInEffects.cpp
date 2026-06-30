#include "theater/BuiltInEffects.h"

#include <string>

namespace postale::theater {

EffectDescriptor newMailEnvelopeDescriptor()
{
    return {
        .effectId = std::string{newMailEnvelopeEffectId},
        .name = "New Mail Envelope",
        .category = EffectCategory::Notification,
        .maximumDurationMs = 1200,
        .requiresSound = false,
        .requiresAnimation = true,
        .requiresRemoteContent = false,
        .allowedInSafeMode = false,
        .allowedInClassicMode = true,
        .allowedInScenicMode = true,
        .respectsReducedMotion = true,
        .respectsBatterySaver = true,
        .blockedForSpam = true,
        .blockedForPhishing = true,
    };
}

RegistrationResult registerBuiltInEffects(EffectRegistry& registry)
{
    return registry.registerEffect(newMailEnvelopeDescriptor());
}

} // namespace postale::theater

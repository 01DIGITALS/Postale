#pragma once

#include "theater/EffectRegistry.h"
#include "theater/EffectTypes.h"

#include <functional>

namespace postale::theater {

class TheaterController {
public:
    using AuditSink = std::function<void(const TheaterAuditEvent&)>;
    using CommandSink = std::function<void(const EffectCommand&)>;

    explicit TheaterController(
        const EffectRegistry& registry,
        AuditSink auditSink = {});

    [[nodiscard]] EffectDecision evaluate(
        const EffectRequest& request) const;
    [[nodiscard]] EffectDecision dispatch(
        const EffectRequest& request,
        const CommandSink& commandSink) const;

private:
    [[nodiscard]] EffectDecision decide(
        const EffectRequest& request) const;
    void audit(
        const EffectRequest& request,
        const EffectDecision& decision) const;

    const EffectRegistry& registry_;
    AuditSink auditSink_;
};

} // namespace postale::theater

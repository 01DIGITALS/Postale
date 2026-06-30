#include "theater/EffectRegistry.h"
#include "theater/EffectTypes.h"
#include "theater/ScenicEventBus.h"
#include "theater/TheaterController.h"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

int failures = 0;

void expect(const bool condition, const std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

postale::theater::EffectDescriptor envelopeDescriptor()
{
    using postale::theater::EffectCategory;
    return {
        .effectId = "builtin.new-mail-envelope",
        .name = "New mail envelope",
        .category = EffectCategory::Notification,
        .maximumDurationMs = 240,
        .requiresSound = true,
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

postale::theater::EffectRequest envelopeRequest()
{
    using postale::theater::FolderType;
    using postale::theater::MessageTrustLevel;
    using postale::theater::ScenicEventType;
    return {
        .effectId = "builtin.new-mail-envelope",
        .eventType = ScenicEventType::NewMailReceived,
        .accountId = "personal",
        .folderType = FolderType::Inbox,
        .messageTrustLevel = MessageTrustLevel::Unknown,
        .unreadCount = 1,
        .isSpam = false,
        .isPhishingSuspected = false,
        .experience = {},
    };
}

void registryTests()
{
    using postale::theater::EffectRegistry;
    using postale::theater::RegistrationResult;

    EffectRegistry registry;
    auto descriptor = envelopeDescriptor();
    expect(
        registry.registerEffect(descriptor) == RegistrationResult::Success,
        "valid descriptor is registered");
    expect(registry.size() == 1, "registry contains descriptor");
    expect(
        registry.find(descriptor.effectId) != nullptr,
        "registered descriptor can be found");
    expect(
        registry.registerEffect(descriptor) == RegistrationResult::DuplicateId,
        "duplicate descriptor is rejected");

    descriptor = envelopeDescriptor();
    descriptor.effectId = "missing-duration";
    descriptor.maximumDurationMs = 0;
    expect(
        registry.registerEffect(descriptor)
            == RegistrationResult::MissingDuration,
        "descriptor without duration is rejected");

    descriptor = envelopeDescriptor();
    descriptor.effectId = "excessive-duration";
    descriptor.maximumDurationMs = 1201;
    expect(
        registry.registerEffect(descriptor)
            == RegistrationResult::DurationTooLong,
        "descriptor over hard duration limit is rejected");

    descriptor = envelopeDescriptor();
    descriptor.effectId = "remote-effect";
    descriptor.requiresRemoteContent = true;
    expect(
        registry.registerEffect(descriptor)
            == RegistrationResult::RemoteContentRequired,
        "effect requiring remote content is rejected");

    descriptor = envelopeDescriptor();
    descriptor.effectId = "motion-unsafe";
    descriptor.respectsReducedMotion = false;
    expect(
        registry.registerEffect(descriptor)
            == RegistrationResult::IncompatiblePolicy,
        "animation ignoring reduced motion is rejected");
}

void controllerTests()
{
    using postale::theater::EffectDecisionCode;
    using postale::theater::EffectRegistry;
    using postale::theater::ExperienceMode;
    using postale::theater::FolderType;
    using postale::theater::ScenicEventType;
    using postale::theater::TheaterAuditEvent;
    using postale::theater::TheaterController;

    EffectRegistry registry;
    expect(
        registry.registerEffect(envelopeDescriptor())
            == postale::theater::RegistrationResult::Success,
        "controller test descriptor is registered");

    int auditCount = 0;
    TheaterAuditEvent lastAudit;
    TheaterController controller{
        registry,
        [&](const TheaterAuditEvent& event) {
            ++auditCount;
            lastAudit = event;
        }};

    auto request = envelopeRequest();
    auto decision = controller.evaluate(request);
    expect(decision.code == EffectDecisionCode::Allow, "scenic mode allows");
    expect(decision.shouldRun, "allowed effect should run");
    expect(decision.soundEnabled, "sound is enabled by preference");
    expect(decision.durationMs == 240, "full duration is retained");

    request = envelopeRequest();
    request.experience.mode = ExperienceMode::Safe;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::DenySafeMode,
        "safe mode denies scenic animation");

    request = envelopeRequest();
    request.experience.mode = ExperienceMode::Classic;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::AllowReduced,
        "classic mode reduces complex effect");
    expect(decision.durationMs == 240, "classic keeps total visibility");
    expect(
        decision.animationDurationMs == 120,
        "classic transition duration is reduced");

    request = envelopeRequest();
    request.experience.reduceMotion = true;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::AllowReduced,
        "reduced motion produces static fallback");
    expect(decision.durationMs == 240, "static fallback remains visible");
    expect(
        decision.animationDurationMs == 0,
        "static fallback has no animation");

    request = envelopeRequest();
    request.experience.powerSaver = true;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::AllowReduced,
        "battery saver reduces effect");
    expect(decision.durationMs == 240, "battery fallback remains visible");
    expect(
        decision.animationDurationMs == 0,
        "battery fallback has no animation");

    request = envelopeRequest();
    request.folderType = FolderType::Spam;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::DenySpam,
        "spam suppresses scenic effect");

    request = envelopeRequest();
    request.isPhishingSuspected = true;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::DenyPhishing,
        "phishing suppresses scenic effect");

    request = envelopeRequest();
    request.experience.soundsEnabled = false;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::AllowSilent,
        "disabled sound produces silent allowance");
    expect(!decision.soundEnabled, "silent allowance emits no sound");

    request = envelopeRequest();
    request.effectId = "unknown";
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::DenyUnknownEffect,
        "unknown effect is denied");

    request = envelopeRequest();
    request.eventType = ScenicEventType::Unknown;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::DenyUnknownEvent,
        "unknown event is denied without crashing");

    auto longDescriptor = envelopeDescriptor();
    longDescriptor.effectId = "builtin.long-envelope";
    longDescriptor.maximumDurationMs = 500;
    expect(
        registry.registerEffect(longDescriptor)
            == postale::theater::RegistrationResult::Success,
        "descriptor within hard limit is registered");
    request = envelopeRequest();
    request.effectId = longDescriptor.effectId;
    request.experience.preferredAnimationDurationMs = 400;
    decision = controller.evaluate(request);
    expect(
        decision.code == EffectDecisionCode::DenyDurationLimit,
        "runtime preference duration limit is enforced");

    int commandCount = 0;
    request = envelopeRequest();
    decision = controller.dispatch(
        request,
        [&](const postale::theater::EffectCommand& command) {
            ++commandCount;
            expect(
                command.effectId == request.effectId,
                "command contains only requested effect id");
        });
    expect(decision.shouldRun && commandCount == 1, "allowed effect dispatches");

    request.isSpam = true;
    static_cast<void>(controller.dispatch(
        request,
        [&](const postale::theater::EffectCommand&) { ++commandCount; }));
    expect(commandCount == 1, "denied effect emits no UI command");
    expect(auditCount > 0, "decisions are sent to technical audit sink");
    expect(
        lastAudit.decision == EffectDecisionCode::DenySpam,
        "audit contains machine-readable reason");
}

void eventBusTests()
{
    using postale::theater::ScenicEvent;
    using postale::theater::ScenicEventBus;
    using postale::theater::ScenicEventType;

    ScenicEventBus bus;
    int deliveries = 0;
    const auto first = bus.subscribe(
        [&](const ScenicEvent&) { ++deliveries; });
    const auto throwing = bus.subscribe(
        [](const ScenicEvent&) { throw std::runtime_error{"test"}; });

    expect(first != 0 && throwing != 0, "event handlers can subscribe");
    expect(bus.subscriberCount() == 2, "bus tracks subscribers");
    expect(
        !bus.publish(ScenicEvent{}),
        "unknown event is rejected without delivery");
    expect(deliveries == 0, "unknown event is not delivered");

    ScenicEvent event;
    event.type = ScenicEventType::DraftSaved;
    const bool cleanDelivery = bus.publish(event);
    expect(!cleanDelivery, "handler failure is reported");
    expect(deliveries == 1, "one failing handler does not block others");
    expect(bus.unsubscribe(throwing), "handler can unsubscribe");
    event.type = ScenicEventType::MessageSent;
    expect(bus.publish(event), "known event is delivered");
    expect(deliveries == 2, "remaining handler receives event");
}

} // namespace

int main()
{
    registryTests();
    controllerTests();
    eventBusTests();

    if (failures == 0) {
        std::cout << "All theater runtime tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}

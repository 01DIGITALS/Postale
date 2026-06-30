#include "theater/BuiltInEffects.h"
#include "theater/EffectRegistry.h"
#include "theater/EffectTypes.h"
#include "theater/TheaterBridge.h"
#include "theater/TheaterController.h"

#include <QCoreApplication>
#include <QObject>
#include <QString>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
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

postale::theater::EffectRequest requestFor(
    const postale::theater::ExperiencePreferences& experience = {})
{
    using postale::theater::FolderType;
    using postale::theater::MessageTrustLevel;
    using postale::theater::ScenicEventType;
    return {
        .effectId = std::string{postale::theater::newMailEnvelopeEffectId},
        .eventType = ScenicEventType::NewMailReceived,
        .accountId = "test-account",
        .folderType = FolderType::Inbox,
        .messageTrustLevel = MessageTrustLevel::Trusted,
        .unreadCount = 1,
        .isSpam = false,
        .isPhishingSuspected = false,
        .experience = experience,
    };
}

void descriptorAndDecisionTests()
{
    using postale::theater::EffectDecisionCode;
    using postale::theater::EffectRegistry;
    using postale::theater::EffectVariant;
    using postale::theater::ExperienceMode;
    using postale::theater::ExperiencePreferences;
    using postale::theater::RegistrationResult;
    using postale::theater::TheaterController;

    const auto descriptor = postale::theater::newMailEnvelopeDescriptor();
    expect(
        descriptor.effectId == "new_mail_envelope",
        "built-in effect id is stable");
    expect(descriptor.maximumDurationMs == 1200, "duration is capped at 1200 ms");
    expect(descriptor.requiresAnimation, "full variant requires animation");
    expect(!descriptor.requiresRemoteContent, "effect has no remote content");
    expect(descriptor.blockedForSpam, "effect is blocked for spam");
    expect(descriptor.blockedForPhishing, "effect is blocked for phishing");

    EffectRegistry registry;
    expect(
        postale::theater::registerBuiltInEffects(registry)
            == RegistrationResult::Success,
        "built-in effect is registered");
    expect(
        postale::theater::registerBuiltInEffects(registry)
            == RegistrationResult::DuplicateId,
        "duplicate built-in effect is rejected");

    TheaterController controller{registry};
    auto request = requestFor();
    auto decision = controller.evaluate(request);
    expect(decision.code == EffectDecisionCode::Allow, "scenic mode allows");
    expect(decision.variant == EffectVariant::Full, "scenic variant is full");
    expect(decision.durationMs == 1200, "full effect lasts at most 1200 ms");
    expect(
        decision.animationDurationMs == 1200,
        "full animation uses governed duration");

    ExperiencePreferences classic;
    classic.mode = ExperienceMode::Classic;
    decision = controller.evaluate(requestFor(classic));
    expect(
        decision.code == EffectDecisionCode::AllowReduced,
        "classic mode allows reduced fallback");
    expect(
        decision.variant == EffectVariant::Reduced,
        "classic variant is reduced");
    expect(
        decision.animationDurationMs == 120,
        "classic animation is capped at 120 ms");

    ExperiencePreferences safe;
    safe.mode = ExperienceMode::Safe;
    decision = controller.evaluate(requestFor(safe));
    expect(
        decision.code == EffectDecisionCode::DenySafeMode,
        "safe mode suppresses envelope");

    ExperiencePreferences reduced;
    reduced.reduceMotion = true;
    decision = controller.evaluate(requestFor(reduced));
    expect(
        decision.code == EffectDecisionCode::AllowReduced,
        "reduced motion uses fallback");
    expect(
        decision.variant == EffectVariant::Static,
        "reduced motion variant is static");
    expect(
        decision.animationDurationMs == 0,
        "static fallback has no animation");

    ExperiencePreferences battery;
    battery.powerSaver = true;
    decision = controller.evaluate(requestFor(battery));
    expect(
        decision.variant == EffectVariant::Static,
        "battery saver variant is static");

    request = requestFor();
    request.isSpam = true;
    expect(
        controller.evaluate(request).code == EffectDecisionCode::DenySpam,
        "spam suppresses envelope");

    request = requestFor();
    request.isPhishingSuspected = true;
    expect(
        controller.evaluate(request).code == EffectDecisionCode::DenyPhishing,
        "phishing suppresses envelope");

    ExperiencePreferences shorterLimit;
    shorterLimit.preferredAnimationDurationMs = 1000;
    expect(
        controller.evaluate(requestFor(shorterLimit)).code
            == EffectDecisionCode::DenyDurationLimit,
        "duration above active policy limit is denied");

    auto remoteDescriptor = descriptor;
    remoteDescriptor.effectId = "new_mail_envelope_remote";
    remoteDescriptor.requiresRemoteContent = true;
    expect(
        registry.registerEffect(remoteDescriptor)
            == RegistrationResult::RemoteContentRequired,
        "remote-content variant is rejected");

    int commands = 0;
    static_cast<void>(controller.dispatch(
        requestFor(),
        [&](const postale::theater::EffectCommand&) { ++commands; }));
    request = requestFor();
    request.isSpam = true;
    static_cast<void>(controller.dispatch(
        request,
        [&](const postale::theater::EffectCommand&) { ++commands; }));
    expect(commands == 1, "UI command is emitted only after allowance");
}

void bridgeTests(const std::filesystem::path& directory)
{
    using postale::theater::ExperienceMode;
    using postale::theater::ExperiencePreferences;
    using postale::theater::FolderType;
    using postale::theater::MessageTrustLevel;
    using postale::theater::ScenicEvent;
    using postale::theater::ScenicEventType;
    using postale::theater::TheaterBridge;

    ExperiencePreferences scenic;
    TheaterBridge scenicBridge{scenic, directory / "scenic"};
    int scenicCommands = 0;
    QString scenicVariant;
    QObject::connect(
        &scenicBridge,
        &TheaterBridge::effectCommand,
        [&](const QString&,
            const QString& variant,
            int,
            int,
            bool) {
            ++scenicCommands;
            scenicVariant = variant;
        });
    scenicBridge.previewNewMailEffect();
    expect(scenicCommands == 1, "scenic bridge emits command");
    expect(scenicVariant == QStringLiteral("full"), "bridge emits full variant");

    ExperiencePreferences safe;
    safe.mode = ExperienceMode::Safe;
    TheaterBridge safeBridge{safe, directory / "safe"};
    int safeCommands = 0;
    QObject::connect(
        &safeBridge,
        &TheaterBridge::effectCommand,
        [&](const QString&, const QString&, int, int, bool) { ++safeCommands; });
    safeBridge.previewNewMailEffect();
    expect(safeCommands == 0, "safe bridge emits no command");
    expect(
        safeBridge.lastDecision() == QStringLiteral("DENY_SAFE_MODE"),
        "safe denial is exposed");

    ExperiencePreferences classic;
    classic.mode = ExperienceMode::Classic;
    TheaterBridge classicBridge{classic, directory / "classic"};
    QString classicVariant;
    QObject::connect(
        &classicBridge,
        &TheaterBridge::effectCommand,
        [&](const QString&,
            const QString& variant,
            int,
            int,
            bool) { classicVariant = variant; });
    classicBridge.previewNewMailEffect();
    expect(
        classicVariant == QStringLiteral("reduced"),
        "classic bridge emits reduced variant");

    int suspiciousCommands = 0;
    QObject::connect(
        &scenicBridge,
        &TheaterBridge::effectCommand,
        [&](const QString&, const QString&, int, int, bool) {
            ++suspiciousCommands;
        });
    ScenicEvent suspicious{
        .type = ScenicEventType::NewMailReceived,
        .accountId = "sensitive-account-reference",
        .folderType = FolderType::Inbox,
        .messageTrustLevel = MessageTrustLevel::Suspicious,
        .unreadCount = 3,
        .isSpam = false,
        .isPhishingSuspected = true,
    };
    static_cast<void>(scenicBridge.publish(suspicious));
    expect(
        suspiciousCommands == 0,
        "phishing event emits no additional command");
    expect(
        scenicBridge.lastDecision() == QStringLiteral("DENY_PHISHING"),
        "phishing denial is audited");

    std::ifstream audit{directory / "scenic" / "postale.log"};
    const std::string contents{
        std::istreambuf_iterator<char>{audit},
        std::istreambuf_iterator<char>{}};
    expect(
        contents.find("sensitive-account-reference") == std::string::npos,
        "audit excludes account reference");
    expect(
        contents.find("DENY_PHISHING") != std::string::npos,
        "audit retains machine-readable decision");
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication application{argc, argv};
    const auto directory =
        std::filesystem::temp_directory_path() / "postale-envelope-tests";
    std::error_code ignored;
    std::filesystem::remove_all(directory, ignored);

    descriptorAndDecisionTests();
    bridgeTests(directory);

    std::filesystem::remove_all(directory, ignored);
    if (failures == 0) {
        std::cout << "All new mail envelope tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}

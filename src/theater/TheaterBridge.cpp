#include "theater/TheaterBridge.h"

#include "platform/AppPaths.h"
#include "theater/BuiltInEffects.h"
#include "theater/EffectTypes.h"

#include <QString>

#include <string>
#include <utility>

namespace postale::theater {
namespace {

QString fromUtf8(const std::string_view value)
{
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

} // namespace

TheaterBridge::TheaterBridge(
    ExperiencePreferences preferences,
    QObject* parent)
    : TheaterBridge{
          std::move(preferences),
          platform::AppPaths::logDirectory(),
          parent}
{
}

TheaterBridge::TheaterBridge(
    ExperiencePreferences preferences,
    std::filesystem::path auditDirectory,
    QObject* parent)
    : QObject{parent}
    , preferences_{std::move(preferences)}
    , auditLog_{std::move(auditDirectory)}
    , controller_{
          registry_,
          [this](const TheaterAuditEvent& event) { handleAudit(event); }}
{
    const auto registration = registerBuiltInEffects(registry_);
    if (registration != RegistrationResult::Success) {
        setLastDecision(QStringLiteral("REGISTRY_ERROR"));
    }

    subscriptionId_ = eventBus_.subscribe(
        [this](const ScenicEvent& event) { handleEvent(event); });
}

QString TheaterBridge::lastDecision() const
{
    return lastDecision_;
}

bool TheaterBridge::publish(const ScenicEvent& event)
{
    return eventBus_.publish(event);
}

void TheaterBridge::previewNewMailEffect()
{
    ScenicEvent event;
    event.type = ScenicEventType::NewMailReceived;
    event.folderType = FolderType::Inbox;
    event.messageTrustLevel = MessageTrustLevel::Trusted;
    event.unreadCount = 1;
    static_cast<void>(publish(event));
}

void TheaterBridge::stopAllEffects()
{
    emit stopEffects();
}

void TheaterBridge::handleEvent(const ScenicEvent& event)
{
    if (event.type != ScenicEventType::NewMailReceived) {
        return;
    }

    const EffectRequest request{
        .effectId = std::string{newMailEnvelopeEffectId},
        .eventType = event.type,
        .accountId = event.accountId,
        .folderType = event.folderType,
        .messageTrustLevel = event.messageTrustLevel,
        .unreadCount = event.unreadCount,
        .isSpam = event.isSpam,
        .isPhishingSuspected = event.isPhishingSuspected,
        .experience = preferences_,
    };

    static_cast<void>(controller_.dispatch(
        request,
        [this](const EffectCommand& command) {
            emit effectCommand(
                fromUtf8(command.effectId),
                fromUtf8(toString(command.variant)),
                static_cast<int>(command.durationMs),
                static_cast<int>(command.animationDurationMs),
                command.soundEnabled);
        }));
}

void TheaterBridge::handleAudit(const TheaterAuditEvent& event)
{
    setLastDecision(fromUtf8(toString(event.decision)));
    const std::string message =
        "theater effect=" + event.effectId
        + " event=" + std::string{toString(event.eventType)}
        + " decision=" + std::string{toString(event.decision)};
    static_cast<void>(auditLog_.write("info", message));
}

void TheaterBridge::setLastDecision(QString decision)
{
    if (lastDecision_ == decision) {
        return;
    }
    lastDecision_ = std::move(decision);
    emit lastDecisionChanged();
}

} // namespace postale::theater

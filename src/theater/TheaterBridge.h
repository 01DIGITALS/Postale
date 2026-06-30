#pragma once

#include "platform/LocalLog.h"
#include "theater/EffectRegistry.h"
#include "theater/ExperiencePolicy.h"
#include "theater/ScenicEventBus.h"
#include "theater/TheaterController.h"

#include <QObject>
#include <QString>

#include <filesystem>

namespace postale::theater {

class TheaterBridge final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString lastDecision READ lastDecision NOTIFY lastDecisionChanged)

public:
    explicit TheaterBridge(
        ExperiencePreferences preferences,
        QObject* parent = nullptr);
    TheaterBridge(
        ExperiencePreferences preferences,
        std::filesystem::path auditDirectory,
        QObject* parent = nullptr);

    [[nodiscard]] QString lastDecision() const;
    [[nodiscard]] bool publish(const ScenicEvent& event);

    Q_INVOKABLE void previewNewMailEffect();
    Q_INVOKABLE void stopAllEffects();

signals:
    void effectCommand(
        const QString& effectId,
        const QString& variant,
        int durationMs,
        int animationDurationMs,
        bool soundEnabled);
    void stopEffects();
    void lastDecisionChanged();

private:
    void handleEvent(const ScenicEvent& event);
    void handleAudit(const TheaterAuditEvent& event);
    void setLastDecision(QString decision);

    ExperiencePreferences preferences_;
    EffectRegistry registry_;
    platform::LocalLog auditLog_;
    TheaterController controller_;
    ScenicEventBus eventBus_;
    ScenicEventBus::SubscriptionId subscriptionId_{0};
    QString lastDecision_;
};

} // namespace postale::theater

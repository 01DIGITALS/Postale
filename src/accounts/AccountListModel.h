#pragma once

#include "accounts/AccountRegistry.h"

#include <QAbstractListModel>
#include <QHash>
#include <QModelIndex>
#include <QString>
#include <QVariant>
#include <QVariantMap>

#include <filesystem>

namespace postale::accounts {

class AccountListModel final : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    enum Role {
        AccountIdRole = Qt::UserRole + 1,
        DisplayNameRole,
        EmailAddressRole,
        ImapHostRole,
        ImapPortRole,
        ImapSecurityRole,
        SmtpHostRole,
        SmtpPortRole,
        SmtpSecurityRole,
        AuthMethodRole,
        CreatedAtRole,
        UpdatedAtRole,
        EnabledRole
    };
    Q_ENUM(Role)

    explicit AccountListModel(QObject* parent = nullptr);
    explicit AccountListModel(
        std::filesystem::path configFile,
        QObject* parent = nullptr);

    [[nodiscard]] int rowCount(
        const QModelIndex& parent = QModelIndex{}) const override;
    [[nodiscard]] int count() const noexcept;
    [[nodiscard]] QVariant data(
        const QModelIndex& index,
        int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString lastError() const;

    Q_INVOKABLE bool addAccount(
        const QString& displayName,
        const QString& emailAddress,
        const QString& imapHost,
        int imapPort,
        const QString& imapSecurity,
        const QString& smtpHost,
        int smtpPort,
        const QString& smtpSecurity,
        const QString& authMethod);
    Q_INVOKABLE bool removeAccount(int row);
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void countChanged();
    void lastErrorChanged();

private:
    [[nodiscard]] std::string uniqueAccountId(
        const QString& emailAddress) const;
    void load();
    void setLastError(QString message);

    std::filesystem::path configFile_;
    AccountRegistry registry_;
    QString lastError_;
};

} // namespace postale::accounts

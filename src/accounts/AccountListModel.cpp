#include "accounts/AccountListModel.h"

#include "accounts/AccountJsonStore.h"
#include "platform/AppPaths.h"

#include <QDateTime>

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>

namespace postale::accounts {
namespace {

QString fromUtf8(const std::string& value)
{
    return QString::fromUtf8(value);
}

std::string toUtf8(const QString& value)
{
    const QByteArray encoded = value.toUtf8();
    return {encoded.constData(), static_cast<std::size_t>(encoded.size())};
}

std::optional<TransportSecurity> transportSecurity(const QString& value)
{
    if (value == QStringLiteral("none")) {
        return TransportSecurity::None;
    }
    if (value == QStringLiteral("starttls")) {
        return TransportSecurity::StartTls;
    }
    if (value == QStringLiteral("tls")) {
        return TransportSecurity::Tls;
    }
    return std::nullopt;
}

std::optional<AuthMethod> authenticationMethod(const QString& value)
{
    if (value == QStringLiteral("password")) {
        return AuthMethod::Password;
    }
    if (value == QStringLiteral("oauth2")) {
        return AuthMethod::OAuth2;
    }
    return std::nullopt;
}

} // namespace

AccountListModel::AccountListModel(QObject* parent)
    : AccountListModel{platform::AppPaths::accountConfigFile(), parent}
{
}

AccountListModel::AccountListModel(
    std::filesystem::path configFile,
    QObject* parent)
    : QAbstractListModel{parent}
    , configFile_{std::move(configFile)}
{
    load();
}

int AccountListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(registry_.size());
}

int AccountListModel::count() const noexcept
{
    return static_cast<int>(registry_.size());
}

QVariant AccountListModel::data(const QModelIndex& index, const int role) const
{
    if (!index.isValid() || index.row() < 0
        || index.row() >= rowCount()) {
        return {};
    }

    const auto& account =
        registry_.accounts()[static_cast<std::size_t>(index.row())];
    switch (role) {
    case AccountIdRole:
        return fromUtf8(account.accountId);
    case DisplayNameRole:
        return fromUtf8(account.displayName);
    case EmailAddressRole:
        return fromUtf8(account.emailAddress);
    case ImapHostRole:
        return fromUtf8(account.imapHost);
    case ImapPortRole:
        return static_cast<int>(account.imapPort);
    case ImapSecurityRole:
        return fromUtf8(toString(account.imapSecurity));
    case SmtpHostRole:
        return fromUtf8(account.smtpHost);
    case SmtpPortRole:
        return static_cast<int>(account.smtpPort);
    case SmtpSecurityRole:
        return fromUtf8(toString(account.smtpSecurity));
    case AuthMethodRole:
        return fromUtf8(toString(account.authMethod));
    case CreatedAtRole:
        return fromUtf8(account.createdAt);
    case UpdatedAtRole:
        return fromUtf8(account.updatedAt);
    case EnabledRole:
        return account.enabled;
    default:
        return {};
    }
}

QHash<int, QByteArray> AccountListModel::roleNames() const
{
    return {
        {AccountIdRole, "accountId"},
        {DisplayNameRole, "displayName"},
        {EmailAddressRole, "emailAddress"},
        {ImapHostRole, "imapHost"},
        {ImapPortRole, "imapPort"},
        {ImapSecurityRole, "imapSecurity"},
        {SmtpHostRole, "smtpHost"},
        {SmtpPortRole, "smtpPort"},
        {SmtpSecurityRole, "smtpSecurity"},
        {AuthMethodRole, "authMethod"},
        {CreatedAtRole, "createdAt"},
        {UpdatedAtRole, "updatedAt"},
        {EnabledRole, "enabled"},
    };
}

QString AccountListModel::lastError() const
{
    return lastError_;
}

bool AccountListModel::addAccount(
    const QString& displayName,
    const QString& emailAddress,
    const QString& imapHost,
    const int imapPort,
    const QString& imapSecurity,
    const QString& smtpHost,
    const int smtpPort,
    const QString& smtpSecurity,
    const QString& authMethod)
{
    const auto imapTransport = transportSecurity(imapSecurity);
    const auto smtpTransport = transportSecurity(smtpSecurity);
    const auto authentication = authenticationMethod(authMethod);
    constexpr int maximumPort =
        static_cast<int>(std::numeric_limits<std::uint16_t>::max());
    if (!imapTransport || !smtpTransport || !authentication
        || imapPort <= 0 || imapPort > maximumPort
        || smtpPort <= 0 || smtpPort > maximumPort) {
        setLastError(tr("Parametri di sicurezza o porte non validi."));
        return false;
    }

    const std::string timestamp =
        QDateTime::currentDateTime().toString(Qt::ISODate).toStdString();
    Account account{
        .accountId = uniqueAccountId(emailAddress),
        .displayName = toUtf8(displayName.trimmed()),
        .emailAddress = toUtf8(emailAddress.trimmed().toLower()),
        .imapHost = toUtf8(imapHost.trimmed().toLower()),
        .imapPort = static_cast<std::uint16_t>(imapPort),
        .imapSecurity = *imapTransport,
        .smtpHost = toUtf8(smtpHost.trimmed().toLower()),
        .smtpPort = static_cast<std::uint16_t>(smtpPort),
        .smtpSecurity = *smtpTransport,
        .authMethod = *authentication,
        .createdAt = timestamp,
        .updatedAt = timestamp,
        .enabled = true,
    };

    const auto errors = validate(account);
    if (!errors.empty()) {
        setLastError(
            fromUtf8(errors.front().field + ": " + errors.front().message));
        return false;
    }

    AccountRegistry candidate = registry_;
    if (candidate.add(account) != RegistryResult::Success) {
        setLastError(tr("Impossibile aggiungere l'account."));
        return false;
    }

    std::string storageError;
    if (!AccountJsonStore::save(
            configFile_,
            candidate.accounts(),
            storageError)) {
        setLastError(fromUtf8(storageError));
        return false;
    }

    const int newRow = rowCount();
    beginInsertRows(QModelIndex{}, newRow, newRow);
    registry_ = std::move(candidate);
    endInsertRows();
    setLastError({});
    emit countChanged();
    return true;
}

bool AccountListModel::removeAccount(const int row)
{
    if (row < 0 || row >= rowCount()) {
        setLastError(tr("Account inesistente."));
        return false;
    }

    AccountRegistry candidate = registry_;
    const auto accountId =
        candidate.accounts()[static_cast<std::size_t>(row)].accountId;
    if (candidate.remove(accountId) != RegistryResult::Success) {
        setLastError(tr("Impossibile rimuovere l'account."));
        return false;
    }

    std::string storageError;
    if (!AccountJsonStore::save(
            configFile_,
            candidate.accounts(),
            storageError)) {
        setLastError(fromUtf8(storageError));
        return false;
    }

    beginRemoveRows(QModelIndex{}, row, row);
    registry_ = std::move(candidate);
    endRemoveRows();
    setLastError({});
    emit countChanged();
    return true;
}

QVariantMap AccountListModel::get(const int row) const
{
    QVariantMap result;
    if (row < 0 || row >= rowCount()) {
        return result;
    }

    const QModelIndex modelIndex = index(row);
    const auto roles = roleNames();
    for (auto iterator = roles.cbegin();
         iterator != roles.cend();
         ++iterator) {
        result.insert(
            QString::fromUtf8(iterator.value()),
            data(modelIndex, iterator.key()));
    }
    return result;
}

std::string AccountListModel::uniqueAccountId(
    const QString& emailAddress) const
{
    QString identifier;
    bool previousDash = false;
    for (const QChar character : emailAddress.trimmed().toLower()) {
        const auto codePoint = character.unicode();
        const bool asciiLetter =
            (codePoint >= 'a' && codePoint <= 'z');
        const bool asciiDigit =
            (codePoint >= '0' && codePoint <= '9');
        if (asciiLetter || asciiDigit || codePoint == '.') {
            identifier.append(character);
            previousDash = false;
        } else if (!previousDash) {
            identifier.append('-');
            previousDash = true;
        }
    }
    while (identifier.startsWith('-')) {
        identifier.remove(0, 1);
    }
    while (identifier.endsWith('-')) {
        identifier.chop(1);
    }
    if (identifier.isEmpty()) {
        identifier = QStringLiteral("account");
    }

    const QString base = identifier;
    int suffix = 2;
    while (registry_.find(toUtf8(identifier)) != nullptr) {
        identifier = base + '-' + QString::number(suffix);
        ++suffix;
    }
    return toUtf8(identifier);
}

void AccountListModel::load()
{
    const auto result = AccountJsonStore::load(configFile_);
    if (!result.ok()) {
        setLastError(fromUtf8(result.error));
        return;
    }

    for (const auto& account : result.accounts) {
        if (registry_.add(account) != RegistryResult::Success) {
            setLastError(tr("Configurazione account incoerente."));
            registry_ = {};
            return;
        }
    }
}

void AccountListModel::setLastError(QString message)
{
    if (lastError_ == message) {
        return;
    }
    lastError_ = std::move(message);
    emit lastErrorChanged();
}

} // namespace postale::accounts

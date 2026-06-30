#include "accounts/AccountListModel.h"

#include <QCoreApplication>
#include <QModelIndex>
#include <QString>

#include <filesystem>
#include <iostream>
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

bool addTestAccount(postale::accounts::AccountListModel& model)
{
    return model.addAccount(
        QStringLiteral("Marta Rossi"),
        QStringLiteral("marta@example.org"),
        QStringLiteral("imap.example.org"),
        993,
        QStringLiteral("tls"),
        QStringLiteral("smtp.example.org"),
        587,
        QStringLiteral("starttls"),
        QStringLiteral("oauth2"));
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication application{argc, argv};
    const auto directory =
        std::filesystem::temp_directory_path() / "postale-qt-account-tests";
    const auto configFile = directory / "accounts.json";
    std::error_code ignored;
    std::filesystem::remove_all(directory, ignored);

    {
        postale::accounts::AccountListModel model{configFile};
        expect(model.rowCount() == 0, "new model is empty");
        expect(addTestAccount(model), "valid account can be added through Qt");
        expect(model.rowCount() == 1, "Qt model exposes the inserted row");
        expect(
            model.get(0).value(QStringLiteral("emailAddress")).toString()
                == QStringLiteral("marta@example.org"),
            "Qt role map exposes the email");
        expect(
            std::filesystem::exists(configFile),
            "Qt model persists accounts.json");
    }

    {
        postale::accounts::AccountListModel reloaded{configFile};
        expect(reloaded.rowCount() == 1, "Qt model reloads persisted account");
        expect(reloaded.removeAccount(0), "Qt model removes account");
        expect(reloaded.rowCount() == 0, "removed row disappears");
        expect(
            !reloaded.addAccount(
                QStringLiteral("Invalid"),
                QStringLiteral("not-an-email"),
                QStringLiteral("imap.example.org"),
                993,
                QStringLiteral("tls"),
                QStringLiteral("smtp.example.org"),
                465,
                QStringLiteral("tls"),
                QStringLiteral("password")),
            "Qt model rejects invalid account");
        expect(!reloaded.lastError().isEmpty(), "validation error is exposed");
    }

    std::filesystem::remove_all(directory, ignored);
    return failures == 0 ? 0 : 1;
}

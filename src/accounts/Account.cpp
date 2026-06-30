#include "accounts/Account.h"

#include <algorithm>
#include <cctype>
#include <string_view>

namespace postale::accounts {
namespace {

bool containsWhitespace(const std::string_view value)
{
    return std::ranges::any_of(value, [](const unsigned char character) {
        return std::isspace(character) != 0;
    });
}

bool validIdentifier(const std::string_view identifier)
{
    return !identifier.empty()
        && std::ranges::all_of(identifier, [](const char character) {
               return (character >= 'a' && character <= 'z')
                   || (character >= 'A' && character <= 'Z')
                   || (character >= '0' && character <= '9')
                   || character == '-' || character == '_'
                   || character == '.';
           });
}

bool validEmail(const std::string_view email)
{
    if (email.empty() || containsWhitespace(email)) {
        return false;
    }

    const auto separator = email.find('@');
    return separator != std::string_view::npos
        && separator > 0
        && separator + 1 < email.size()
        && email.find('@', separator + 1) == std::string_view::npos;
}

void require(
    std::vector<ValidationError>& errors,
    const bool condition,
    std::string field,
    std::string message)
{
    if (!condition) {
        errors.push_back({std::move(field), std::move(message)});
    }
}

} // namespace

std::vector<ValidationError> validate(const Account& account)
{
    std::vector<ValidationError> errors;

    require(
        errors,
        validIdentifier(account.accountId),
        "account_id",
        "deve contenere solo lettere, numeri, punto, trattino o underscore");
    require(
        errors,
        !account.displayName.empty() && account.displayName.size() <= 128,
        "display_name",
        "deve contenere da 1 a 128 caratteri");
    require(
        errors,
        validEmail(account.emailAddress),
        "email_address",
        "non è un indirizzo email valido");
    require(
        errors,
        !account.imapHost.empty() && !containsWhitespace(account.imapHost),
        "imap_host",
        "non può essere vuoto o contenere spazi");
    require(
        errors,
        account.imapPort != 0,
        "imap_port",
        "deve essere compresa tra 1 e 65535");
    require(
        errors,
        !account.smtpHost.empty() && !containsWhitespace(account.smtpHost),
        "smtp_host",
        "non può essere vuoto o contenere spazi");
    require(
        errors,
        account.smtpPort != 0,
        "smtp_port",
        "deve essere compresa tra 1 e 65535");
    require(
        errors,
        !account.createdAt.empty(),
        "created_at",
        "non può essere vuoto");
    require(
        errors,
        !account.updatedAt.empty(),
        "updated_at",
        "non può essere vuoto");

    return errors;
}

std::string toString(const TransportSecurity security)
{
    switch (security) {
    case TransportSecurity::None:
        return "none";
    case TransportSecurity::StartTls:
        return "starttls";
    case TransportSecurity::Tls:
        return "tls";
    }
    return "none";
}

std::string toString(const AuthMethod method)
{
    switch (method) {
    case AuthMethod::Password:
        return "password";
    case AuthMethod::OAuth2:
        return "oauth2";
    }
    return "password";
}

} // namespace postale::accounts

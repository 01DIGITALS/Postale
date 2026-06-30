#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace postale::accounts {

enum class TransportSecurity {
    None,
    StartTls,
    Tls
};

enum class AuthMethod {
    Password,
    OAuth2
};

struct Account {
    std::string accountId;
    std::string displayName;
    std::string emailAddress;
    std::string imapHost;
    std::uint16_t imapPort{993};
    TransportSecurity imapSecurity{TransportSecurity::Tls};
    std::string smtpHost;
    std::uint16_t smtpPort{465};
    TransportSecurity smtpSecurity{TransportSecurity::Tls};
    AuthMethod authMethod{AuthMethod::Password};
    std::string createdAt;
    std::string updatedAt;
    bool enabled{true};

    [[nodiscard]] bool operator==(const Account&) const = default;
};

struct ValidationError {
    std::string field;
    std::string message;
};

[[nodiscard]] std::vector<ValidationError> validate(const Account& account);
[[nodiscard]] std::string toString(TransportSecurity security);
[[nodiscard]] std::string toString(AuthMethod method);

} // namespace postale::accounts

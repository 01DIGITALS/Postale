#pragma once

#include "accounts/Account.h"

#include <optional>
#include <string_view>
#include <vector>

namespace postale::accounts {

enum class RegistryResult {
    Success,
    InvalidAccount,
    DuplicateId,
    NotFound
};

class AccountRegistry {
public:
    [[nodiscard]] RegistryResult add(Account account);
    [[nodiscard]] RegistryResult update(Account account);
    [[nodiscard]] RegistryResult remove(std::string_view accountId);

    [[nodiscard]] const Account* find(std::string_view accountId) const;
    [[nodiscard]] const std::vector<Account>& accounts() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;

private:
    std::vector<Account> accounts_;
};

} // namespace postale::accounts

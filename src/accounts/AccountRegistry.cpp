#include "accounts/AccountRegistry.h"

#include <algorithm>
#include <utility>

namespace postale::accounts {

RegistryResult AccountRegistry::add(Account account)
{
    if (!validate(account).empty()) {
        return RegistryResult::InvalidAccount;
    }
    if (find(account.accountId) != nullptr) {
        return RegistryResult::DuplicateId;
    }

    accounts_.push_back(std::move(account));
    return RegistryResult::Success;
}

RegistryResult AccountRegistry::update(Account account)
{
    if (!validate(account).empty()) {
        return RegistryResult::InvalidAccount;
    }

    const auto iterator = std::ranges::find(
        accounts_,
        account.accountId,
        &Account::accountId);
    if (iterator == accounts_.end()) {
        return RegistryResult::NotFound;
    }

    *iterator = std::move(account);
    return RegistryResult::Success;
}

RegistryResult AccountRegistry::remove(const std::string_view accountId)
{
    const auto iterator = std::ranges::find(
        accounts_,
        accountId,
        &Account::accountId);
    if (iterator == accounts_.end()) {
        return RegistryResult::NotFound;
    }

    accounts_.erase(iterator);
    return RegistryResult::Success;
}

const Account* AccountRegistry::find(const std::string_view accountId) const
{
    const auto iterator = std::ranges::find(
        accounts_,
        accountId,
        &Account::accountId);
    return iterator == accounts_.end() ? nullptr : &*iterator;
}

const std::vector<Account>& AccountRegistry::accounts() const noexcept
{
    return accounts_;
}

std::size_t AccountRegistry::size() const noexcept
{
    return accounts_.size();
}

} // namespace postale::accounts

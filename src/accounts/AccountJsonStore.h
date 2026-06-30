#pragma once

#include "accounts/Account.h"

#include <filesystem>
#include <string>
#include <vector>

namespace postale::accounts {

struct LoadResult {
    std::vector<Account> accounts;
    std::string error;

    [[nodiscard]] bool ok() const noexcept { return error.empty(); }
};

class AccountJsonStore {
public:
    [[nodiscard]] static bool save(
        const std::filesystem::path& filePath,
        const std::vector<Account>& accounts,
        std::string& error);

    [[nodiscard]] static LoadResult load(
        const std::filesystem::path& filePath);
};

} // namespace postale::accounts

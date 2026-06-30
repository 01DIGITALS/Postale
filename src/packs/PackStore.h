#pragma once

#include "packs/PackValidator.h"

#include <filesystem>
#include <string>

namespace postale::packs {

enum class PackStoreCode {
    Success,
    InvalidPlan,
    ArchiveChanged,
    UnsafeStoreRoot,
    AlreadyInstalled,
    ExtractionFailed,
    VerificationFailed,
    AtomicInstallFailed,
    NotFound,
    RemovalFailed
};

struct PackStoreResult {
    PackStoreCode code{PackStoreCode::InvalidPlan};
    std::filesystem::path installedPath;
    std::string message;

    [[nodiscard]] bool ok() const noexcept
    {
        return code == PackStoreCode::Success;
    }
};

class PackStore {
public:
    explicit PackStore(std::filesystem::path userPackRoot);
    [[nodiscard]] static PackStore forCurrentUser();

    [[nodiscard]] const std::filesystem::path& root() const noexcept;
    [[nodiscard]] PackStoreResult install(const PackInstallPlan& plan) const;
    [[nodiscard]] PackStoreResult remove(
        std::string_view packId,
        std::string_view version) const;

private:
    [[nodiscard]] bool prepareRoot(std::string& error) const;

    std::filesystem::path root_;
};

} // namespace postale::packs

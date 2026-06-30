#pragma once

#include "packs/PackManifest.h"
#include "packs/PackPreview.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace postale::packs {

enum class PackValidationCode {
    InvalidExtension,
    ArchiveUnavailable,
    ArchiveTooLarge,
    TooManyEntries,
    UnsafeEntryType,
    UnsafePath,
    DuplicatePath,
    ExecutableContent,
    UnsupportedAsset,
    AssetTooLarge,
    TotalSizeExceeded,
    ManifestMissing,
    ManifestInvalid,
    PermissionDenied,
    LicenseMissing,
    CompatibilityMismatch,
    AssetMissing,
    AssetUndeclared,
    SizeMismatch,
    HashMismatch,
    MediaTypeMismatch,
    DeclaredSizeMismatch,
    RemoteResource,
    ArchiveChanged
};

struct PackValidationIssue {
    PackValidationCode code{PackValidationCode::ArchiveUnavailable};
    std::string path;
    std::string message;
};

class PackInstallPlan {
public:
    [[nodiscard]] const std::filesystem::path& archivePath() const noexcept;
    [[nodiscard]] const std::string& archiveSha256() const noexcept;
    [[nodiscard]] const PackManifest& manifest() const noexcept;
    [[nodiscard]] const PackPreview& preview() const noexcept;

private:
    friend class PackValidator;

    PackInstallPlan(
        std::filesystem::path archivePath,
        std::string archiveSha256,
        PackManifest manifest,
        PackPreview preview);

    std::filesystem::path archivePath_;
    std::string archiveSha256_;
    PackManifest manifest_;
    PackPreview preview_;
};

struct PackValidationResult {
    std::optional<PackInstallPlan> installPlan;
    std::vector<PackValidationIssue> issues;

    [[nodiscard]] bool ok() const noexcept
    {
        return installPlan.has_value() && issues.empty();
    }
};

class PackValidator {
public:
    static constexpr std::uint64_t maximumArchiveBytes = 64ULL * 1024 * 1024;
    static constexpr std::uint64_t maximumInstalledBytes = 64ULL * 1024 * 1024;
    static constexpr std::uint64_t maximumAssetBytes = 16ULL * 1024 * 1024;
    static constexpr std::size_t maximumEntries = 512;

    explicit PackValidator(std::string currentPostaleVersion);

    [[nodiscard]] PackValidationResult validate(
        const std::filesystem::path& archivePath) const;

    [[nodiscard]] static bool isSafeRelativePath(
        std::string_view path) noexcept;

private:
    std::string currentPostaleVersion_;
};

} // namespace postale::packs

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace postale::packs {

enum class PackType {
    Theme,
    Stationery,
    Mixed
};

struct PackPermissions {
    bool containsThemes{false};
    bool containsSounds{false};
    bool containsPostmen{false};
    bool containsRemoteResources{false};
    bool containsExecutableCode{false};
};

struct PackAsset {
    std::string path;
    std::uint64_t sizeBytes{0};
    std::string sha256;
    std::string mediaType;

    [[nodiscard]] bool operator==(const PackAsset&) const = default;
};

struct PackManifest {
    std::uint32_t schemaVersion{1};
    std::string packId;
    std::string name;
    std::string version;
    std::string author;
    std::string license;
    std::string minimumPostaleVersion;
    std::optional<std::string> maximumPostaleVersion;
    PackType type{PackType::Mixed};
    std::string description;
    std::string createdAt;
    std::uint64_t declaredSizeBytes{0};
    PackPermissions permissions;
    std::vector<PackAsset> assets;
};

enum class ManifestIssueCode {
    InvalidJson,
    UnknownField,
    MissingField,
    InvalidType,
    UnsupportedSchema,
    InvalidIdentifier,
    InvalidVersion,
    InvalidPackType,
    InvalidPermission,
    InvalidAsset,
    DuplicateAsset
};

struct ManifestIssue {
    ManifestIssueCode code{ManifestIssueCode::InvalidJson};
    std::string field;
    std::string message;
};

struct ManifestParseResult {
    std::optional<PackManifest> manifest;
    std::vector<ManifestIssue> issues;

    [[nodiscard]] bool ok() const noexcept
    {
        return manifest.has_value() && issues.empty();
    }
};

class PackManifestParser {
public:
    static constexpr std::uint32_t supportedSchemaVersion = 1;
    static constexpr std::size_t maximumManifestBytes = 1024 * 1024;

    [[nodiscard]] static ManifestParseResult parse(std::string_view json);
    [[nodiscard]] static bool isIdentifier(std::string_view value) noexcept;
    [[nodiscard]] static bool isSemanticVersion(
        std::string_view value) noexcept;
};

[[nodiscard]] std::string_view toString(PackType type) noexcept;

} // namespace postale::packs

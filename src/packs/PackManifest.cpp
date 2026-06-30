#include "packs/PackManifest.h"

#include "packs/PackCrypto.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <limits>
#include <string>
#include <unordered_set>

namespace postale::packs {
namespace {

using Json = nlohmann::json;

void addIssue(
    std::vector<ManifestIssue>& issues,
    const ManifestIssueCode code,
    std::string field,
    std::string message)
{
    issues.push_back({
        .code = code,
        .field = std::move(field),
        .message = std::move(message),
    });
}

void rejectUnknownFields(
    const Json& object,
    const std::unordered_set<std::string_view>& allowed,
    const std::string_view prefix,
    std::vector<ManifestIssue>& issues)
{
    if (!object.is_object()) {
        return;
    }
    for (auto iterator = object.cbegin(); iterator != object.cend(); ++iterator) {
        if (!allowed.contains(iterator.key())) {
            addIssue(
                issues,
                ManifestIssueCode::UnknownField,
                std::string{prefix} + iterator.key(),
                "campo non riconosciuto");
        }
    }
}

const Json* requiredField(
    const Json& object,
    const std::string_view key,
    const std::string_view prefix,
    std::vector<ManifestIssue>& issues)
{
    const auto iterator = object.find(key);
    if (iterator == object.end()) {
        addIssue(
            issues,
            ManifestIssueCode::MissingField,
            std::string{prefix} + std::string{key},
            "campo obbligatorio mancante");
        return nullptr;
    }
    return &*iterator;
}

std::optional<std::string> requiredString(
    const Json& object,
    const std::string_view key,
    const std::string_view prefix,
    const std::size_t maximumLength,
    std::vector<ManifestIssue>& issues)
{
    const Json* value = requiredField(object, key, prefix, issues);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (!value->is_string()) {
        addIssue(
            issues,
            ManifestIssueCode::InvalidType,
            std::string{prefix} + std::string{key},
            "deve essere una stringa");
        return std::nullopt;
    }

    const std::string result = value->get<std::string>();
    if (result.empty() || result.size() > maximumLength) {
        addIssue(
            issues,
            ManifestIssueCode::InvalidType,
            std::string{prefix} + std::string{key},
            "stringa vuota o troppo lunga");
        return std::nullopt;
    }
    return result;
}

std::optional<std::uint64_t> requiredUnsigned(
    const Json& object,
    const std::string_view key,
    const std::string_view prefix,
    std::vector<ManifestIssue>& issues)
{
    const Json* value = requiredField(object, key, prefix, issues);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (!value->is_number_unsigned()) {
        addIssue(
            issues,
            ManifestIssueCode::InvalidType,
            std::string{prefix} + std::string{key},
            "deve essere un intero senza segno");
        return std::nullopt;
    }
    return value->get<std::uint64_t>();
}

std::optional<bool> requiredBoolean(
    const Json& object,
    const std::string_view key,
    const std::string_view prefix,
    std::vector<ManifestIssue>& issues)
{
    const Json* value = requiredField(object, key, prefix, issues);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (!value->is_boolean()) {
        addIssue(
            issues,
            ManifestIssueCode::InvalidType,
            std::string{prefix} + std::string{key},
            "deve essere booleano");
        return std::nullopt;
    }
    return value->get<bool>();
}

bool validVersionPart(const std::string_view part)
{
    if (part.empty() || (part.size() > 1 && part.front() == '0')) {
        return false;
    }
    return std::ranges::all_of(part, [](const char character) {
        return character >= '0' && character <= '9';
    });
}

bool validVersionSuffix(const std::string_view suffix)
{
    if (suffix.empty()) {
        return false;
    }
    return std::ranges::all_of(suffix, [](const char character) {
        return std::isalnum(static_cast<unsigned char>(character)) != 0
            || character == '.'
            || character == '-';
    });
}

} // namespace

ManifestParseResult PackManifestParser::parse(const std::string_view json)
{
    ManifestParseResult result;
    if (json.empty() || json.size() > maximumManifestBytes) {
        addIssue(
            result.issues,
            ManifestIssueCode::InvalidJson,
            "manifest",
            "manifest vuoto o troppo grande");
        return result;
    }

    Json root;
    try {
        root = Json::parse(json.begin(), json.end(), nullptr, false, true);
    } catch (const Json::exception&) {
        root = Json::value_t::discarded;
    }
    if (root.is_discarded() || !root.is_object()) {
        addIssue(
            result.issues,
            ManifestIssueCode::InvalidJson,
            "manifest",
            "JSON non valido o radice non oggetto");
        return result;
    }

    static const std::unordered_set<std::string_view> rootFields{
        "schema_version",
        "pack_id",
        "name",
        "version",
        "author",
        "license",
        "min_postale_version",
        "max_postale_version",
        "type",
        "description",
        "created_at",
        "declared_size_bytes",
        "permissions",
        "assets",
    };
    rejectUnknownFields(root, rootFields, "", result.issues);

    PackManifest manifest;
    const auto schema = requiredUnsigned(
        root,
        "schema_version",
        "",
        result.issues);
    if (schema
        && *schema <= std::numeric_limits<std::uint32_t>::max()) {
        manifest.schemaVersion = static_cast<std::uint32_t>(*schema);
        if (manifest.schemaVersion != supportedSchemaVersion) {
            addIssue(
                result.issues,
                ManifestIssueCode::UnsupportedSchema,
                "schema_version",
                "versione schema non supportata");
        }
    } else if (schema) {
        addIssue(
            result.issues,
            ManifestIssueCode::UnsupportedSchema,
            "schema_version",
            "versione schema fuori intervallo");
    }

    const auto packId = requiredString(
        root, "pack_id", "", 128, result.issues);
    const auto name = requiredString(root, "name", "", 256, result.issues);
    const auto version = requiredString(
        root, "version", "", 64, result.issues);
    const auto author = requiredString(
        root, "author", "", 256, result.issues);
    const auto license = requiredString(
        root, "license", "", 128, result.issues);
    const auto minimumVersion = requiredString(
        root, "min_postale_version", "", 64, result.issues);
    const auto type = requiredString(root, "type", "", 64, result.issues);
    const auto description = requiredString(
        root, "description", "", 4096, result.issues);
    const auto createdAt = requiredString(
        root, "created_at", "", 128, result.issues);
    const auto declaredSize = requiredUnsigned(
        root, "declared_size_bytes", "", result.issues);

    if (packId) {
        manifest.packId = *packId;
        if (!isIdentifier(*packId)) {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidIdentifier,
                "pack_id",
                "identificatore non valido");
        }
    }
    if (name) {
        manifest.name = *name;
    }
    if (version) {
        manifest.version = *version;
        if (!isSemanticVersion(*version)) {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidVersion,
                "version",
                "versione semantica non valida");
        }
    }
    if (author) {
        manifest.author = *author;
    }
    if (license) {
        manifest.license = *license;
    }
    if (minimumVersion) {
        manifest.minimumPostaleVersion = *minimumVersion;
        if (!isSemanticVersion(*minimumVersion)) {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidVersion,
                "min_postale_version",
                "versione semantica non valida");
        }
    }
    if (description) {
        manifest.description = *description;
    }
    if (createdAt) {
        manifest.createdAt = *createdAt;
    }
    if (declaredSize) {
        manifest.declaredSizeBytes = *declaredSize;
    }

    const Json* maximumVersion = requiredField(
        root, "max_postale_version", "", result.issues);
    if (maximumVersion != nullptr && !maximumVersion->is_null()) {
        if (!maximumVersion->is_string()) {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidType,
                "max_postale_version",
                "deve essere stringa o null");
        } else {
            const std::string parsed = maximumVersion->get<std::string>();
            if (!isSemanticVersion(parsed)) {
                addIssue(
                    result.issues,
                    ManifestIssueCode::InvalidVersion,
                    "max_postale_version",
                    "versione semantica non valida");
            } else {
                manifest.maximumPostaleVersion = parsed;
            }
        }
    }

    if (type) {
        if (*type == "theme_pack") {
            manifest.type = PackType::Theme;
        } else if (*type == "stationery_pack") {
            manifest.type = PackType::Stationery;
        } else if (*type == "mixed_pack") {
            manifest.type = PackType::Mixed;
        } else {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidPackType,
                "type",
                "tipo pacchetto non ammesso");
        }
    }

    const Json* permissions = requiredField(
        root, "permissions", "", result.issues);
    if (permissions != nullptr) {
        if (!permissions->is_object()) {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidType,
                "permissions",
                "deve essere un oggetto");
        } else {
            static const std::unordered_set<std::string_view> permissionFields{
                "contains_themes",
                "contains_sounds",
                "contains_postmen",
                "contains_remote_resources",
                "contains_executable_code",
            };
            rejectUnknownFields(
                *permissions,
                permissionFields,
                "permissions.",
                result.issues);
            const auto themes = requiredBoolean(
                *permissions,
                "contains_themes",
                "permissions.",
                result.issues);
            const auto sounds = requiredBoolean(
                *permissions,
                "contains_sounds",
                "permissions.",
                result.issues);
            const auto postmen = requiredBoolean(
                *permissions,
                "contains_postmen",
                "permissions.",
                result.issues);
            const auto remote = requiredBoolean(
                *permissions,
                "contains_remote_resources",
                "permissions.",
                result.issues);
            const auto executable = requiredBoolean(
                *permissions,
                "contains_executable_code",
                "permissions.",
                result.issues);
            if (themes) {
                manifest.permissions.containsThemes = *themes;
            }
            if (sounds) {
                manifest.permissions.containsSounds = *sounds;
            }
            if (postmen) {
                manifest.permissions.containsPostmen = *postmen;
            }
            if (remote) {
                manifest.permissions.containsRemoteResources = *remote;
            }
            if (executable) {
                manifest.permissions.containsExecutableCode = *executable;
            }
        }
    }

    const Json* assets = requiredField(root, "assets", "", result.issues);
    if (assets != nullptr) {
        if (!assets->is_array() || assets->empty()) {
            addIssue(
                result.issues,
                ManifestIssueCode::InvalidType,
                "assets",
                "deve essere un array non vuoto");
        } else {
            static const std::unordered_set<std::string_view> assetFields{
                "path", "size_bytes", "sha256", "media_type"};
            std::unordered_set<std::string> paths;
            for (std::size_t index = 0; index < assets->size(); ++index) {
                const Json& asset = (*assets)[index];
                const std::string prefix =
                    "assets[" + std::to_string(index) + "].";
                if (!asset.is_object()) {
                    addIssue(
                        result.issues,
                        ManifestIssueCode::InvalidAsset,
                        prefix,
                        "asset deve essere un oggetto");
                    continue;
                }
                rejectUnknownFields(
                    asset, assetFields, prefix, result.issues);
                const auto path = requiredString(
                    asset, "path", prefix, 512, result.issues);
                const auto size = requiredUnsigned(
                    asset, "size_bytes", prefix, result.issues);
                const auto hash = requiredString(
                    asset, "sha256", prefix, 64, result.issues);
                const auto mediaType = requiredString(
                    asset, "media_type", prefix, 128, result.issues);
                if (!path || !size || !hash || !mediaType) {
                    continue;
                }
                if (!paths.insert(*path).second) {
                    addIssue(
                        result.issues,
                        ManifestIssueCode::DuplicateAsset,
                        prefix + "path",
                        "percorso asset duplicato");
                }
                if (!PackCrypto::isSha256(*hash)) {
                    addIssue(
                        result.issues,
                        ManifestIssueCode::InvalidAsset,
                        prefix + "sha256",
                        "SHA-256 non valido");
                }
                manifest.assets.push_back({
                    .path = *path,
                    .sizeBytes = *size,
                    .sha256 = *hash,
                    .mediaType = *mediaType,
                });
            }
        }
    }

    if (result.issues.empty()) {
        result.manifest = std::move(manifest);
    }
    return result;
}

bool PackManifestParser::isIdentifier(const std::string_view value) noexcept
{
    return !value.empty() && value.size() <= 128
        && std::ranges::all_of(value, [](const char character) {
               return (character >= 'a' && character <= 'z')
                   || (character >= '0' && character <= '9')
                   || character == '.'
                   || character == '-'
                   || character == '_';
           });
}

bool PackManifestParser::isSemanticVersion(
    const std::string_view value) noexcept
{
    if (value.empty() || value.size() > 64) {
        return false;
    }

    const auto suffixStart = value.find_first_of("-+");
    const std::string_view core = value.substr(0, suffixStart);
    const auto firstDot = core.find('.');
    const auto secondDot = firstDot == std::string_view::npos
        ? std::string_view::npos
        : core.find('.', firstDot + 1);
    if (firstDot == std::string_view::npos
        || secondDot == std::string_view::npos
        || core.find('.', secondDot + 1) != std::string_view::npos) {
        return false;
    }
    const std::array<std::string_view, 3> parts{
        core.substr(0, firstDot),
        core.substr(firstDot + 1, secondDot - firstDot - 1),
        core.substr(secondDot + 1),
    };
    if (!std::ranges::all_of(parts, validVersionPart)) {
        return false;
    }

    if (suffixStart != std::string_view::npos) {
        const std::string_view suffix = value.substr(suffixStart + 1);
        return validVersionSuffix(suffix);
    }
    return true;
}

std::string_view toString(const PackType type) noexcept
{
    switch (type) {
    case PackType::Theme:
        return "theme_pack";
    case PackType::Stationery:
        return "stationery_pack";
    case PackType::Mixed:
        return "mixed_pack";
    }
    return "mixed_pack";
}

} // namespace postale::packs

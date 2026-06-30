#include "packs/PackValidator.h"

#include "packs/PackCrypto.h"

#include <archive.h>
#include <archive_entry.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace postale::packs {
namespace {

using ArchiveHandle = std::unique_ptr<archive, decltype(&archive_read_free)>;

struct ScannedAsset {
    PackAsset asset;
    std::string textContent;
};

void addIssue(
    PackValidationResult& result,
    const PackValidationCode code,
    std::string path,
    std::string message)
{
    result.issues.push_back({
        .code = code,
        .path = std::move(path),
        .message = std::move(message),
    });
}

std::string lowercase(std::string value)
{
    std::ranges::transform(value, value.begin(), [](const unsigned char value) {
        return static_cast<char>(std::tolower(value));
    });
    return value;
}

std::string extensionOf(const std::string_view path)
{
    const auto slash = path.find_last_of('/');
    const auto dot = path.find_last_of('.');
    if (dot == std::string_view::npos
        || (slash != std::string_view::npos && dot < slash)) {
        return {};
    }
    return lowercase(std::string{path.substr(dot)});
}

bool startsWithDirectory(
    const std::string_view path,
    const std::string_view directory)
{
    return path.size() > directory.size()
        && path.starts_with(directory)
        && path[directory.size()] == '/';
}

std::optional<std::string> expectedMediaType(const std::string_view path)
{
    const std::string extension = extensionOf(path);
    if (path == "LICENSE") {
        return "text/plain";
    }
    if (path == "preview.png") {
        return "image/png";
    }

    const bool theme = startsWithDirectory(path, "themes");
    const bool stationery = startsWithDirectory(path, "stationery");
    const bool postman = startsWithDirectory(path, "postmen");
    const bool signature = startsWithDirectory(path, "signatures");
    const bool imageOnly =
        startsWithDirectory(path, "stickers")
        || startsWithDirectory(path, "seals")
        || startsWithDirectory(path, "stamps");
    const bool sound = startsWithDirectory(path, "sounds");

    if (sound) {
        if (extension == ".ogg") {
            return "audio/ogg";
        }
        if (extension == ".wav") {
            return "audio/wav";
        }
        return std::nullopt;
    }
    if ((theme || stationery || postman) && extension == ".json") {
        return "application/json";
    }
    if ((stationery || signature) && extension == ".html") {
        return "text/html";
    }
    if ((stationery || signature || theme) && extension == ".css") {
        return "text/css";
    }
    if (theme || stationery || postman || signature || imageOnly) {
        if (extension == ".png") {
            return "image/png";
        }
        if (extension == ".jpg" || extension == ".jpeg") {
            return "image/jpeg";
        }
        if (extension == ".webp") {
            return "image/webp";
        }
    }
    return std::nullopt;
}

bool isTextMediaType(const std::string_view mediaType)
{
    return mediaType == "application/json"
        || mediaType == "text/html"
        || mediaType == "text/css";
}

bool containsForbiddenText(const std::string_view content)
{
    const std::string lowered = lowercase(std::string{content});
    static constexpr std::string_view forbidden[]{
        "http://",
        "https://",
        "<script",
        "<iframe",
        "<object",
        "<embed",
        "<form",
        "javascript:",
        "data:",
        "onload=",
        "onclick=",
        "onerror=",
        "@import",
        "url(http",
        "url(//",
        "src=\"//",
        "src='//",
        "href=\"//",
        "href='//",
        "meta http-equiv=\"refresh",
        "meta http-equiv='refresh",
    };
    if (std::ranges::any_of(forbidden, [&](const std::string_view token) {
        return lowered.find(token) != std::string::npos;
    })) {
        return true;
    }

    std::size_t position = 0;
    while ((position = lowered.find(" on", position))
           != std::string::npos) {
        position += 3;
        const auto nameStart = position;
        while (position < lowered.size()
               && lowered[position] >= 'a'
               && lowered[position] <= 'z') {
            ++position;
        }
        if (position > nameStart) {
            while (position < lowered.size()
                   && std::isspace(
                          static_cast<unsigned char>(lowered[position]))
                       != 0) {
                ++position;
            }
            if (position < lowered.size() && lowered[position] == '=') {
                return true;
            }
        }
    }
    return false;
}

std::optional<std::array<std::uint64_t, 3>> versionParts(
    const std::string_view version)
{
    if (!PackManifestParser::isSemanticVersion(version)) {
        return std::nullopt;
    }
    const auto suffix = version.find_first_of("-+");
    const std::string_view core = version.substr(0, suffix);
    std::array<std::uint64_t, 3> parts{};
    std::size_t start = 0;
    for (std::size_t index = 0; index < parts.size(); ++index) {
        const auto separator = core.find('.', start);
        const auto end = separator == std::string_view::npos
            ? core.size()
            : separator;
        const auto parsed = std::from_chars(
            core.data() + start,
            core.data() + end,
            parts[index]);
        if (parsed.ec != std::errc{}) {
            return std::nullopt;
        }
        start = end + 1;
    }
    return parts;
}

int compareVersions(
    const std::string_view left,
    const std::string_view right)
{
    const auto leftParts = versionParts(left);
    const auto rightParts = versionParts(right);
    if (!leftParts || !rightParts) {
        return 0;
    }
    if (*leftParts < *rightParts) {
        return -1;
    }
    if (*leftParts > *rightParts) {
        return 1;
    }
    return 0;
}

bool permissionsMatchAssets(const PackManifest& manifest)
{
    const auto hasDirectory = [&](const std::string_view directory) {
        return std::ranges::any_of(
            manifest.assets,
            [&](const PackAsset& asset) {
                return startsWithDirectory(asset.path, directory);
            });
    };
    return manifest.permissions.containsThemes == hasDirectory("themes")
        && manifest.permissions.containsSounds == hasDirectory("sounds")
        && manifest.permissions.containsPostmen == hasDirectory("postmen");
}

} // namespace

PackInstallPlan::PackInstallPlan(
    std::filesystem::path archivePath,
    std::string archiveSha256,
    PackManifest manifest,
    PackPreview preview)
    : archivePath_{std::move(archivePath)}
    , archiveSha256_{std::move(archiveSha256)}
    , manifest_{std::move(manifest)}
    , preview_{std::move(preview)}
{
}

const std::filesystem::path& PackInstallPlan::archivePath() const noexcept
{
    return archivePath_;
}

const std::string& PackInstallPlan::archiveSha256() const noexcept
{
    return archiveSha256_;
}

const PackManifest& PackInstallPlan::manifest() const noexcept
{
    return manifest_;
}

const PackPreview& PackInstallPlan::preview() const noexcept
{
    return preview_;
}

PackValidator::PackValidator(std::string currentPostaleVersion)
    : currentPostaleVersion_{std::move(currentPostaleVersion)}
{
}

PackValidationResult PackValidator::validate(
    const std::filesystem::path& archivePath) const
{
    PackValidationResult result;
    if (lowercase(archivePath.extension().string()) != ".postalepack") {
        addIssue(
            result,
            PackValidationCode::InvalidExtension,
            archivePath.string(),
            "estensione .postalepack obbligatoria");
        return result;
    }

    std::error_code filesystemError;
    const auto archiveStatus =
        std::filesystem::symlink_status(archivePath, filesystemError);
    if (filesystemError || std::filesystem::is_symlink(archiveStatus)
        || !std::filesystem::is_regular_file(archiveStatus)) {
        addIssue(
            result,
            PackValidationCode::ArchiveUnavailable,
            archivePath.string(),
            "archivio deve essere un file regolare non simbolico");
        return result;
    }
    const auto archiveSize =
        std::filesystem::file_size(archivePath, filesystemError);
    if (filesystemError) {
        addIssue(
            result,
            PackValidationCode::ArchiveUnavailable,
            archivePath.string(),
            "archivio non leggibile");
        return result;
    }
    if (archiveSize > maximumArchiveBytes) {
        addIssue(
            result,
            PackValidationCode::ArchiveTooLarge,
            archivePath.string(),
            "archivio oltre il limite compresso");
        return result;
    }

    const auto archiveHash = PackCrypto::sha256File(archivePath);
    if (!archiveHash) {
        addIssue(
            result,
            PackValidationCode::ArchiveUnavailable,
            archivePath.string(),
            "impossibile calcolare SHA-256 archivio");
        return result;
    }

    ArchiveHandle reader{archive_read_new(), &archive_read_free};
    if (!reader
        || archive_read_support_filter_none(reader.get()) != ARCHIVE_OK
        || archive_read_support_format_zip(reader.get()) != ARCHIVE_OK
        || archive_read_open_filename(
               reader.get(),
               archivePath.c_str(),
               64 * 1024)
            != ARCHIVE_OK) {
        addIssue(
            result,
            PackValidationCode::ArchiveUnavailable,
            archivePath.string(),
            "formato ZIP non valido");
        return result;
    }

    std::unordered_map<std::string, ScannedAsset> scannedAssets;
    std::unordered_set<std::string> caseInsensitivePaths;
    std::string manifestJson;
    std::uint64_t totalBytes = 0;
    std::size_t entryCount = 0;
    archive_entry* entry = nullptr;

    int headerStatus = ARCHIVE_OK;
    while ((headerStatus = archive_read_next_header(reader.get(), &entry))
           == ARCHIVE_OK) {
        ++entryCount;
        if (entryCount > maximumEntries) {
            addIssue(
                result,
                PackValidationCode::TooManyEntries,
                {},
                "troppi elementi nell'archivio");
            break;
        }

        const char* rawPath = archive_entry_pathname_utf8(entry);
        if (rawPath == nullptr) {
            rawPath = archive_entry_pathname(entry);
        }
        std::string path = rawPath == nullptr
            ? std::string{}
            : std::string{rawPath};
        const auto fileType = archive_entry_filetype(entry);
        if (fileType == AE_IFDIR && path.ends_with('/')) {
            path.pop_back();
        }
        if (!isSafeRelativePath(path)) {
            addIssue(
                result,
                PackValidationCode::UnsafePath,
                path,
                "percorso non sicuro");
            static_cast<void>(archive_read_data_skip(reader.get()));
            continue;
        }
        if (!caseInsensitivePaths.insert(lowercase(path)).second) {
            addIssue(
                result,
                PackValidationCode::DuplicatePath,
                path,
                "percorso duplicato o collisione maiuscole/minuscole");
            static_cast<void>(archive_read_data_skip(reader.get()));
            continue;
        }

        if (fileType == AE_IFDIR) {
            static_cast<void>(archive_read_data_skip(reader.get()));
            continue;
        }
        if (fileType != AE_IFREG
            || archive_entry_symlink(entry) != nullptr
            || archive_entry_hardlink(entry) != nullptr) {
            addIssue(
                result,
                PackValidationCode::UnsafeEntryType,
                path,
                "sono ammessi solo file regolari e directory");
            static_cast<void>(archive_read_data_skip(reader.get()));
            continue;
        }
        if ((archive_entry_perm(entry) & 0111) != 0) {
            addIssue(
                result,
                PackValidationCode::ExecutableContent,
                path,
                "bit eseguibile vietato");
        }

        const auto declaredEntrySize = archive_entry_size(entry);
        if (declaredEntrySize < 0
            || static_cast<std::uint64_t>(declaredEntrySize)
                > maximumAssetBytes) {
            addIssue(
                result,
                PackValidationCode::AssetTooLarge,
                path,
                "asset oltre il limite");
            static_cast<void>(archive_read_data_skip(reader.get()));
            continue;
        }

        std::string content;
        content.reserve(static_cast<std::size_t>(declaredEntrySize));
        std::array<char, 64 * 1024> buffer{};
        bool readFailed = false;
        while (true) {
            const auto count = archive_read_data(
                reader.get(),
                buffer.data(),
                buffer.size());
            if (count == 0) {
                break;
            }
            if (count < 0) {
                readFailed = true;
                break;
            }
            if (content.size() + static_cast<std::size_t>(count)
                > maximumAssetBytes) {
                readFailed = true;
                break;
            }
            content.append(buffer.data(), static_cast<std::size_t>(count));
        }
        if (readFailed) {
            addIssue(
                result,
                PackValidationCode::AssetTooLarge,
                path,
                "lettura asset fallita o limite superato");
            continue;
        }

        totalBytes += content.size();
        if (totalBytes > maximumInstalledBytes) {
            addIssue(
                result,
                PackValidationCode::TotalSizeExceeded,
                path,
                "dimensione installata oltre il limite");
            break;
        }
        if (path == "manifest.json") {
            if (!manifestJson.empty()
                || content.size() > PackManifestParser::maximumManifestBytes) {
                addIssue(
                    result,
                    PackValidationCode::ManifestInvalid,
                    path,
                    "manifest duplicato o troppo grande");
            } else {
                manifestJson = std::move(content);
            }
            continue;
        }

        const auto mediaType = expectedMediaType(path);
        if (!mediaType) {
            addIssue(
                result,
                PackValidationCode::UnsupportedAsset,
                path,
                "tipo asset o directory non ammessi");
            continue;
        }
        const auto hash = PackCrypto::sha256(content);
        if (!hash) {
            addIssue(
                result,
                PackValidationCode::ArchiveUnavailable,
                path,
                "calcolo SHA-256 fallito");
            continue;
        }
        ScannedAsset scanned{
            .asset = {
                .path = path,
                .sizeBytes = content.size(),
                .sha256 = *hash,
                .mediaType = *mediaType,
            },
            .textContent = {},
        };
        if (isTextMediaType(*mediaType)) {
            scanned.textContent = std::move(content);
        }
        scannedAssets.emplace(path, std::move(scanned));
    }
    if (headerStatus != ARCHIVE_EOF) {
        addIssue(
            result,
            PackValidationCode::ArchiveUnavailable,
            archivePath.string(),
            "archivio troncato o non leggibile");
    }

    if (!result.issues.empty()) {
        return result;
    }
    if (manifestJson.empty()) {
        addIssue(
            result,
            PackValidationCode::ManifestMissing,
            "manifest.json",
            "manifest obbligatorio");
        return result;
    }

    const auto parsedManifest = PackManifestParser::parse(manifestJson);
    if (!parsedManifest.ok()) {
        for (const auto& issue : parsedManifest.issues) {
            addIssue(
                result,
                PackValidationCode::ManifestInvalid,
                issue.field,
                issue.message);
        }
        return result;
    }
    PackManifest manifest = *parsedManifest.manifest;

    if (manifest.permissions.containsExecutableCode
        || manifest.permissions.containsRemoteResources) {
        addIssue(
            result,
            PackValidationCode::PermissionDenied,
            "permissions",
            "codice eseguibile e risorse remote devono essere false");
    }
    if (!permissionsMatchAssets(manifest)) {
        addIssue(
            result,
            PackValidationCode::PermissionDenied,
            "permissions",
            "permessi dichiarati non coerenti con gli asset");
    }
    if (compareVersions(
            currentPostaleVersion_,
            manifest.minimumPostaleVersion)
        < 0
        || (manifest.maximumPostaleVersion
            && compareVersions(
                   currentPostaleVersion_,
                   *manifest.maximumPostaleVersion)
                > 0)) {
        addIssue(
            result,
            PackValidationCode::CompatibilityMismatch,
            "version",
            "versione Postale non compatibile");
    }
    if (!PackManifestParser::isSemanticVersion(currentPostaleVersion_)
        || (manifest.maximumPostaleVersion
            && compareVersions(
                   manifest.minimumPostaleVersion,
                   *manifest.maximumPostaleVersion)
                > 0)) {
        addIssue(
            result,
            PackValidationCode::CompatibilityMismatch,
            "version",
            "intervallo versioni non valido");
    }

    const bool hasThemes = std::ranges::any_of(
        manifest.assets,
        [](const PackAsset& asset) {
            return startsWithDirectory(asset.path, "themes");
        });
    const bool hasStationery = std::ranges::any_of(
        manifest.assets,
        [](const PackAsset& asset) {
            return startsWithDirectory(asset.path, "stationery");
        });
    if ((manifest.type == PackType::Theme && !hasThemes)
        || (manifest.type == PackType::Stationery && !hasStationery)) {
        addIssue(
            result,
            PackValidationCode::ManifestInvalid,
            "type",
            "tipo pacchetto non coerente con gli asset");
    }

    std::uint64_t declaredTotal = 0;
    bool hasLicense = false;
    for (const auto& asset : manifest.assets) {
        declaredTotal += asset.sizeBytes;
        if (declaredTotal > maximumInstalledBytes) {
            addIssue(
                result,
                PackValidationCode::TotalSizeExceeded,
                asset.path,
                "dimensione dichiarata oltre il limite");
            break;
        }
        if (asset.path == "LICENSE") {
            hasLicense = true;
            if (asset.sizeBytes == 0) {
                addIssue(
                    result,
                    PackValidationCode::LicenseMissing,
                    "LICENSE",
                    "file di licenza vuoto");
            }
        }
        const auto scanned = scannedAssets.find(asset.path);
        if (scanned == scannedAssets.end()) {
            addIssue(
                result,
                PackValidationCode::AssetMissing,
                asset.path,
                "asset dichiarato mancante");
            continue;
        }
        if (asset.sizeBytes != scanned->second.asset.sizeBytes) {
            addIssue(
                result,
                PackValidationCode::SizeMismatch,
                asset.path,
                "dimensione non corrispondente");
        }
        if (asset.sha256 != scanned->second.asset.sha256) {
            addIssue(
                result,
                PackValidationCode::HashMismatch,
                asset.path,
                "SHA-256 non corrispondente");
        }
        if (asset.mediaType != scanned->second.asset.mediaType) {
            addIssue(
                result,
                PackValidationCode::MediaTypeMismatch,
                asset.path,
                "media type non corrispondente");
        }
        if (!scanned->second.textContent.empty()
            && containsForbiddenText(scanned->second.textContent)) {
            addIssue(
                result,
                PackValidationCode::RemoteResource,
                asset.path,
                "script o risorsa remota rilevati");
        }
    }
    for (const auto& [path, scanned] : scannedAssets) {
        static_cast<void>(scanned);
        const bool declared = std::ranges::any_of(
            manifest.assets,
            [&](const PackAsset& asset) { return asset.path == path; });
        if (!declared) {
            addIssue(
                result,
                PackValidationCode::AssetUndeclared,
                path,
                "asset non dichiarato nel manifest");
        }
    }
    if (!hasLicense) {
        addIssue(
            result,
            PackValidationCode::LicenseMissing,
            "LICENSE",
            "file di licenza obbligatorio");
    }
    if (manifest.declaredSizeBytes != declaredTotal
        || manifest.declaredSizeBytes + manifestJson.size() != totalBytes) {
        addIssue(
            result,
            PackValidationCode::DeclaredSizeMismatch,
            "declared_size_bytes",
            "dimensione totale dichiarata non corrispondente");
    }

    if (result.issues.empty()) {
        const auto preview = makePreview(manifest);
        result.installPlan = PackInstallPlan{
            archivePath,
            *archiveHash,
            std::move(manifest),
            preview};
    }
    return result;
}

bool PackValidator::isSafeRelativePath(const std::string_view path) noexcept
{
    if (path.empty() || path.size() > 512
        || path.front() == '/' || path.back() == '/'
        || path.find('\\') != std::string_view::npos
        || path.find("//") != std::string_view::npos) {
        return false;
    }

    std::size_t start = 0;
    while (start < path.size()) {
        const auto separator = path.find('/', start);
        const auto end = separator == std::string_view::npos
            ? path.size()
            : separator;
        const std::string_view component = path.substr(start, end - start);
        if (component.empty() || component == "." || component == ".."
            || component.front() == '.') {
            return false;
        }
        for (const char character : component) {
            const bool allowed =
                (character >= 'a' && character <= 'z')
                || (character >= 'A' && character <= 'Z')
                || (character >= '0' && character <= '9')
                || character == '.'
                || character == '-'
                || character == '_';
            if (!allowed) {
                return false;
            }
        }
        if (separator == std::string_view::npos) {
            break;
        }
        start = separator + 1;
    }
    return true;
}

} // namespace postale::packs

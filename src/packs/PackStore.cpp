#include "packs/PackStore.h"

#include "packs/PackCrypto.h"
#include "packs/PackManifest.h"
#include "platform/AppPaths.h"

#include <archive.h>
#include <archive_entry.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace postale::packs {
namespace {

using ArchiveHandle = std::unique_ptr<archive, decltype(&archive_read_free)>;

class TemporaryDirectory {
public:
    explicit TemporaryDirectory(std::filesystem::path path)
        : path_{std::move(path)}
    {
    }

    ~TemporaryDirectory()
    {
        if (!released_) {
            std::error_code ignored;
            std::filesystem::remove_all(path_, ignored);
        }
    }

    void release() noexcept { released_ = true; }

private:
    std::filesystem::path path_;
    bool released_{false};
};

std::string randomSuffix()
{
    std::random_device source;
    std::uniform_int_distribution<unsigned int> distribution;
    const auto first = distribution(source);
    const auto second = distribution(source);
    return std::to_string(first) + "-" + std::to_string(second);
}

bool isSymlink(const std::filesystem::path& path)
{
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    return !error && std::filesystem::is_symlink(status);
}

bool hasSymlinkComponent(const std::filesystem::path& path)
{
    std::filesystem::path current;
    for (const auto& component : path.lexically_normal()) {
        current /= component;
        std::error_code error;
        if (std::filesystem::exists(current, error)
            && !error
            && std::filesystem::is_symlink(
                std::filesystem::symlink_status(current, error))) {
            return true;
        }
    }
    return false;
}

bool directoryIsAllowed(
    const std::string_view directory,
    const PackManifest& manifest)
{
    const std::string prefix = std::string{directory} + '/';
    return std::ranges::any_of(
        manifest.assets,
        [&](const PackAsset& asset) { return asset.path.starts_with(prefix); });
}

PackStoreResult failure(
    const PackStoreCode code,
    std::string message)
{
    return {
        .code = code,
        .installedPath = {},
        .message = std::move(message),
    };
}

} // namespace

PackStore::PackStore(std::filesystem::path userPackRoot)
    : root_{std::move(userPackRoot)}
{
}

PackStore PackStore::forCurrentUser()
{
    return PackStore{platform::AppPaths::packDirectory()};
}

const std::filesystem::path& PackStore::root() const noexcept
{
    return root_;
}

PackStoreResult PackStore::install(const PackInstallPlan& plan) const
{
    std::string rootError;
    if (!prepareRoot(rootError)) {
        return failure(PackStoreCode::UnsafeStoreRoot, std::move(rootError));
    }

    const auto initialHash = PackCrypto::sha256File(plan.archivePath());
    if (!initialHash || *initialHash != plan.archiveSha256()) {
        return failure(
            PackStoreCode::ArchiveChanged,
            "archivio cambiato dopo la validazione");
    }

    const auto& manifest = plan.manifest();
    if (!PackManifestParser::isIdentifier(manifest.packId)
        || !PackManifestParser::isSemanticVersion(manifest.version)) {
        return failure(PackStoreCode::InvalidPlan, "piano non valido");
    }

    const auto packDirectory = root_ / manifest.packId;
    const auto destination = packDirectory / manifest.version;
    if (isSymlink(packDirectory) || isSymlink(destination)) {
        return failure(
            PackStoreCode::UnsafeStoreRoot,
            "componente store è un link simbolico");
    }
    std::error_code filesystemError;
    if (std::filesystem::exists(destination, filesystemError)) {
        return failure(
            PackStoreCode::AlreadyInstalled,
            "versione pacchetto già installata");
    }

    const auto temporary =
        root_ / (".install-" + manifest.packId + "-" + randomSuffix());
    if (!std::filesystem::create_directory(temporary, filesystemError)
        || filesystemError) {
        return failure(
            PackStoreCode::ExtractionFailed,
            "impossibile creare directory temporanea");
    }
    std::filesystem::permissions(
        temporary,
        std::filesystem::perms::owner_all,
        std::filesystem::perm_options::replace,
        filesystemError);
    TemporaryDirectory cleanup{temporary};

    std::unordered_map<std::string, const PackAsset*> expected;
    expected.reserve(manifest.assets.size());
    for (const auto& asset : manifest.assets) {
        expected.emplace(asset.path, &asset);
    }

    ArchiveHandle reader{archive_read_new(), &archive_read_free};
    if (!reader
        || archive_read_support_filter_none(reader.get()) != ARCHIVE_OK
        || archive_read_support_format_zip(reader.get()) != ARCHIVE_OK
        || archive_read_open_filename(
               reader.get(),
               plan.archivePath().c_str(),
               64 * 1024)
            != ARCHIVE_OK) {
        return failure(
            PackStoreCode::ExtractionFailed,
            "impossibile riaprire archivio");
    }

    std::unordered_set<std::string> extracted;
    archive_entry* entry = nullptr;
    int headerStatus = ARCHIVE_OK;
    while ((headerStatus = archive_read_next_header(reader.get(), &entry))
           == ARCHIVE_OK) {
        const char* rawPath = archive_entry_pathname_utf8(entry);
        if (rawPath == nullptr) {
            rawPath = archive_entry_pathname(entry);
        }
        std::string path =
            rawPath == nullptr ? std::string{} : std::string{rawPath};
        const auto fileType = archive_entry_filetype(entry);
        if (fileType == AE_IFDIR && path.ends_with('/')) {
            path.pop_back();
        }
        if (!PackValidator::isSafeRelativePath(path)
            || archive_entry_symlink(entry) != nullptr
            || archive_entry_hardlink(entry) != nullptr) {
            return failure(
                PackStoreCode::ExtractionFailed,
                "entry non sicura durante estrazione");
        }

        const auto outputPath = temporary / path;
        if (fileType == AE_IFDIR) {
            if (!directoryIsAllowed(path, manifest)) {
                return failure(
                    PackStoreCode::ExtractionFailed,
                    "directory non dichiarata");
            }
            std::filesystem::create_directories(outputPath, filesystemError);
            if (filesystemError) {
                return failure(
                    PackStoreCode::ExtractionFailed,
                    "creazione directory fallita");
            }
            continue;
        }
        if (fileType != AE_IFREG || (archive_entry_perm(entry) & 0111) != 0
            || (path != "manifest.json" && !expected.contains(path))
            || !extracted.insert(path).second) {
            return failure(
                PackStoreCode::ExtractionFailed,
                "file non dichiarato, duplicato o eseguibile");
        }

        std::filesystem::create_directories(
            outputPath.parent_path(),
            filesystemError);
        if (filesystemError || isSymlink(outputPath.parent_path())) {
            return failure(
                PackStoreCode::ExtractionFailed,
                "directory destinazione non sicura");
        }
        std::ofstream output{
            outputPath,
            std::ios::binary | std::ios::trunc};
        if (!output) {
            return failure(
                PackStoreCode::ExtractionFailed,
                "creazione file fallita");
        }

        std::array<char, 64 * 1024> buffer{};
        std::uint64_t written = 0;
        while (true) {
            const auto count = archive_read_data(
                reader.get(),
                buffer.data(),
                buffer.size());
            if (count == 0) {
                break;
            }
            if (count < 0) {
                return failure(
                    PackStoreCode::ExtractionFailed,
                    "lettura archivio fallita");
            }
            written += static_cast<std::uint64_t>(count);
            if (written > PackValidator::maximumAssetBytes) {
                return failure(
                    PackStoreCode::ExtractionFailed,
                    "asset oltre il limite durante estrazione");
            }
            output.write(buffer.data(), count);
            if (!output) {
                return failure(
                    PackStoreCode::ExtractionFailed,
                    "scrittura asset fallita");
            }
        }
        output.close();

        if (path != "manifest.json") {
            const PackAsset& asset = *expected.at(path);
            const auto hash = PackCrypto::sha256File(outputPath);
            if (written != asset.sizeBytes || !hash || *hash != asset.sha256) {
                return failure(
                    PackStoreCode::VerificationFailed,
                    "asset estratto non corrisponde al manifest");
            }
        }
        std::filesystem::permissions(
            outputPath,
            std::filesystem::perms::owner_read
                | std::filesystem::perms::owner_write,
            std::filesystem::perm_options::replace,
            filesystemError);
        if (filesystemError) {
            return failure(
                PackStoreCode::ExtractionFailed,
                "impossibile restringere permessi file");
        }
    }
    if (headerStatus != ARCHIVE_EOF
        || extracted.size() != manifest.assets.size() + 1) {
        return failure(
            PackStoreCode::ExtractionFailed,
            "archivio incompleto durante estrazione");
    }

    const auto finalHash = PackCrypto::sha256File(plan.archivePath());
    if (!finalHash || *finalHash != plan.archiveSha256()) {
        return failure(
            PackStoreCode::ArchiveChanged,
            "archivio cambiato durante installazione");
    }

    {
        std::ofstream marker{
            temporary / ".postale-installed",
            std::ios::binary | std::ios::trunc};
        marker << plan.archiveSha256() << '\n';
        if (!marker) {
            return failure(
                PackStoreCode::ExtractionFailed,
                "scrittura marker installazione fallita");
        }
    }

    std::filesystem::create_directories(packDirectory, filesystemError);
    if (filesystemError || isSymlink(packDirectory)) {
        return failure(
            PackStoreCode::AtomicInstallFailed,
            "directory pacchetto non sicura");
    }
    std::filesystem::rename(temporary, destination, filesystemError);
    if (filesystemError) {
        return failure(
            PackStoreCode::AtomicInstallFailed,
            "commit atomico installazione fallito");
    }
    cleanup.release();
    return {
        .code = PackStoreCode::Success,
        .installedPath = destination,
        .message = {},
    };
}

PackStoreResult PackStore::remove(
    const std::string_view packId,
    const std::string_view version) const
{
    if (!PackManifestParser::isIdentifier(packId)
        || !PackManifestParser::isSemanticVersion(version)) {
        return failure(PackStoreCode::InvalidPlan, "identità non valida");
    }
    std::string rootError;
    if (!prepareRoot(rootError)) {
        return failure(PackStoreCode::UnsafeStoreRoot, std::move(rootError));
    }

    const auto packDirectory = root_ / packId;
    const auto destination = packDirectory / version;
    if (isSymlink(packDirectory) || isSymlink(destination)) {
        return failure(
            PackStoreCode::UnsafeStoreRoot,
            "rimozione rifiutata per link simbolico");
    }
    std::error_code error;
    if (!std::filesystem::exists(destination, error)) {
        return failure(PackStoreCode::NotFound, "pacchetto non installato");
    }
    const auto marker = destination / ".postale-installed";
    if (isSymlink(marker)
        || !std::filesystem::is_regular_file(marker, error)
        || error) {
        return failure(
            PackStoreCode::RemovalFailed,
            "rimozione rifiutata: marker installazione mancante");
    }
    std::filesystem::remove_all(destination, error);
    if (error) {
        return failure(PackStoreCode::RemovalFailed, "rimozione fallita");
    }
    if (std::filesystem::is_empty(packDirectory, error) && !error) {
        std::filesystem::remove(packDirectory, error);
    }
    return {
        .code = PackStoreCode::Success,
        .installedPath = destination,
        .message = {},
    };
}

bool PackStore::prepareRoot(std::string& error) const
{
    if (root_.empty() || root_ == root_.root_path()
        || hasSymlinkComponent(root_)) {
        error = "radice store vuota, di sistema o simbolica";
        return false;
    }
    std::error_code filesystemError;
    std::filesystem::create_directories(root_, filesystemError);
    if (filesystemError || isSymlink(root_)) {
        error = "impossibile preparare radice store";
        return false;
    }
    std::filesystem::permissions(
        root_,
        std::filesystem::perms::owner_all,
        std::filesystem::perm_options::replace,
        filesystemError);
    if (filesystemError) {
        error = "impossibile restringere permessi store";
        return false;
    }
    return true;
}

} // namespace postale::packs

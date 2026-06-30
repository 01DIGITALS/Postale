#include "packs/PackRegistry.h"

#include "packs/PackCrypto.h"
#include "platform/AppPaths.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <utility>

namespace postale::packs {
namespace {

bool isSymlink(const std::filesystem::path& path)
{
    std::error_code error;
    return std::filesystem::is_symlink(
        std::filesystem::symlink_status(path, error));
}

std::optional<std::string> readLimited(
    const std::filesystem::path& path,
    const std::uintmax_t limit)
{
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error || size > limit) {
        return std::nullopt;
    }
    std::ifstream input{path, std::ios::binary};
    if (!input) {
        return std::nullopt;
    }
    return std::string{
        std::istreambuf_iterator<char>{input},
        std::istreambuf_iterator<char>{}};
}

bool validateInstalledTree(
    const std::filesystem::path& root,
    const PackManifest& manifest,
    std::string& errorMessage)
{
    std::unordered_map<std::string, const PackAsset*> expected;
    for (const auto& asset : manifest.assets) {
        expected.emplace(asset.path, &asset);
    }

    std::error_code error;
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(root, error)) {
        if (error) {
            errorMessage = "lettura albero installato fallita";
            return false;
        }
        if (entry.is_symlink()) {
            errorMessage = "link simbolico rilevato nello store";
            return false;
        }
        if (entry.is_directory()) {
            continue;
        }
        if (!entry.is_regular_file()) {
            errorMessage = "entry non regolare nello store";
            return false;
        }

        const auto permissions = entry.status(error).permissions();
        const auto executableBits =
            std::filesystem::perms::owner_exec
            | std::filesystem::perms::group_exec
            | std::filesystem::perms::others_exec;
        if (error
            || (permissions & executableBits) != std::filesystem::perms::none) {
            errorMessage = "file eseguibile rilevato nello store";
            return false;
        }

        const std::string relative =
            std::filesystem::relative(entry.path(), root, error)
                .generic_string();
        if (error) {
            errorMessage = "percorso installato non risolvibile";
            return false;
        }
        if (relative == "manifest.json"
            || relative == ".postale-installed") {
            continue;
        }
        const auto expectedAsset = expected.find(relative);
        if (expectedAsset == expected.end()) {
            errorMessage = "asset installato non dichiarato: " + relative;
            return false;
        }
        const auto size = entry.file_size(error);
        const auto hash = PackCrypto::sha256File(entry.path());
        if (error || size != expectedAsset->second->sizeBytes
            || !hash || *hash != expectedAsset->second->sha256) {
            errorMessage = "asset installato alterato: " + relative;
            return false;
        }
        expected.erase(expectedAsset);
    }
    if (!expected.empty()) {
        errorMessage = "asset installato mancante";
        return false;
    }
    return true;
}

} // namespace

PackRegistry::PackRegistry(std::filesystem::path userPackRoot)
    : root_{std::move(userPackRoot)}
{
}

PackRegistry PackRegistry::forCurrentUser()
{
    return PackRegistry{platform::AppPaths::packDirectory()};
}

bool PackRegistry::refresh()
{
    packs_.clear();
    errors_.clear();

    std::error_code error;
    if (!std::filesystem::exists(root_, error)) {
        return !error;
    }
    if (error || isSymlink(root_) || !std::filesystem::is_directory(root_)) {
        errors_.push_back("radice registry non sicura");
        return false;
    }

    for (const auto& packEntry :
         std::filesystem::directory_iterator(root_, error)) {
        if (error) {
            errors_.push_back("lettura registry fallita");
            break;
        }
        if (!packEntry.is_directory() || packEntry.is_symlink()) {
            continue;
        }
        const std::string packId = packEntry.path().filename().string();
        if (!PackManifestParser::isIdentifier(packId)) {
            errors_.push_back("directory pack_id non valida: " + packId);
            continue;
        }

        for (const auto& versionEntry :
             std::filesystem::directory_iterator(packEntry.path(), error)) {
            if (error) {
                errors_.push_back("lettura versioni fallita: " + packId);
                break;
            }
            if (!versionEntry.is_directory() || versionEntry.is_symlink()) {
                continue;
            }
            const std::string version =
                versionEntry.path().filename().string();
            const auto marker = readLimited(
                versionEntry.path() / ".postale-installed",
                128);
            const auto manifestJson = readLimited(
                versionEntry.path() / "manifest.json",
                PackManifestParser::maximumManifestBytes);
            if (!marker || !manifestJson) {
                errors_.push_back(
                    "installazione incompleta: " + packId + "/" + version);
                continue;
            }
            std::string archiveHash = *marker;
            while (!archiveHash.empty()
                   && (archiveHash.back() == '\n'
                       || archiveHash.back() == '\r')) {
                archiveHash.pop_back();
            }
            const auto parsed = PackManifestParser::parse(*manifestJson);
            if (!PackCrypto::isSha256(archiveHash) || !parsed.ok()
                || parsed.manifest->packId != packId
                || parsed.manifest->version != version) {
                errors_.push_back(
                    "installazione incoerente: " + packId + "/" + version);
                continue;
            }
            std::string treeError;
            if (!validateInstalledTree(
                    versionEntry.path(),
                    *parsed.manifest,
                    treeError)) {
                errors_.push_back(
                    "installazione alterata: " + packId + "/" + version
                    + ": " + treeError);
                continue;
            }
            packs_.push_back({
                .manifest = *parsed.manifest,
                .preview = makePreview(*parsed.manifest),
                .installPath = versionEntry.path(),
                .sourceArchiveSha256 = std::move(archiveHash),
            });
        }
    }

    std::ranges::sort(
        packs_,
        [](const InstalledPack& left, const InstalledPack& right) {
            if (left.manifest.packId != right.manifest.packId) {
                return left.manifest.packId < right.manifest.packId;
            }
            return left.manifest.version < right.manifest.version;
        });
    return errors_.empty();
}

const std::vector<InstalledPack>& PackRegistry::packs() const noexcept
{
    return packs_;
}

std::vector<InstalledPack> PackRegistry::activePacks(
    const bool safeMode) const
{
    return safeMode ? std::vector<InstalledPack>{} : packs_;
}

const InstalledPack* PackRegistry::find(
    const std::string_view packId,
    const std::string_view version) const
{
    const auto iterator = std::ranges::find_if(
        packs_,
        [&](const InstalledPack& pack) {
            return pack.manifest.packId == packId
                && pack.manifest.version == version;
        });
    return iterator == packs_.end() ? nullptr : &*iterator;
}

const std::vector<std::string>& PackRegistry::errors() const noexcept
{
    return errors_;
}

} // namespace postale::packs

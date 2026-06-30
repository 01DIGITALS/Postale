#include "packs/PackCrypto.h"
#include "packs/PackRegistry.h"
#include "packs/PackStore.h"
#include "packs/PackValidator.h"

#include <archive.h>
#include <archive_entry.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using Json = nlohmann::json;

int failures = 0;

void expect(const bool condition, const std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

struct ArchiveItem {
    std::string path;
    std::string content;
    int permissions{0644};
    bool symlink{false};
};

struct AssetSource {
    std::string path;
    std::string content;
    std::string mediaType;
};

using ManifestModifier = std::function<void(Json&)>;

Json manifestFor(
    const std::vector<AssetSource>& assets,
    const ManifestModifier& modifier = {})
{
    Json assetArray = Json::array();
    std::uint64_t declaredSize = 0;
    bool containsThemes = false;
    bool containsSounds = false;
    bool containsPostmen = false;
    for (const auto& asset : assets) {
        const auto hash = postale::packs::PackCrypto::sha256(asset.content);
        assetArray.push_back({
            {"path", asset.path},
            {"size_bytes", asset.content.size()},
            {"sha256", hash.value_or("")},
            {"media_type", asset.mediaType},
        });
        declaredSize += asset.content.size();
        containsThemes = containsThemes || asset.path.starts_with("themes/");
        containsSounds = containsSounds || asset.path.starts_with("sounds/");
        containsPostmen = containsPostmen || asset.path.starts_with("postmen/");
    }

    Json manifest{
        {"schema_version", 1},
        {"pack_id", "classic_letters"},
        {"name", "Classic Letters"},
        {"version", "1.0.0"},
        {"author", "Postale Tests"},
        {"license", "CC-BY-SA-4.0"},
        {"min_postale_version", "0.1.0"},
        {"max_postale_version", nullptr},
        {"type", "theme_pack"},
        {"description", "Local test pack"},
        {"created_at", "2026-06-30T10:00:00+02:00"},
        {"declared_size_bytes", declaredSize},
        {"permissions",
         {
             {"contains_themes", containsThemes},
             {"contains_sounds", containsSounds},
             {"contains_postmen", containsPostmen},
             {"contains_remote_resources", false},
             {"contains_executable_code", false},
         }},
        {"assets", std::move(assetArray)},
    };
    if (modifier) {
        modifier(manifest);
    }
    return manifest;
}

bool writeArchive(
    const std::filesystem::path& path,
    const Json& manifest,
    const std::vector<AssetSource>& assets,
    const std::vector<ArchiveItem>& extraItems = {},
    const std::function<void(archive_entry*)>& manifestEntryModifier = {})
{
    using ArchiveWriter = std::unique_ptr<archive, decltype(&archive_write_free)>;
    ArchiveWriter writer{archive_write_new(), &archive_write_free};
    if (!writer
        || archive_write_set_format_zip(writer.get()) != ARCHIVE_OK
        || archive_write_open_filename(writer.get(), path.c_str()) != ARCHIVE_OK) {
        return false;
    }

    const auto addItem = [&](const ArchiveItem& item) {
        std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry{
            archive_entry_new(),
            &archive_entry_free};
        archive_entry_set_pathname(entry.get(), item.path.c_str());
        archive_entry_set_perm(
            entry.get(),
            static_cast<mode_t>(item.permissions));
        if (item.symlink) {
            archive_entry_set_filetype(entry.get(), AE_IFLNK);
            archive_entry_set_symlink(entry.get(), "../outside");
            archive_entry_set_size(entry.get(), 0);
        } else {
            archive_entry_set_filetype(entry.get(), AE_IFREG);
            archive_entry_set_size(
                entry.get(),
                static_cast<la_int64_t>(item.content.size()));
        }
        if (archive_write_header(writer.get(), entry.get()) != ARCHIVE_OK) {
            return false;
        }
        if (!item.symlink && !item.content.empty()
            && archive_write_data(
                   writer.get(),
                   item.content.data(),
                   item.content.size())
                != static_cast<la_ssize_t>(item.content.size())) {
            return false;
        }
        return true;
    };

    const std::string manifestText = manifest.dump(2);
    {
        std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry{
            archive_entry_new(),
            &archive_entry_free};
        archive_entry_set_pathname(entry.get(), "manifest.json");
        archive_entry_set_filetype(entry.get(), AE_IFREG);
        archive_entry_set_perm(entry.get(), 0644);
        archive_entry_set_size(
            entry.get(),
            static_cast<la_int64_t>(manifestText.size()));
        if (manifestEntryModifier) {
            manifestEntryModifier(entry.get());
        }
        if (archive_write_header(writer.get(), entry.get()) != ARCHIVE_OK
            || archive_write_data(
                   writer.get(),
                   manifestText.data(),
                   manifestText.size())
                != static_cast<la_ssize_t>(manifestText.size())) {
            return false;
        }
    }
    for (const auto& asset : assets) {
        if (!addItem({
                .path = asset.path,
                .content = asset.content,
                .permissions = 0644,
                .symlink = false,
            })) {
            return false;
        }
    }
    for (const auto& item : extraItems) {
        if (!addItem(item)) {
            return false;
        }
    }
    return archive_write_close(writer.get()) == ARCHIVE_OK;
}

bool hasIssue(
    const postale::packs::PackValidationResult& result,
    const postale::packs::PackValidationCode code)
{
    return std::ranges::any_of(
        result.issues,
        [&](const postale::packs::PackValidationIssue& issue) {
            return issue.code == code;
        });
}

std::vector<AssetSource> validAssets()
{
    return {
        {
            .path = "LICENSE",
            .content = "Test license text\n",
            .mediaType = "text/plain",
        },
        {
            .path = "themes/classic.json",
            .content = R"({"palette":"ivory","accent":"seal-red"})",
            .mediaType = "application/json",
        },
    };
}

void manifestAndPathTests()
{
    using postale::packs::PackManifestParser;
    using postale::packs::PackValidator;

    const auto assets = validAssets();
    const auto parsed = PackManifestParser::parse(manifestFor(assets).dump());
    expect(parsed.ok(), "strict valid manifest parses");
    expect(
        PackManifestParser::isSemanticVersion("1.2.3"),
        "semantic version is accepted");
    expect(
        !PackManifestParser::isSemanticVersion("1.2.3.4"),
        "four-part version is rejected");
    expect(
        !PackManifestParser::parse("{").ok(),
        "malformed JSON is rejected");
    expect(
        PackValidator::isSafeRelativePath("themes/classic.json"),
        "portable relative path is accepted");
    expect(
        !PackValidator::isSafeRelativePath("../escape"),
        "path traversal is rejected");
    expect(
        !PackValidator::isSafeRelativePath("/absolute"),
        "absolute path is rejected");
    expect(
        !PackValidator::isSafeRelativePath("themes\\evil.json"),
        "backslash path is rejected");

    Json unknown = manifestFor(assets);
    unknown["future_ambiguity"] = true;
    expect(
        !PackManifestParser::parse(unknown.dump()).ok(),
        "unknown manifest field is rejected");
}

void validLifecycleTests(const std::filesystem::path& directory)
{
    using postale::packs::PackRegistry;
    using postale::packs::PackStore;
    using postale::packs::PackStoreCode;
    using postale::packs::PackValidator;

    const auto assets = validAssets();
    const auto archivePath = directory / "valid.postalepack";
    expect(
        writeArchive(archivePath, manifestFor(assets), assets),
        "valid postalepack is created");

    PackValidator validator{"0.1.0"};
    auto validation = validator.validate(archivePath);
    expect(validation.ok(), "valid postalepack passes validation");
    if (!validation.ok()) {
        return;
    }
    expect(
        validation.installPlan->preview().name == "Classic Letters",
        "safe metadata preview is available");

    const auto storeRoot = directory / "store";
    PackStore store{storeRoot};

    const auto outside = directory / "outside";
    const auto linkedRoot = directory / "linked-root";
    std::error_code linkError;
    std::filesystem::create_directories(outside, linkError);
    std::filesystem::create_directory_symlink(
        outside,
        linkedRoot,
        linkError);
    if (!linkError) {
        PackStore linkedStore{linkedRoot / "packs"};
        expect(
            linkedStore.install(*validation.installPlan).code
                == PackStoreCode::UnsafeStoreRoot,
            "store with symlink ancestor is rejected");
    }

    const auto installed = store.install(*validation.installPlan);
    expect(installed.ok(), "validated pack installs atomically");
    expect(
        std::filesystem::exists(
            installed.installedPath / "themes/classic.json"),
        "declared asset is installed");
    expect(
        store.install(*validation.installPlan).code
            == PackStoreCode::AlreadyInstalled,
        "duplicate installation is rejected");

    PackRegistry registry{storeRoot};
    expect(registry.refresh(), "registry accepts intact installation");
    expect(registry.packs().size() == 1, "registry lists one pack");
    expect(
        registry.activePacks(true).empty(),
        "safe mode ignores external packs");
    expect(
        registry.find("classic_letters", "1.0.0") != nullptr,
        "installed pack is addressable");

    {
        std::ofstream tamper{
            installed.installedPath / "themes/classic.json",
            std::ios::app};
        tamper << "tampered";
    }
    expect(!registry.refresh(), "registry detects post-install tampering");
    expect(registry.packs().empty(), "tampered pack is not activated");

    expect(
        store.remove("classic_letters", "1.0.0").ok(),
        "pack removal succeeds cleanly");
    expect(
        !std::filesystem::exists(installed.installedPath),
        "installed directory is removed");

    const auto unmarked = storeRoot / "unmarked" / "1.0.0";
    std::filesystem::create_directories(unmarked);
    expect(
        store.remove("unmarked", "1.0.0").code
            == PackStoreCode::RemovalFailed,
        "store refuses to remove an unmarked directory");
    expect(
        std::filesystem::exists(unmarked),
        "unmarked directory is preserved");

    validation = validator.validate(archivePath);
    expect(validation.ok(), "archive remains valid before TOCTOU test");
    if (validation.ok()) {
        std::ofstream changed{archivePath, std::ios::app | std::ios::binary};
        changed << 'x';
        changed.close();
        expect(
            store.install(*validation.installPlan).code
                == PackStoreCode::ArchiveChanged,
            "archive replacement after validation is rejected");
    }
}

void hostileArchiveTests(const std::filesystem::path& directory)
{
    using postale::packs::PackValidationCode;
    using postale::packs::PackValidator;

    PackValidator validator{"0.1.0"};
    const auto assets = validAssets();

    const auto traversal = directory / "traversal.postalepack";
    expect(
        writeArchive(
            traversal,
            manifestFor(assets),
            assets,
            {{"../escape", "bad", 0644, false}}),
        "traversal test archive is created");
    expect(
        hasIssue(
            validator.validate(traversal),
            PackValidationCode::UnsafePath),
        "archive path traversal is rejected");

    const auto symlink = directory / "symlink.postalepack";
    expect(
        writeArchive(
            symlink,
            manifestFor(assets),
            assets,
            {{"themes/link.json", {}, 0644, true}}),
        "symlink test archive is created");
    expect(
        hasIssue(
            validator.validate(symlink),
            PackValidationCode::UnsafeEntryType),
        "archive symlink is rejected");

    auto executableAssets = assets;
    executableAssets.push_back({
        .path = "themes/run.json",
        .content = "{}",
        .mediaType = "application/json",
    });
    const auto executable = directory / "executable.postalepack";
    Json executableManifest = manifestFor(executableAssets);
    expect(
        writeArchive(
            executable,
            executableManifest,
            assets,
            {{"themes/run.json", "{}", 0755, false}}),
        "executable test archive is created");
    expect(
        hasIssue(
            validator.validate(executable),
            PackValidationCode::ExecutableContent),
        "executable bit is rejected");

    auto noLicenseAssets = assets;
    noLicenseAssets.erase(noLicenseAssets.begin());
    const auto noLicense = directory / "no-license.postalepack";
    expect(
        writeArchive(
            noLicense,
            manifestFor(noLicenseAssets),
            noLicenseAssets),
        "license test archive is created");
    expect(
        hasIssue(
            validator.validate(noLicense),
            PackValidationCode::LicenseMissing),
        "missing LICENSE file is rejected");

    Json wrongHashManifest = manifestFor(assets);
    wrongHashManifest["assets"][1]["sha256"] = std::string(64, '0');
    const auto wrongHash = directory / "wrong-hash.postalepack";
    expect(
        writeArchive(wrongHash, wrongHashManifest, assets),
        "hash test archive is created");
    expect(
        hasIssue(
            validator.validate(wrongHash),
            PackValidationCode::HashMismatch),
        "asset hash mismatch is rejected");

    auto remoteAssets = assets;
    remoteAssets.push_back({
        .path = "stationery/card.html",
        .content = R"(<img src="https://tracker.invalid/pixel">)",
        .mediaType = "text/html",
    });
    const auto remote = directory / "remote.postalepack";
    Json remoteManifest = manifestFor(remoteAssets, [](Json& value) {
        value["type"] = "mixed_pack";
    });
    expect(
        writeArchive(remote, remoteManifest, remoteAssets),
        "remote test archive is created");
    expect(
        hasIssue(
            validator.validate(remote),
            PackValidationCode::RemoteResource),
        "remote resource is rejected");

    const auto incompatible = directory / "incompatible.postalepack";
    Json incompatibleManifest = manifestFor(assets, [](Json& value) {
        value["min_postale_version"] = "9.0.0";
    });
    expect(
        writeArchive(incompatible, incompatibleManifest, assets),
        "compatibility test archive is created");
    expect(
        hasIssue(
            validator.validate(incompatible),
            PackValidationCode::CompatibilityMismatch),
        "incompatible Postale version is rejected");

    const auto permission = directory / "permission.postalepack";
    Json permissionManifest = manifestFor(assets, [](Json& value) {
        value["permissions"]["contains_executable_code"] = true;
    });
    expect(
        writeArchive(permission, permissionManifest, assets),
        "permission test archive is created");
    expect(
        hasIssue(
            validator.validate(permission),
            PackValidationCode::PermissionDenied),
        "executable-code permission is rejected");

    const auto collision = directory / "case-collision.postalepack";
    expect(
        writeArchive(
            collision,
            manifestFor(assets),
            assets,
            {{"Themes/classic.json", "{}", 0644, false}}),
        "case collision archive is created");
    expect(
        hasIssue(
            validator.validate(collision),
            PackValidationCode::DuplicatePath),
        "case-insensitive path collision is rejected");

    const auto undeclared = directory / "undeclared.postalepack";
    expect(
        writeArchive(
            undeclared,
            manifestFor(assets),
            assets,
            {{"themes/extra.json", "{}", 0644, false}}),
        "undeclared asset archive is created");
    expect(
        hasIssue(
            validator.validate(undeclared),
            PackValidationCode::AssetUndeclared),
        "unmanifested allowed asset is rejected");
}

} // namespace

int main()
{
    const auto directory =
        std::filesystem::temp_directory_path() / "postale-pack-tests";
    std::error_code ignored;
    std::filesystem::remove_all(directory, ignored);
    std::filesystem::create_directories(directory, ignored);

    manifestAndPathTests();
    validLifecycleTests(directory);
    hostileArchiveTests(directory);

    std::filesystem::remove_all(directory, ignored);
    if (failures == 0) {
        std::cout << "All pack system tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}

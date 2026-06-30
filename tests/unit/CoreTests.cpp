#include "accounts/Account.h"
#include "accounts/AccountJsonStore.h"
#include "accounts/AccountRegistry.h"
#include "app/RuntimeOptions.h"
#include "platform/AppPaths.h"
#include "platform/LocalLog.h"
#include "theater/ExperiencePolicy.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

int failures = 0;

void expect(const bool condition, const std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void runtimeOptionsTests()
{
    using postale::app::RuntimeOptions;

    const auto defaults = RuntimeOptions::parse({});
    expect(!defaults.safeMode, "safe mode is off by default");
    expect(defaults.scenicMode, "scenic mode is on by default");

    const auto safe = RuntimeOptions::parse({"--safe-mode", "--scenic-mode"});
    expect(safe.safeMode, "safe mode is enabled");
    expect(!safe.scenicMode, "safe mode cannot be overridden by scenic mode");

    const auto classic = RuntimeOptions::parse({"--classic-mode"});
    expect(!classic.safeMode, "classic mode does not imply safe mode");
    expect(!classic.scenicMode, "classic mode disables scenic mode");

    const auto controlled = RuntimeOptions::parse(
        {"--reduce-motion", "--power-saver", "--mute"});
    expect(controlled.reduceMotion, "reduce motion can be requested");
    expect(controlled.powerSaver, "power saver can be requested");
    expect(controlled.mute, "sounds can be disabled");

    const auto preview = RuntimeOptions::parse({"--preview-new-mail"});
    expect(preview.previewNewMail, "new mail preview can be requested");
}

void appPathsTests()
{
    using postale::platform::AppPaths;

    expect(
        AppPaths::stateDirectory("/tmp/xdg-state", "/home/example")
            == std::filesystem::path{"/tmp/xdg-state/postale"},
        "XDG_STATE_HOME has priority");
    expect(
        AppPaths::stateDirectory({}, "/home/example")
            == std::filesystem::path{"/home/example/.local/state/postale"},
        "HOME fallback follows the XDG layout");
    expect(
        AppPaths::configDirectory("/tmp/xdg-config", "/home/example")
            == std::filesystem::path{"/tmp/xdg-config/postale"},
        "XDG_CONFIG_HOME has priority");
    expect(
        AppPaths::configDirectory({}, "/home/example")
            == std::filesystem::path{"/home/example/.config/postale"},
        "config HOME fallback follows the XDG layout");
    expect(
        AppPaths::dataDirectory("/tmp/xdg-data", "/home/example")
            == std::filesystem::path{"/tmp/xdg-data/postale"},
        "XDG_DATA_HOME has priority");
    expect(
        AppPaths::dataDirectory({}, "/home/example")
            == std::filesystem::path{"/home/example/.local/share/postale"},
        "data HOME fallback follows the XDG layout");
}

void localLogTests()
{
    const auto directory =
        std::filesystem::temp_directory_path() / "postale-core-tests";
    std::error_code ignored;
    std::filesystem::remove_all(directory, ignored);

    const postale::platform::LocalLog log{directory};
    expect(log.write("test", "local log check"), "local log can be written");
    expect(std::filesystem::exists(log.filePath()), "local log file exists");

    std::filesystem::remove_all(directory, ignored);
}

postale::accounts::Account testAccount()
{
    using postale::accounts::Account;
    using postale::accounts::AuthMethod;
    using postale::accounts::TransportSecurity;

    return Account{
        .accountId = "marta-personale",
        .displayName = "Marta Rossi",
        .emailAddress = "marta@example.org",
        .imapHost = "imap.example.org",
        .imapPort = 993,
        .imapSecurity = TransportSecurity::Tls,
        .smtpHost = "smtp.example.org",
        .smtpPort = 587,
        .smtpSecurity = TransportSecurity::StartTls,
        .authMethod = AuthMethod::OAuth2,
        .createdAt = "2026-06-29T12:00:00+02:00",
        .updatedAt = "2026-06-29T12:00:00+02:00",
        .enabled = true,
    };
}

void accountValidationTests()
{
    using postale::accounts::validate;

    auto account = testAccount();
    expect(validate(account).empty(), "complete account is valid");

    account.emailAddress = "not-an-email";
    expect(!validate(account).empty(), "invalid email is rejected");

    account = testAccount();
    account.accountId = "../escape";
    expect(!validate(account).empty(), "unsafe account id is rejected");
}

void accountRegistryTests()
{
    using postale::accounts::AccountRegistry;
    using postale::accounts::RegistryResult;

    AccountRegistry registry;
    auto account = testAccount();
    expect(
        registry.add(account) == RegistryResult::Success,
        "valid account can be added");
    expect(registry.size() == 1, "registry contains the account");
    expect(registry.find(account.accountId) != nullptr, "account can be found");
    expect(
        registry.add(account) == RegistryResult::DuplicateId,
        "duplicate account id is rejected");

    account.displayName = "Marta R.";
    expect(
        registry.update(account) == RegistryResult::Success,
        "account can be updated");
    expect(
        registry.find(account.accountId)->displayName == "Marta R.",
        "updated account is visible");
    expect(
        registry.remove(account.accountId) == RegistryResult::Success,
        "account can be removed");
    expect(registry.size() == 0, "registry is empty after removal");
    expect(
        registry.remove(account.accountId) == RegistryResult::NotFound,
        "removing unknown account is reported");
}

void accountJsonStoreTests()
{
    using postale::accounts::AccountJsonStore;

    const auto directory =
        std::filesystem::temp_directory_path() / "postale-account-tests";
    const auto filePath = directory / "accounts.json";
    std::error_code ignored;
    std::filesystem::remove_all(directory, ignored);

    const std::vector accounts{testAccount()};
    std::string error;
    expect(
        AccountJsonStore::save(filePath, accounts, error),
        "accounts can be saved atomically");
    expect(error.empty(), "successful save has no error");

    const auto loaded = AccountJsonStore::load(filePath);
    expect(loaded.ok(), "saved accounts can be loaded");
    expect(loaded.accounts == accounts, "account JSON round trip is lossless");

    std::ifstream input{filePath};
    const std::string contents{
        std::istreambuf_iterator<char>{input},
        std::istreambuf_iterator<char>{}};
    expect(
        contents.find("secret") == std::string::npos,
        "account JSON contains no secret field");
    expect(
        contents.find("token") == std::string::npos,
        "account JSON contains no token field");

    const std::vector duplicateAccounts{testAccount(), testAccount()};
    expect(
        !AccountJsonStore::save(filePath, duplicateAccounts, error),
        "duplicate account ids cannot be saved");

    {
        std::ofstream invalid{filePath, std::ios::trunc};
        invalid << R"({"schema_version":1,"accounts":[{"account_id":"bad"}]})";
    }
    const auto rejected = AccountJsonStore::load(filePath);
    expect(!rejected.ok(), "invalid persisted account is rejected");
    expect(rejected.accounts.empty(), "partial invalid data is not returned");

    {
        std::ofstream unicode{filePath, std::ios::trunc};
        unicode
            << R"({"schema_version":1,"accounts":[{)"
            << R"("account_id":"unicode","display_name":"Postale \uD83D\uDCEE",)"
            << R"("email_address":"postale@example.org",)"
            << R"("imap_host":"imap.example.org","imap_port":993,)"
            << R"("imap_security":"tls","smtp_host":"smtp.example.org",)"
            << R"("smtp_port":465,"smtp_security":"tls",)"
            << R"("auth_method":"password",)"
            << R"("created_at":"2026-06-29T12:00:00+02:00",)"
            << R"("updated_at":"2026-06-29T12:00:00+02:00",)"
            << R"("enabled":true,"future":{"value":1.5e2}}]})";
    }
    const auto unicode = AccountJsonStore::load(filePath);
    expect(unicode.ok(), "Unicode escapes and unknown valid JSON are accepted");
    expect(unicode.accounts.size() == 1, "Unicode account is returned");
    if (!unicode.accounts.empty()) {
        expect(
            unicode.accounts.front().displayName == "Postale 📮",
            "Unicode surrogate pair is decoded");
    }

    {
        std::ofstream malformed{filePath, std::ios::trunc};
        malformed
            << R"({"schema_version":1,"unknown":not_json,"accounts":[]})";
    }
    expect(
        !AccountJsonStore::load(filePath).ok(),
        "invalid JSON in unknown property is rejected");

    std::filesystem::remove_all(directory, ignored);
}

void experiencePolicyTests()
{
    using postale::theater::ExperienceMode;
    using postale::theater::ExperiencePolicy;
    using postale::theater::ExperiencePreferences;
    using postale::theater::MessageContext;

    const auto scenic = ExperiencePolicy::resolve(ExperiencePreferences{});
    expect(scenic.animationsEnabled, "scenic mode allows animations");
    expect(
        scenic.complexAnimationsEnabled,
        "scenic mode allows complex animations");
    expect(scenic.messageSceneEnabled, "scenic message scene is available");
    expect(
        !scenic.remoteContentAutoLoadEnabled,
        "remote content never auto-loads");

    ExperiencePreferences safePreferences;
    safePreferences.mode = ExperienceMode::Safe;
    const auto safe = ExperiencePolicy::resolve(safePreferences);
    expect(!safe.animationsEnabled, "safe mode disables animations");
    expect(!safe.soundsEnabled, "safe mode disables sounds");
    expect(!safe.externalThemesEnabled, "safe mode disables external themes");
    expect(!safe.customPostmenEnabled, "safe mode disables custom postmen");
    expect(
        !safe.richMessagePresentationEnabled,
        "safe mode disables rich message presentation");

    ExperiencePreferences classicPreferences;
    classicPreferences.mode = ExperienceMode::Classic;
    classicPreferences.preferredAnimationDurationMs = 500;
    const auto classic = ExperiencePolicy::resolve(classicPreferences);
    expect(classic.animationsEnabled, "classic mode keeps subtle motion");
    expect(
        !classic.complexAnimationsEnabled,
        "classic mode rejects complex animations");
    expect(
        classic.maximumAnimationDurationMs == 120,
        "classic animation duration is capped");
    expect(!classic.messageSceneEnabled, "classic mode has no message scene");

    ExperiencePreferences reducedPreferences;
    reducedPreferences.reduceMotion = true;
    const auto reduced = ExperiencePolicy::resolve(reducedPreferences);
    expect(!reduced.animationsEnabled, "reduce motion disables animations");
    expect(
        reduced.maximumAnimationDurationMs == 0,
        "reduce motion sets animation duration to zero");

    ExperiencePreferences powerPreferences;
    powerPreferences.powerSaver = true;
    powerPreferences.preferredAnimationDurationMs = 500;
    const auto power = ExperiencePolicy::resolve(powerPreferences);
    expect(
        !power.complexAnimationsEnabled,
        "power saver disables complex animations");
    expect(!power.customPostmenEnabled, "power saver disables custom postmen");
    expect(
        power.maximumAnimationDurationMs == 120,
        "power saver caps animation duration");

    const auto suspicious = ExperiencePolicy::resolve(
        ExperiencePreferences{},
        MessageContext{.suspectedPhishing = true});
    expect(
        !suspicious.richMessagePresentationEnabled,
        "suspected phishing disables rich presentation");
    expect(
        !suspicious.messageSceneEnabled,
        "suspected phishing disables message scenes");
    expect(
        !suspicious.customPostmenEnabled,
        "suspected phishing disables custom postmen");

    const auto spam = ExperiencePolicy::resolve(
        ExperiencePreferences{},
        MessageContext{.spamFolder = true});
    expect(!spam.messageSceneEnabled, "spam disables message scenes");
}

} // namespace

int main()
{
    runtimeOptionsTests();
    appPathsTests();
    localLogTests();
    accountValidationTests();
    accountRegistryTests();
    accountJsonStoreTests();
    experiencePolicyTests();

    if (failures == 0) {
        std::cout << "All core tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}

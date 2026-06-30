#include "platform/AppPaths.h"

#include <cstdlib>
#include <string>

namespace postale::platform {
namespace {

std::string environmentValue(const char* name)
{
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}

} // namespace

std::filesystem::path AppPaths::stateDirectory(
    const std::string_view xdgStateHome,
    const std::string_view homeDirectory)
{
    if (!xdgStateHome.empty()) {
        return std::filesystem::path{xdgStateHome} / "postale";
    }

    if (!homeDirectory.empty()) {
        return std::filesystem::path{homeDirectory}
            / ".local" / "state" / "postale";
    }

    return std::filesystem::temp_directory_path() / "postale";
}

std::filesystem::path AppPaths::configDirectory(
    const std::string_view xdgConfigHome,
    const std::string_view homeDirectory)
{
    if (!xdgConfigHome.empty()) {
        return std::filesystem::path{xdgConfigHome} / "postale";
    }

    if (!homeDirectory.empty()) {
        return std::filesystem::path{homeDirectory} / ".config" / "postale";
    }

    return std::filesystem::temp_directory_path() / "postale-config";
}

std::filesystem::path AppPaths::dataDirectory(
    const std::string_view xdgDataHome,
    const std::string_view homeDirectory)
{
    if (!xdgDataHome.empty()) {
        return std::filesystem::path{xdgDataHome} / "postale";
    }

    if (!homeDirectory.empty()) {
        return std::filesystem::path{homeDirectory}
            / ".local" / "share" / "postale";
    }

    return std::filesystem::temp_directory_path() / "postale-data";
}

std::filesystem::path AppPaths::accountConfigFile()
{
    return configDirectory(
               environmentValue("XDG_CONFIG_HOME"),
               environmentValue("HOME"))
        / "accounts.json";
}

std::filesystem::path AppPaths::packDirectory()
{
    return dataDirectory(
               environmentValue("XDG_DATA_HOME"),
               environmentValue("HOME"))
        / "packs";
}

std::filesystem::path AppPaths::logDirectory()
{
    return stateDirectory(
               environmentValue("XDG_STATE_HOME"),
               environmentValue("HOME"))
        / "logs";
}

} // namespace postale::platform

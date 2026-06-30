#include "app/RuntimeOptions.h"

namespace postale::app {

RuntimeOptions RuntimeOptions::parse(
    const std::vector<std::string_view>& arguments)
{
    RuntimeOptions options;

    for (const auto argument : arguments) {
        if (argument == "--safe-mode") {
            options.safeMode = true;
            options.scenicMode = false;
        } else if (argument == "--classic-mode") {
            options.scenicMode = false;
        } else if (argument == "--scenic-mode" && !options.safeMode) {
            options.scenicMode = true;
        } else if (argument == "--reduce-motion") {
            options.reduceMotion = true;
        } else if (argument == "--power-saver") {
            options.powerSaver = true;
        } else if (argument == "--mute") {
            options.mute = true;
        } else if (argument == "--preview-new-mail") {
            options.previewNewMail = true;
        }
    }

    return options;
}

} // namespace postale::app

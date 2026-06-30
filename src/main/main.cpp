#include "accounts/AccountListModel.h"
#include "app/RuntimeOptions.h"
#include "platform/AppPaths.h"
#include "platform/LocalLog.h"
#include "theater/ExperiencePolicy.h"
#include "theater/TheaterBridge.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

int main(int argc, char* argv[])
{
    std::vector<std::string_view> arguments;
    arguments.reserve(static_cast<std::size_t>(argc));
    for (int index = 1; index < argc; ++index) {
        arguments.emplace_back(argv[index]);
    }

    if (std::find(arguments.begin(), arguments.end(), "--help") != arguments.end()) {
        std::cout
            << "Postale 0.1.0 — Già consegnato.\n\n"
            << "Usage: postale [--safe-mode] [--classic-mode|--scenic-mode]\n"
            << "               [--reduce-motion] [--power-saver] [--mute]\n"
            << "               [--preview-new-mail]\n";
        return 0;
    }

    const auto options = postale::app::RuntimeOptions::parse(arguments);
    postale::theater::ExperiencePreferences experiencePreferences;
    experiencePreferences.mode = options.safeMode
        ? postale::theater::ExperienceMode::Safe
        : (options.scenicMode
               ? postale::theater::ExperienceMode::Scenic
               : postale::theater::ExperienceMode::Classic);
    experiencePreferences.reduceMotion = options.reduceMotion;
    experiencePreferences.powerSaver = options.powerSaver;
    experiencePreferences.soundsEnabled = !options.mute;
    const auto experience = postale::theater::ExperiencePolicy::resolve(
        experiencePreferences);
    postale::platform::LocalLog log{postale::platform::AppPaths::logDirectory()};
    const bool logReady = log.write(
        "info",
        options.safeMode ? "Avvio in modalità sicura" : "Avvio applicazione");

    QGuiApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Postale"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QCoreApplication::setOrganizationName(QStringLiteral("Postale"));
    QGuiApplication::setDesktopFileName(QStringLiteral("org.postale.Postale"));

    QQmlApplicationEngine engine;
    postale::accounts::AccountListModel accountModel;
    postale::theater::TheaterBridge theaterBridge{experiencePreferences};
    engine.rootContext()->setContextProperty(
        QStringLiteral("accountModel"), &accountModel);
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleTheater"), &theaterBridge);
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleSafeMode"), options.safeMode);
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleScenicMode"), options.scenicMode);
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleVersion"), QStringLiteral("0.1.0"));
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleLogReady"), logReady);
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleAnimationsEnabled"),
        experience.animationsEnabled);
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleAnimationDuration"),
        std::min<std::uint16_t>(
            experience.maximumAnimationDurationMs,
            180));
    engine.rootContext()->setContextProperty(
        QStringLiteral("postaleSoundsEnabled"),
        experience.soundsEnabled);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &application,
        [] { QCoreApplication::exit(EXIT_FAILURE); },
        Qt::QueuedConnection);

    engine.load(
        QUrl{QStringLiteral("qrc:/org/postale/Postale/Main.qml")});
    if (options.previewNewMail) {
        QTimer::singleShot(
            1000,
            &theaterBridge,
            &postale::theater::TheaterBridge::previewNewMailEffect);
    }
    return application.exec();
}

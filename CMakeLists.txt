cmake_minimum_required(VERSION 3.21)

project(Postale
    VERSION 0.1.0
    DESCRIPTION "Client email scenografico per Linux"
    LANGUAGES CXX
)

include(GNUInstallDirs)
include(CTest)

option(POSTALE_BUILD_APP "Build the Qt desktop application" ON)

find_package(LibArchive REQUIRED)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
find_package(nlohmann_json 3.11 REQUIRED)

function(postale_enable_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options("${target}" PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wsign-conversion
        )
    elseif(MSVC)
        target_compile_options("${target}" PRIVATE /W4)
    endif()
endfunction()

add_library(postale_core STATIC
    src/accounts/Account.cpp
    src/accounts/Account.h
    src/accounts/AccountJsonStore.cpp
    src/accounts/AccountJsonStore.h
    src/accounts/AccountRegistry.cpp
    src/accounts/AccountRegistry.h
    src/app/RuntimeOptions.cpp
    src/app/RuntimeOptions.h
    src/theater/ExperiencePolicy.cpp
    src/theater/ExperiencePolicy.h
    src/theater/EffectRegistry.cpp
    src/theater/EffectRegistry.h
    src/theater/EffectTypes.cpp
    src/theater/EffectTypes.h
    src/theater/BuiltInEffects.cpp
    src/theater/BuiltInEffects.h
    src/theater/ScenicEventBus.cpp
    src/theater/ScenicEventBus.h
    src/theater/TheaterController.cpp
    src/theater/TheaterController.h
    src/platform/AppPaths.cpp
    src/platform/AppPaths.h
    src/platform/LocalLog.cpp
    src/platform/LocalLog.h
    src/packs/PackCrypto.cpp
    src/packs/PackCrypto.h
    src/packs/PackManifest.cpp
    src/packs/PackManifest.h
    src/packs/PackPreview.cpp
    src/packs/PackPreview.h
    src/packs/PackRegistry.cpp
    src/packs/PackRegistry.h
    src/packs/PackStore.cpp
    src/packs/PackStore.h
    src/packs/PackValidator.cpp
    src/packs/PackValidator.h
)
target_compile_features(postale_core PUBLIC cxx_std_20)
target_include_directories(postale_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(postale_core PUBLIC
    LibArchive::LibArchive
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
)
set_target_properties(postale_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
postale_enable_warnings(postale_core)

if(POSTALE_BUILD_APP)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Quick QuickControls2)
    qt_standard_project_setup(REQUIRES 6.4)

    add_library(postale_qt STATIC
        src/accounts/AccountListModel.cpp
        src/accounts/AccountListModel.h
        src/theater/TheaterBridge.cpp
        src/theater/TheaterBridge.h
    )
    target_link_libraries(postale_qt PUBLIC postale_core Qt6::Core)
    target_include_directories(postale_qt PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
    postale_enable_warnings(postale_qt)

    qt_add_executable(postale
        src/main/main.cpp
    )

    set_source_files_properties(src/ui/Main.qml PROPERTIES
        QT_RESOURCE_ALIAS Main.qml
    )
    set_source_files_properties(
        src/ui/effects/NewMailEnvelopeEffect.qml
        PROPERTIES QT_RESOURCE_ALIAS NewMailEnvelopeEffect.qml
    )

    qt_add_qml_module(postale
        URI org.postale.Postale
        VERSION 1.0
        QML_FILES
            src/ui/Main.qml
            src/ui/effects/NewMailEnvelopeEffect.qml
    )

    target_link_libraries(postale PRIVATE
        postale_qt
        Qt6::Quick
        Qt6::QuickControls2
    )
    postale_enable_warnings(postale)

    add_executable(postale_capture_window EXCLUDE_FROM_ALL
        tools/diagnostics/capture_window.cpp
    )
    target_link_libraries(postale_capture_window PRIVATE Qt6::Gui)
    postale_enable_warnings(postale_capture_window)

    if(BUILD_TESTING)
        add_executable(postale_qt_tests
            tests/unit/QtAccountModelTests.cpp
        )
        target_link_libraries(postale_qt_tests PRIVATE postale_qt Qt6::Core)
        postale_enable_warnings(postale_qt_tests)
        add_test(NAME postale.qt.accounts COMMAND postale_qt_tests)

        add_executable(postale_envelope_tests
            tests/unit/NewMailEnvelopeEffectTests.cpp
        )
        target_link_libraries(postale_envelope_tests PRIVATE postale_qt Qt6::Core)
        postale_enable_warnings(postale_envelope_tests)
        add_test(NAME postale.effect.new_mail_envelope COMMAND postale_envelope_tests)
    endif()

    install(TARGETS postale
        BUNDLE DESTINATION .
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
    install(FILES data/desktop/org.postale.Postale.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    )
    install(FILES data/metainfo/org.postale.Postale.metainfo.xml
        DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo"
    )
    install(FILES resources/icons/org.postale.Postale.svg
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    )
endif()

if(BUILD_TESTING)
    add_executable(postale_core_tests
        tests/unit/CoreTests.cpp
    )
    target_link_libraries(postale_core_tests PRIVATE postale_core)
    postale_enable_warnings(postale_core_tests)
    add_test(NAME postale.core COMMAND postale_core_tests)

    add_executable(postale_theater_tests
        tests/unit/TheaterRuntimeTests.cpp
    )
    target_link_libraries(postale_theater_tests PRIVATE postale_core)
    postale_enable_warnings(postale_theater_tests)
    add_test(NAME postale.theater COMMAND postale_theater_tests)

    add_executable(postale_pack_tests
        tests/unit/PackSystemTests.cpp
    )
    target_link_libraries(postale_pack_tests PRIVATE postale_core)
    postale_enable_warnings(postale_pack_tests)
    add_test(NAME postale.packs COMMAND postale_pack_tests)
endif()

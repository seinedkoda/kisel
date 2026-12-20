cmake_minimum_required(VERSION 3.19)
project(Kisel VERSION 1.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

set(UMU_VERSION "1.4.4")

option(INSTALL_UMU "Download and install umu from source" ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network LinguistTools)
qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES en ru)

qt_add_executable(kisel
    src/main.cpp
    src/ui/widgets/prefix_widget.hpp src/ui/widgets/prefix_widget.cpp
    src/ui/dialogs/prefixes/prefix_list_dialog.hpp src/ui/dialogs/prefixes/prefix_list_dialog.cpp
)

target_include_directories(kisel
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_subdirectory(src/core)
add_subdirectory(src/ui)
add_subdirectory(resources)

add_dependencies(kisel update_translations)

qt_add_translations(kisel
    TS_FILES
        translations/kisel_en.ts
        translations/kisel_ru.ts
    PLURALS_TS_FILE "translations/kisel_en.ts"
    LUPDATE_OPTIONS -no-obsolete
)

target_compile_definitions(kisel
    PUBLIC
        APP_AUTHOR="Seined Koda"
        APP_VERSION="${PROJECT_VERSION}"
        APP_DESKTOP_NAME="io.github.seinedkoda.kisel"
)

target_link_libraries(kisel
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/packages)

install(TARGETS kisel
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

include(GNUInstallDirs)

if (INSTALL_UMU)
    include(FetchContent)

    FetchContent_Declare(
        umu_launcher_zipapp
        URL "https://github.com/Open-Wine-Components/umu-launcher/releases/download/${UMU_VERSION}/umu-launcher-${UMU_VERSION}-zipapp.tar"
        URL_HASH SHA256=eb590691841f7fad3fc3ad8fd5db4ccb87849fe7948e62b28ece7a4ee48cc851
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(umu_launcher_zipapp)

    install(
        PROGRAMS "${umu_launcher_zipapp_SOURCE_DIR}/umu-run"
        DESTINATION lib/kisel
    )
endif()

install(TARGETS kisel
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
    FILES ${CMAKE_SOURCE_DIR}/resources/icons/kisel.svg
    DESTINATION share/icons/hicolor/scalable/apps
    RENAME io.github.seinedkoda.kisel.svg
)

install(
    FILES ${CMAKE_SOURCE_DIR}/resources/kisel.desktop
    DESTINATION share/applications
    RENAME io.github.seinedkoda.kisel.desktop
)

install(
    FILES ${CMAKE_SOURCE_DIR}/resources/kisel.metainfo.xml
    RENAME io.github.seinedkoda.kisel.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/metainfo
)

set(CPACK_PACKAGE_NAME "kisel")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Efficient launch of Windows programs")
set(CPACK_PACKAGE_CONTACT "Seined Koda <seinedk@gmail.com>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/seinedkoda/kisel")
set(CPACK_PACKAGE_LICENSE "GPLv3")
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-${CMAKE_SYSTEM_PROCESSOR}")

# .rpm (cpack -G RPM)
set(CPACK_RPM_PACKAGE_ARCHITECTURE "x86_64")
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase, qt6-qtsvg, icoutils, python3")
set(CPACK_RPM_PACKAGE_RECOMMENDS "mangohud")
set(CPACK_RPM_PACKAGE_SUGGESTS "wine, winetricks, obs-studio-plugin-vkcapture, gamescope")

# .deb (cpack -G DEB)
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6, libqt6network6, qt6-svg-plugins, icoutils, python3, libvulkan-dev")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "mangohud")
set(CPACK_DEBIAN_PACKAGE_SUGGESTS "wine, winetricks, obs-vkcapture, gamescope")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")

add_custom_target(flatpak-package
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMAND flatpak-builder --repo=repo --force-clean
    flatpak-build "${CMAKE_SOURCE_DIR}/misc/flatpak/io.github.seinedkoda.kisel.yml"
    COMMAND flatpak build-bundle repo
    "${CMAKE_BINARY_DIR}/packages/kisel-${PROJECT_VERSION}-x86_64.flatpak"
    io.github.seinedkoda.kisel
)

include(CPack)

cmake_minimum_required(VERSION 3.16)

project(onedrive_tray
    VERSION 2.0
    DESCRIPTION "System tray icon for the abraunegg OneDrive client"
    HOMEPAGE_URL "https://github.com/DanielBorgesOliveira/onedrive_tray"
    LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Qt 6 is preferred; Qt 5.15 is still supported. Qt Svg is needed to render
# the tray icons (they are SVG files).
# Force a version with -DONEDRIVE_TRAY_QT_MAJOR=5 (or 6).
set(ONEDRIVE_TRAY_QT_MAJOR "" CACHE STRING "Qt major version to use (5 or 6, empty = autodetect)")
if(ONEDRIVE_TRAY_QT_MAJOR)
    set(QT_VERSION_MAJOR ${ONEDRIVE_TRAY_QT_MAJOR})
else()
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
endif()

if(QT_VERSION_MAJOR EQUAL 5)
    find_package(Qt5 5.15 REQUIRED COMPONENTS Widgets Svg LinguistTools)
else()
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Svg LinguistTools)
endif()
message(STATUS "Building against Qt ${Qt${QT_VERSION_MAJOR}_VERSION}")

option(BUILD_TESTING "Build the unit tests" ON)

# ---------------------------------------------------------------------------
# Core library: the onedrive output parser and process wrapper, kept free of
# any GUI code so they can be unit tested.
# ---------------------------------------------------------------------------
add_library(onedrive_tray_core STATIC
    src/outputparser.cpp
    src/outputparser.h
    src/onedriveprocess.cpp
    src/onedriveprocess.h)
target_include_directories(onedrive_tray_core PUBLIC src)
target_link_libraries(onedrive_tray_core PUBLIC Qt${QT_VERSION_MAJOR}::Core)
target_compile_definitions(onedrive_tray_core PUBLIC
    QT_DISABLE_DEPRECATED_BEFORE=0x050F00)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
configure_file(src/config.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/config.h @ONLY)

add_executable(onedrive_tray
    src/main.cpp
    src/trayapp.cpp
    src/trayapp.h
    src/eventlogwindow.cpp
    src/eventlogwindow.h
    src/settings.cpp
    src/settings.h
    src/iconinfo.cpp
    src/iconinfo.h
    src/morecolors.cpp
    src/morecolors.h
    resources/onedrive_tray.qrc)
target_include_directories(onedrive_tray PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(onedrive_tray PRIVATE onedrive_tray_core Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Svg)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(onedrive_tray_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(onedrive_tray PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Translations: .ts sources live in translations/, the compiled .qm files are
# generated at build time and embedded in the binary under :/i18n.
# ---------------------------------------------------------------------------
file(GLOB TS_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/translations/onedrive_tray_*.ts)

if(QT_VERSION_MAJOR EQUAL 5)
    set_source_files_properties(${TS_FILES} PROPERTIES OUTPUT_LOCATION ${CMAKE_CURRENT_BINARY_DIR}/i18n)
    qt5_add_translation(QM_FILES ${TS_FILES})
    set(I18N_QRC ${CMAKE_CURRENT_BINARY_DIR}/i18n/translations.qrc)
    set(I18N_QRC_CONTENT "<RCC>\n  <qresource prefix=\"/i18n\">\n")
    foreach(qm ${QM_FILES})
        get_filename_component(qm_name ${qm} NAME)
        string(APPEND I18N_QRC_CONTENT "    <file>${qm_name}</file>\n")
    endforeach()
    string(APPEND I18N_QRC_CONTENT "  </qresource>\n</RCC>\n")
    file(GENERATE OUTPUT ${I18N_QRC} CONTENT "${I18N_QRC_CONTENT}")
    set(I18N_RCC ${CMAKE_CURRENT_BINARY_DIR}/i18n/qrc_translations.cpp)
    add_custom_command(
        OUTPUT ${I18N_RCC}
        COMMAND Qt5::rcc --name translations --no-compress --output ${I18N_RCC} ${I18N_QRC}
        DEPENDS ${QM_FILES} ${I18N_QRC}
        COMMENT "Embedding translations")
    set_source_files_properties(${I18N_RCC} PROPERTIES SKIP_AUTOGEN ON)
    target_sources(onedrive_tray PRIVATE ${I18N_RCC})
else()
    qt_add_translations(onedrive_tray
        TS_FILES ${TS_FILES}
        RESOURCE_PREFIX /i18n
        LUPDATE_OPTIONS -locations absolute)
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
install(TARGETS onedrive_tray RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

set(SYSTEMD_USER_UNIT_DIR "" CACHE PATH "Directory for the systemd user unit (default: <prefix>/lib/systemd/user)")
if(NOT SYSTEMD_USER_UNIT_DIR)
    set(SYSTEMD_USER_UNIT_DIR ${CMAKE_INSTALL_PREFIX}/lib/systemd/user)
endif()
configure_file(dist/onedrive_tray.service.in ${CMAKE_CURRENT_BINARY_DIR}/onedrive_tray.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/onedrive_tray.service DESTINATION ${SYSTEMD_USER_UNIT_DIR})

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

cmake_minimum_required(VERSION 3.21)

include(cmake/LpmMetadata.cmake)
project(${LILYGO_UI_CMAKE_PROJECT_NAME} LANGUAGES C CXX)

include(GNUInstallDirs)
include(CTest)
# Match the 50 Hz panel in LVGL, the statically linked SDK, and this application.
if(NOT LILYGO_UI_PLATFORM STREQUAL "k230")
    add_compile_definitions(LV_DEF_REFR_PERIOD=20)
endif()
find_package(LilyGoUI CONFIG REQUIRED)

configure_file(
    cmake/app_identity.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/app_identity.h
    @ONLY)

add_library(lilygo_ui_system_info_core STATIC
    src/pages/inventory/inventory.cpp
    src/pages/inventory/system_probe.cpp
    src/pages/inventory/device_probe.cpp
    src/pages/inventory/spi_probe.cpp
    src/pages/inventory/network_probe.cpp)
target_include_directories(lilygo_ui_system_info_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_compile_options(lilygo_ui_system_info_core PRIVATE
    -Wall -Wextra -Wpedantic)
target_compile_features(lilygo_ui_system_info_core PUBLIC cxx_std_17)

add_library(lilygo_ui_system_info_ui STATIC
    src/app.cpp
    src/components/components.cpp
    src/pages/inventory/inventory_view.cpp
    src/pages/inventory/inventory_view_model.cpp)
target_include_directories(lilygo_ui_system_info_ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_compile_options(lilygo_ui_system_info_ui PRIVATE
    -Wall -Wextra -Wpedantic)
target_link_libraries(lilygo_ui_system_info_ui PUBLIC
    lilygo_ui_system_info_core
    LilyGoUI::Runtime)

add_executable(lilygo_ui_system_info src/main.cpp)
target_compile_options(lilygo_ui_system_info PRIVATE
    -Wall -Wextra -Wpedantic)
target_link_libraries(lilygo_ui_system_info PRIVATE lilygo_ui_system_info_ui)
set_target_properties(lilygo_ui_system_info PROPERTIES
    OUTPUT_NAME "${LILYGO_UI_EXECUTABLE_NAME}")

configure_file(data/launcher.json.in
    ${CMAKE_CURRENT_BINARY_DIR}/${LILYGO_UI_APP_ID}.json @ONLY)
configure_file(data/application.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/${LILYGO_UI_APP_ID}.desktop @ONLY)
configure_file(data/application.metainfo.xml.in
    ${CMAKE_CURRENT_BINARY_DIR}/${LILYGO_UI_APP_ID}.metainfo.xml @ONLY)

install(TARGETS lilygo_ui_system_info
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT app)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${LILYGO_UI_APP_ID}.json
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/launcher/apps
    COMPONENT app)
lilygo_ui_install_launcher_icon(
    "${LILYGO_UI_APP_ID}"
    "${CMAKE_CURRENT_SOURCE_DIR}/${LILYGO_UI_APP_ICON}")
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${LILYGO_UI_APP_ID}.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
    COMPONENT app)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${LILYGO_UI_APP_ID}.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/metainfo
    COMPONENT app)
lilygo_ui_install_font_licenses(
    "${CMAKE_INSTALL_DATAROOTDIR}/doc/${LILYGO_UI_PACKAGE_NAME}"
    app)

if(BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING)
    add_executable(system-info-core-tests tests/test_core.cpp)
    target_compile_options(system-info-core-tests PRIVATE
        -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(system-info-core-tests PRIVATE
        lilygo_ui_system_info_core)
    add_test(NAME system-info-core COMMAND system-info-core-tests)

    add_executable(system-info-spi-tests tests/test_spi.cpp)
    target_compile_options(system-info-spi-tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(system-info-spi-tests PRIVATE lilygo_ui_system_info_core)
    add_test(NAME system-info-spi-lora COMMAND system-info-spi-tests)

    add_executable(system-info-view-model-tests tests/test_view_model.cpp)
    target_compile_options(system-info-view-model-tests PRIVATE
        -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(system-info-view-model-tests PRIVATE
        lilygo_ui_system_info_ui)
    add_test(NAME system-info-view-model COMMAND system-info-view-model-tests)

    add_executable(system-info-render-ui tests/render_ui.cpp)
    target_compile_options(system-info-render-ui PRIVATE
        -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(system-info-render-ui PRIVATE
        lilygo_ui_system_info_ui)
    foreach(viewport IN ITEMS portrait landscape compact)
        if(viewport STREQUAL "portrait")
            set(_width 568)
            set(_height 1232)
        elseif(viewport STREQUAL "compact")
            set(_width 320)
            set(_height 480)
        else()
            set(_width 1232)
            set(_height 568)
        endif()
        add_test(NAME system-info-render-${viewport} COMMAND system-info-render-ui
            ${_width} ${_height}
            ${CMAKE_CURRENT_BINARY_DIR}/system-info-${viewport}.ppm)
    endforeach()
endif()

# New applications have no legacy CM0 package to replace. Add Debian migration
# fields only when this project supersedes an actually published package.
if(LILYGO_UI_TARGET_OS STREQUAL "buildroot")
    set(CPACK_GENERATOR TGZ)
    set(CPACK_PACKAGE_FILE_NAME "${LILYGO_UI_PACKAGE_NAME}-${LILYGO_UI_VERSION}-${LILYGO_UI_PLATFORM}-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
else()
    set(CPACK_GENERATOR DEB)
endif()
set(CPACK_PACKAGE_NAME "${LILYGO_UI_PACKAGE_NAME}")
set(CPACK_PACKAGE_VERSION "${LILYGO_UI_VERSION}")
if(LILYGO_UI_VERSION MATCHES
   "^([0-9]+:)?([0-9]+)\\.([0-9]+)\\.([0-9]+)")
    set(CPACK_PACKAGE_VERSION_MAJOR "${CMAKE_MATCH_2}")
    set(CPACK_PACKAGE_VERSION_MINOR "${CMAKE_MATCH_3}")
    set(CPACK_PACKAGE_VERSION_PATCH "${CMAKE_MATCH_4}")
else()
    set(CPACK_PACKAGE_VERSION_MAJOR 0)
    set(CPACK_PACKAGE_VERSION_MINOR 0)
    set(CPACK_PACKAGE_VERSION_PATCH 0)
endif()
set(CPACK_PACKAGE_CONTACT "${LILYGO_UI_PACKAGE_CONTACT}")
set(CPACK_PACKAGE_VENDOR "${LILYGO_UI_PACKAGE_CONTACT}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${LILYGO_UI_APP_SUMMARY}")
set(CPACK_PACKAGE_HOMEPAGE_URL "${LILYGO_UI_APP_HOMEPAGE}")
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_SET_DESTDIR ON)
set(CPACK_COMPONENTS_ALL app)
set(CPACK_DEBIAN_APP_PACKAGE_NAME "${LILYGO_UI_PACKAGE_NAME}")
set(CPACK_DEBIAN_APP_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_APP_PACKAGE_DEPENDS
    "libc6, libstdc++6, libdrm2, libfreetype6, lilygo-ui-appkit-dev (>= ${LILYGO_UI_MIN_APPKIT_VERSION})")
if(LILYGO_UI_GRAPHICS_DEBIAN_DEPENDS)
    string(APPEND CPACK_DEBIAN_APP_PACKAGE_DEPENDS
        ", ${LILYGO_UI_GRAPHICS_DEBIAN_DEPENDS}")
endif()
set(CPACK_DEBIAN_APP_PACKAGE_SECTION "utils")
if(LILYGO_UI_DEBIAN_ARCHITECTURE)
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE
        "${LILYGO_UI_DEBIAN_ARCHITECTURE}")
elseif(CMAKE_CROSSCOMPILING AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE arm64)
endif()
if("DEB" IN_LIST CPACK_GENERATOR AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    if(NOT COMMAND lilygo_ui_enable_debian_dependencies)
        message(FATAL_ERROR
            "Debian packaging requires an AppKit SDK with automatic runtime dependency analysis. "
            "Update the pinned AppKit or select a compatible SDK with "
            "-DLilyGoUI_DIR=/path/to/cm0-appkit.")
    endif()
    lilygo_ui_enable_debian_dependencies()
    if(CMAKE_CROSSCOMPILING AND CM0_BSP_VERSION STREQUAL "0.1.0" AND
       CPACK_LILYGO_ARCHITECTURE STREQUAL "arm64")
        set(CPACK_SYSTEM_INFO_CM0_DEB_CACHE "${CMAKE_CURRENT_BINARY_DIR}/cm0-deb-cache")
        list(PREPEND CPACK_PRE_BUILD_SCRIPTS
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Cm0PackageSysroot.cmake")
    endif()
endif()
include(CPack)

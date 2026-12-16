# ============================================================
# 🧱 CMake configuration file for the Weaver project
# ------------------------------------------------------------
# This file defines the global project configuration,
# versioning, and build entry point. It delegates
# the actual build logic to mode-specific CMake files.
# ============================================================


# ------------------------------------------------------------
# ✅ Minimum CMake version required
# ------------------------------------------------------------
# Ensures that CMake features introduced in version 3.25 or later
# are available. Using an explicit version prevents compatibility
# issues with older CMake installations.
cmake_minimum_required(VERSION 3.25)


# ------------------------------------------------------------
# 🧰 Vcpkg Toolchain Configuration
# ------------------------------------------------------------
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE OR "${CMAKE_TOOLCHAIN_FILE}" STREQUAL "")
  if(NOT DEFINED ENV{VCPKG_ROOT} OR "$ENV{VCPKG_ROOT}" STREQUAL "")
    message(FATAL_ERROR
      "VCPKG_ROOT environment variable is not set.\n"
      "Please define VCPKG_ROOT to the vcpkg installation directory, or set CMAKE_TOOLCHAIN_FILE "
      "to the path of an existing vcpkg toolchain file."
    )
  endif()

  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "Vcpkg toolchain file" FORCE)
endif()

if(NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
  if(NOT DEFINED ENV{VCPKG_ROOT} OR "$ENV{VCPKG_ROOT}" STREQUAL "")
    message(FATAL_ERROR
      "CMAKE_TOOLCHAIN_FILE is set to '${CMAKE_TOOLCHAIN_FILE}', but the path does not exist.\n"
      "VCPKG_ROOT is not set. Define VCPKG_ROOT to the vcpkg installation directory, or set "
      "CMAKE_TOOLCHAIN_FILE to the path of an existing vcpkg toolchain file."
    )
  else()
    message(FATAL_ERROR
      "CMAKE_TOOLCHAIN_FILE is set to '${CMAKE_TOOLCHAIN_FILE}', but the path does not exist.\n"
      "Please set CMAKE_TOOLCHAIN_FILE to an existing vcpkg toolchain file."
    )
  endif()
endif()


# ------------------------------------------------------------
# 📦 Vcpkg Manifest Feature Configuration
# ------------------------------------------------------------
option(INSTALLER_INCLUDE_R "Include the R library in the installer" OFF)
option(WEAVER_BUILD_UNIT_TESTS "Build Weaver's C++ unit test suite" OFF)
option(WEAVER_BUILD_FUNCTIONAL_TESTS "Enable Weaver's functional test suite" OFF)
option(WEAVER_ENABLE_COVERAGE "Enable GCC source coverage instrumentation" OFF)

set(VCPKG_MANIFEST_FEATURES "")

if(BUILD_APP OR BUILD_BENCHMARKS)
    list(APPEND VCPKG_MANIFEST_FEATURES "app")
    list(APPEND VCPKG_MANIFEST_FEATURES "obstacle-engine")

    if(ENABLE_GUI)
        list(APPEND VCPKG_MANIFEST_FEATURES "gui")
    endif()
endif()

if(BUILD_BENCHMARKS)
    list(APPEND VCPKG_MANIFEST_FEATURES "benchmarks")
endif()

if(BUILD_R_PACKAGES OR INSTALLER_INCLUDE_R)
    list(APPEND VCPKG_MANIFEST_FEATURES "obstacle-engine")
endif()

if(WEAVER_BUILD_UNIT_TESTS)
    list(APPEND VCPKG_MANIFEST_FEATURES "unit-tests")
endif()


# ------------------------------------------------------------
# Create the vcpkg cache directory if it was injected by the preset
# ------------------------------------------------------------
if(DEFINED ENV{VCPKG_DEFAULT_BINARY_CACHE})
    file(MAKE_DIRECTORY "$ENV{VCPKG_DEFAULT_BINARY_CACHE}")
endif()


# ------------------------------------------------------------
# 🕒 Windows-Compatible Version Generation (MSI Compliant)
# ------------------------------------------------------------
string(TIMESTAMP CURRENT_YEAR "%Y")
string(TIMESTAMP CURRENT_MONTH "%m")
string(TIMESTAMP CURRENT_DAY "%d")

# Convert the year to a relative minor value under 256 (e.g., 2026 -> 26)
math(EXPR MAJOR_VER "${CURRENT_YEAR} - 2000")
# Add 0 to strip leading zeros and prevent CMake from interpreting values as octal
math(EXPR MINOR_VER "${CURRENT_MONTH} + 0")
math(EXPR PATCH_VER "${CURRENT_DAY} + 0")

set(PROGRAM_VERSION "${MAJOR_VER}.${MINOR_VER}.${PATCH_VER}")
# Keep the numeric project version convenient for CMake/R metadata, while using
# a zero-padded date version for installer names and per-version directories.
set(PROGRAM_VERSION_PADDED "${MAJOR_VER}.${CURRENT_MONTH}.${CURRENT_DAY}")


# ------------------------------------------------------------
# 🏷️ Define the project
# ------------------------------------------------------------
# The project name is 'Weaver'. The version is defined above,
# and the project uses C++ as its main language.
project(Weaver VERSION ${PROGRAM_VERSION} LANGUAGES CXX)

# Include standard GNU installation directories module
include(GNUInstallDirs)

string(TOUPPER "${PROJECT_NAME}" PROJECT_NAME_UPPER)
string(TOLOWER "${PROJECT_NAME}" PROJECT_NAME_LOWER)
set(WEAVER_CLI_EXECUTABLE_NAME "${PROJECT_NAME}CLI")
set(WEAVER_GUI_EXECUTABLE_NAME "${PROJECT_NAME}GUI")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(WEAVER_CLI_EXECUTABLE_NAME "weaver-cli")
    set(WEAVER_GUI_EXECUTABLE_NAME "weaver-gui")
endif()

if(ENABLE_GUI)
    set(WEAVER_EDITION "Desktop")
    set(GUI_EXE_NAME "${PROJECT_NAME}GUI")
else()
    set(WEAVER_EDITION "Server")
endif()
string(TOLOWER "${WEAVER_EDITION}" WEAVER_EDITION_LOWER)
set(WEAVER_INSTALLER_ID "${PROJECT_NAME}-${PROGRAM_VERSION_PADDED}-${WEAVER_EDITION}")
set(WEAVER_INSTALL_SUBDIR "${PROGRAM_VERSION_PADDED}/${WEAVER_EDITION}")

# Every package installs into its own version/edition tree under the platform
# package root (Program Files/Weaver on Windows, /opt/Weaver on Linux).
set(CMAKE_INSTALL_BINDIR "${WEAVER_INSTALL_SUBDIR}/bin")
set(CMAKE_INSTALL_SBINDIR "${WEAVER_INSTALL_SUBDIR}/sbin")
set(CMAKE_INSTALL_LIBEXECDIR "${WEAVER_INSTALL_SUBDIR}/libexec")
set(CMAKE_INSTALL_SYSCONFDIR "${WEAVER_INSTALL_SUBDIR}/etc")
set(CMAKE_INSTALL_SHAREDSTATEDIR "${WEAVER_INSTALL_SUBDIR}/com")
set(CMAKE_INSTALL_LOCALSTATEDIR "${WEAVER_INSTALL_SUBDIR}/var")
set(CMAKE_INSTALL_LIBDIR "${WEAVER_INSTALL_SUBDIR}/lib")
set(CMAKE_INSTALL_INCLUDEDIR "${WEAVER_INSTALL_SUBDIR}/include")
set(CMAKE_INSTALL_DATAROOTDIR "${WEAVER_INSTALL_SUBDIR}/share")
set(CMAKE_INSTALL_DATADIR "${CMAKE_INSTALL_DATAROOTDIR}")
set(CMAKE_INSTALL_INFODIR "${CMAKE_INSTALL_DATADIR}/info")
set(CMAKE_INSTALL_MANDIR "${CMAKE_INSTALL_DATADIR}/man")
set(CMAKE_INSTALL_DOCDIR "${CMAKE_INSTALL_DATADIR}/doc/${PROJECT_NAME}")

if(UNIX AND NOT APPLE)
    file(RELATIVE_PATH _WEAVER_LIBDIR_FROM_BINDIR
        "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}"
        "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}"
    )
    # Resolve private shared libraries relative to each installed binary.
    set(CMAKE_INSTALL_RPATH "$ORIGIN/${_WEAVER_LIBDIR_FROM_BINDIR}")
endif()

if(MSVC)
    add_compile_options(/MP)
endif()

if(WEAVER_ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        add_compile_options(--coverage -O0 -g -fprofile-abs-path)
        add_link_options(--coverage)
    else()
        message(FATAL_ERROR "WEAVER_ENABLE_COVERAGE requires the GNU C++ compiler.")
    endif()
endif()

# Inject global preprocessor definitions for target binaries
add_compile_definitions(
    DIMENSIONS=2
    ${PROJECT_NAME_UPPER}_PROGRAM_NAME="${PROJECT_NAME}"
    ${PROJECT_NAME_UPPER}_PROGRAM_VERSION="${PROGRAM_VERSION}"
    ${PROJECT_NAME_UPPER}_PROGRAM_VERSION_DISPLAY="${PROGRAM_VERSION_PADDED}"
    ${PROJECT_NAME_UPPER}_PROGRAM_EDITION="${WEAVER_EDITION}"
    ${PROJECT_NAME_UPPER}_SCHEMA_VERSION="${SCHEMA_VERSION}"
    ${PROJECT_NAME_UPPER}_SERIALIZATION_VERSION="${SERIALIZATION_VERSION}"
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(DEBUG)
endif()

if(BUILD_APP OR BUILD_BENCHMARKS OR BUILD_R_PACKAGES OR INSTALLER_INCLUDE_R)
    include(cmake/weaver_shared_targets.cmake)
endif()

include(cmake/weaver_architecture.cmake)
weaver_enable_architecture_check()

include(cmake/weaver_regression.cmake)
weaver_enable_regression_check()

if(WEAVER_BUILD_UNIT_TESTS)
    if(NOT BUILD_APP)
        message(FATAL_ERROR "WEAVER_BUILD_UNIT_TESTS requires BUILD_APP=ON")
    endif()
    enable_testing()
endif()

if(WEAVER_BUILD_FUNCTIONAL_TESTS)
    if(NOT BUILD_APP)
        message(FATAL_ERROR "WEAVER_BUILD_FUNCTIONAL_TESTS requires BUILD_APP=ON")
    endif()
    enable_testing()
endif()

# ------------------------------------------------------------
# 📂 Subdirectory Targets & External Disclosures
# ------------------------------------------------------------
if(BUILD_APP OR BUILD_BENCHMARKS)
    add_subdirectory(src)

    if(WEAVER_BUILD_UNIT_TESTS)
        add_subdirectory(tests/unit)
    endif()

    # Generate third-party open-source attribution notices
    include(cmake/third_party_notices.cmake)
    generate_third_party_notices(
        "${VCPKG_INSTALLED_DIR}" 
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/licenses/bootstrap-icons/LICENSE"
    )
endif()

if(BUILD_APP)
    if(WIN32)
        enable_language(RC)
        set(WEAVER_APP_ICON_RC "${CMAKE_CURRENT_BINARY_DIR}/weaver_app_icon.rc")
        configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/app_icon.rc.in"
            "${WEAVER_APP_ICON_RC}" @ONLY)
    endif()

    # 1. Always include the CLI target (serves as the core simulator foundation)
    add_subdirectory(src/cli)

    if(WEAVER_BUILD_FUNCTIONAL_TESTS)
        add_subdirectory(tests/functional)
    endif()

    # 2. Conditionally append the Graphical User Interface (GUI) target layer
    if(ENABLE_GUI)
        add_subdirectory(src/gui)
    endif()
endif()

if(BUILD_APP)
    install(TARGETS weaver_config_validator weaver_obstacle_engine
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Unspecified
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT Unspecified
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT Unspecified
    )
endif()

if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(BUILD_DOCS)
    add_subdirectory(docs)
endif()

if(BUILD_R_PACKAGES OR INSTALLER_INCLUDE_R)
    add_subdirectory(R)
endif()


# ------------------------------------------------------------
# 🚀 Resource & Asset Installation Rules
# ------------------------------------------------------------
if(BUILD_APP)
 
    # ------------------------------------------------------------
    # 🚀 Resource & Asset Installation Rules
    # ------------------------------------------------------------
 
    # Define configuration path layout depending on the platform
    if(WIN32)
        # CPack's Directory chooser points at the shared Documents\Weaver root;
        # the version and edition are appended inside the installer.
        set(CONFIG_DEST_PATH "AppData/${PROGRAM_VERSION_PADDED}/${WEAVER_EDITION}")
    else()
        set(CONFIG_DEST_PATH "${CMAKE_INSTALL_SYSCONFDIR}/${PROJECT_NAME_LOWER}")
    endif()
 
    # Install the configuration directory (component: Unspecified, always installed)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/config"
            DESTINATION ${CONFIG_DEST_PATH}
            COMPONENT Unspecified
    )
 
    # NOTE: the "RPackages" component (weaverR tarball + dependency installer
    # scripts that install into this version and edition's private R library)
    # is installed by R/weaverR/CMakeLists.txt.
 
    # Define data path layout depending on the platform
    if(WIN32)
        set(DATA_DEST_PATH "AppData/${PROGRAM_VERSION_PADDED}/${WEAVER_EDITION}")
    else()
        set(DATA_DEST_PATH "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME_LOWER}")
    endif()
 
    # Debian packages expose license terms in the standard copyright file.
    if(UNIX AND NOT APPLE)
        install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
            DESTINATION "/usr/share/doc/${PROJECT_NAME_LOWER}-${PROGRAM_VERSION_PADDED}-${WEAVER_EDITION_LOWER}"
            RENAME copyright
            COMPONENT Unspecified
        )
    else()
        install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
            DESTINATION ${CMAKE_INSTALL_DOCDIR}
            COMPONENT Unspecified
        )
    endif()
 
    # Install the README documentation file
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        DESTINATION ${CMAKE_INSTALL_DOCDIR}
        COMPONENT Unspecified
    )
 
    # ------------------------------------------------------------
    # 📦 CPack Distribution Framework
    # ------------------------------------------------------------
    # Package baseline properties
    if(ENABLE_GUI)
        set(WEAVER_PACKAGE_VARIANT "Desktop")
        set(CPACK_PACKAGE_NAME "${PROJECT_NAME} ${WEAVER_PACKAGE_VARIANT}")
    else()
        set(WEAVER_PACKAGE_VARIANT "Server")
        set(CPACK_PACKAGE_NAME "${PROJECT_NAME} ${WEAVER_PACKAGE_VARIANT}")
    endif()
 
    set(CPACK_PACKAGE_VENDOR "${AUTHOR}")
    set(CPACK_PACKAGE_VERSION ${PROGRAM_VERSION_PADDED})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Weaver Simulator")
 
    set(CPACK_PACKAGE_HOMEPAGE_URL ${REPO_URL})
    set(CPACK_PACKAGE_CONTACT ${CONTACT_EMAIL})
 
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
 
    # Extract target host processor architecture
    set(ARCH ${CMAKE_SYSTEM_PROCESSOR})
    if(ARCH MATCHES "^(AMD64|amd64|x86_64|X86_64)$")
        set(ARCH "x64")
    elseif(ARCH MATCHES "^(aarch64|AARCH64|arm64|ARM64)$")
        set(ARCH "arm64")
    endif()
 
    if(WIN32)
        # Standardized layout filename for Windows distributions
        set(CPACK_PACKAGE_FILE_NAME "${PROJECT_NAME}-${WEAVER_PACKAGE_VARIANT}-${PROGRAM_VERSION_PADDED}-Windows-${ARCH}")
 
    elseif(UNIX AND NOT APPLE)
        # On Linux systems, attempt to extract precise distribution details (e.g., "Ubuntu-22.04")
        # by processing the standard /etc/os-release manifest
        set(OS_RELEASE_NAME "Linux")
 
        if(EXISTS "/etc/os-release")
            file(READ "/etc/os-release" OS_RELEASE_CONTENT)
            string(REGEX MATCH "PRETTY_NAME=\"([^\"]+)\"" _ ${OS_RELEASE_CONTENT})
            if(CMAKE_MATCH_1)
                # Replace whitespace occurrences with hyphens (e.g., "Ubuntu 22.04.3 LTS" -> "Ubuntu-22.04.3-LTS")
                string(REPLACE " " "-" OS_RELEASE_NAME "${CMAKE_MATCH_1}")
            endif()
        endif()
 
        # Standardized layout filename for Linux distributions
        set(CPACK_PACKAGE_FILE_NAME "${PROJECT_NAME}-${WEAVER_PACKAGE_VARIANT}-${PROGRAM_VERSION_PADDED}-${OS_RELEASE_NAME}-${ARCH}")
    endif()
 
    # ------------------------------------------------------------
    # 🌳 CPack Components (selectable tree in the installer)
    # ------------------------------------------------------------
    # Component list depends on the build type. "Unspecified" holds the base
    # installer content (config, LICENSE, README, runtime libs) and must
    # always be present. Do NOT override CPACK_COMPONENTS_ALL from package presets.
    set(CPACK_COMPONENTS_ALL Unspecified CLI)
    if(ENABLE_GUI)
        list(APPEND CPACK_COMPONENTS_ALL GUI)
    endif()
    if(INSTALLER_INCLUDE_R)
        list(APPEND CPACK_COMPONENTS_ALL RPackages)
    endif()
 
    # Base component: hidden and mandatory
    set(CPACK_COMPONENT_UNSPECIFIED_HIDDEN   TRUE)
    set(CPACK_COMPONENT_UNSPECIFIED_REQUIRED TRUE)
 
    # CLI: visible but cannot be unchecked
    set(CPACK_COMPONENT_CLI_DISPLAY_NAME "Weaver CLI Tools")
    set(CPACK_COMPONENT_CLI_DESCRIPTION  "Command line interface of the Weaver simulator.")
    set(CPACK_COMPONENT_CLI_REQUIRED     TRUE)
 
    # GUI: optional (only listed when ENABLE_GUI is ON)
    set(CPACK_COMPONENT_GUI_DISPLAY_NAME "Weaver Graphical Interface")
    set(CPACK_COMPONENT_GUI_DESCRIPTION  "Graphical user interface of the Weaver simulator.")
 
    # R packages: the weaverR tarball and installer scripts. weaverR and its
    # dependencies are installed in a private R library for this version/edition.
    # Optional and unchecked by default (remove the DISABLED line to check it by default).
    set(CPACK_COMPONENT_RPACKAGES_DISPLAY_NAME "R packages")

    if(ENABLE_GUI)
        set(_RPKG_DESC "The weaverR package (with a graphical interface).")
    else()
        set(_RPKG_DESC "The weaverR package.")
    endif()
    set(CPACK_COMPONENT_RPACKAGES_DESCRIPTION
        "${_RPKG_DESC} Requires R and internet access to install dependencies not included with R.")

    set(CPACK_COMPONENT_RPACKAGES_DISABLED     FALSE)
 
    # ------------------------------------------------------------
    # Windows Specific CPack Settings (WiX Toolset)
    # ------------------------------------------------------------
    if(WIN32)
        set(CPACK_GENERATOR "WIX")

        add_library(WeaverRSetupCA SHARED
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/weaver_r_setup_ca.cpp")
        target_compile_definitions(WeaverRSetupCA PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
        target_link_libraries(WeaverRSetupCA PRIVATE msi)
        set_target_properties(WeaverRSetupCA PROPERTIES
            PREFIX ""
            OUTPUT_NAME "WeaverRSetupCA"
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

        # Keep the helper's logs scoped to this edition, matching the MSI's
        # separate upgrade and uninstall identity.
        if(TARGET WeaverRSetup)
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/weaver_r_setup_config.h.in"
                "${CMAKE_CURRENT_BINARY_DIR}/weaver_r_setup_config.h"
                @ONLY
            )
            target_include_directories(WeaverRSetup PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        endif()
        if(TARGET WeaverRSetupCA)
            set(WEAVER_R_SETUP_CA_DLL "$<TARGET_FILE:WeaverRSetupCA>")
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/weaver_r_setup_ca.wxs.in"
                "${CMAKE_CURRENT_BINARY_DIR}/weaver_r_setup_ca.wxs.in"
                @ONLY
            )
            file(GENERATE
                OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/weaver_r_setup_ca.wxs"
                INPUT "${CMAKE_CURRENT_BINARY_DIR}/weaver_r_setup_ca.wxs.in"
                CONDITION "$<CONFIG:Release>"
            )
        endif()
 
        # Keep a shared package root; the install destinations below add the
        # version and edition directories under it.
        set(CPACK_PACKAGE_INSTALL_DIRECTORY "${PROJECT_NAME}")
        set(CPACK_WIX_PROGRAM_MENU_FOLDER "${PROJECT_NAME} ${WEAVER_PACKAGE_VARIANT} ${PROGRAM_VERSION_PADDED}")
        string(REPLACE "/" "." _WEAVER_INSTALL_SUBDIR_ID "${WEAVER_INSTALL_SUBDIR}")
        set(WEAVER_CLI_BIN_DIR_ID "CM_DP_CLI.${_WEAVER_INSTALL_SUBDIR_ID}.bin")
        set(WEAVER_R_PAYLOAD_DIR_ID "CM_DP_RPackages.${_WEAVER_INSTALL_SUBDIR_ID}.R")
        set(WEAVER_VERSION_DIR_ID "CM_DP_Unspecified.${PROGRAM_VERSION_PADDED}")
        if(ENABLE_GUI)
            set(WEAVER_DESKTOP_FEATURE "CM_C_GUI")
            set(WEAVER_DESKTOP_BIN_DIR_ID "CM_DP_GUI.${_WEAVER_INSTALL_SUBDIR_ID}.bin")
            set(WEAVER_DESKTOP_EXECUTABLE "${PROJECT_NAME}GUI")
            set(WEAVER_DESKTOP_SHORTCUT_KIND "Simulator")
        else()
            set(WEAVER_DESKTOP_FEATURE "CM_C_CLI")
            set(WEAVER_DESKTOP_BIN_DIR_ID "${WEAVER_CLI_BIN_DIR_ID}")
            set(WEAVER_DESKTOP_EXECUTABLE "${PROJECT_NAME}CLI")
            set(WEAVER_DESKTOP_SHORTCUT_KIND "Terminal")
        endif()

        # Distinct product/upgrade/component identities prevent Windows
        # Installer from treating another version as an upgrade of this one.
        set(_WEAVER_UUID_NAMESPACE "6ba7b810-9dad-11d1-80b4-00c04fd430c8")
        string(UUID CPACK_WIX_PRODUCT_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-product" TYPE SHA1)
        string(UUID CPACK_WIX_UPGRADE_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-upgrade" TYPE SHA1)
        string(UUID WEAVER_SET_PATH_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-path-component" TYPE SHA1)
        string(UUID WEAVER_APPDATA_PATH_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-appdata-component" TYPE SHA1)
        string(UUID WEAVER_REMOVE_R_LOGS_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-r-logs-component" TYPE SHA1)
        string(UUID WEAVER_REMOVE_INSTALL_DIR_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-remove-install-dir-component" TYPE SHA1)
        string(UUID WEAVER_DESKTOP_SHORTCUT_GUID NAMESPACE "${_WEAVER_UUID_NAMESPACE}"
            NAME "${WEAVER_INSTALLER_ID}-desktop-shortcut-component" TYPE SHA1)
        string(TOUPPER "${CPACK_WIX_PRODUCT_GUID}" CPACK_WIX_PRODUCT_GUID)
        string(TOUPPER "${CPACK_WIX_UPGRADE_GUID}" CPACK_WIX_UPGRADE_GUID)
        string(TOUPPER "${WEAVER_SET_PATH_GUID}" WEAVER_SET_PATH_GUID)
        string(TOUPPER "${WEAVER_APPDATA_PATH_GUID}" WEAVER_APPDATA_PATH_GUID)
        string(TOUPPER "${WEAVER_REMOVE_R_LOGS_GUID}" WEAVER_REMOVE_R_LOGS_GUID)
        string(TOUPPER "${WEAVER_REMOVE_INSTALL_DIR_GUID}" WEAVER_REMOVE_INSTALL_DIR_GUID)

        # Component GUIDs are unique per version and edition, matching their
        # distinct target directories in Windows Installer.
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/r_libs.wxs"
            "${CMAKE_CURRENT_BINARY_DIR}/r_libs.wxs"
            @ONLY
        )
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/add_path.wxs"
            "${CMAKE_CURRENT_BINARY_DIR}/add_path.wxs"
            @ONLY
        )
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/desktop_shortcut.wxs.in"
            "${CMAKE_CURRENT_BINARY_DIR}/desktop_shortcut.wxs"
            @ONLY
        )

        # Customize major-upgrade behavior and expose the pre-install notices.
        set(CPACK_WIX_TEMPLATE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/main.wxs.in")
 
        # Generate per-machine MSI so Windows requests elevation correctly
        set(CPACK_WIX_INSTALL_SCOPE "perMachine")
 
        # --- Settings for updating the PATH and custom UI ---
        set(CPACK_WIX_EXTRA_SOURCES
            "${CMAKE_CURRENT_BINARY_DIR}/add_path.wxs"
            "${CMAKE_CURRENT_BINARY_DIR}/desktop_shortcut.wxs"
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/advanced_paths_ui.wxs"
            "${CMAKE_CURRENT_BINARY_DIR}/r_libs.wxs"
            "${CMAKE_CURRENT_BINARY_DIR}/weaver_r_setup_ca.wxs"
        )
 
        # WixUtilExtension provides util:RemoveFolderEx for installer-log cleanup.
        # It is needed by candle and light.
        set(CPACK_WIX_EXTENSIONS        "WixUtilExtension")
        set(CPACK_WIX_CANDLE_EXTENSIONS "WixUtilExtension")
        # DesktopFolder resolves to the common desktop in this per-machine MSI;
        # these ICE checks incorrectly assume it is always a per-user folder.
        set(CPACK_WIX_LIGHT_EXTRA_FLAGS "-sice:ICE38;-sice:ICE43;-sice:ICE57")

        # Use custom advanced UI with separate install and application data paths
        set(CPACK_WIX_UI_REF "WixUI_AdvancedPaths")
 
        # Apply the patch when generating main.wxs
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Windows/wix_patch.xml.in"
            "${CMAKE_CURRENT_BINARY_DIR}/wix_patch.xml"
            @ONLY
        )
 
        set(CPACK_WIX_PATCH_FILE "${CMAKE_CURRENT_BINARY_DIR}/wix_patch.xml")
 
        # Visual Studio runtime redistributables (installed in the default
        # "Unspecified" component) alongside this version and edition.
        set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION "${WEAVER_INSTALL_SUBDIR}/bin")
        include(InstallRequiredSystemLibraries)
 
        find_program(CPACK_WIX_CANDLE_EXECUTABLE
            NAMES candle
            PATHS "$ENV{WIX}bin"
        )
 
        find_program(CPACK_WIX_LIGHT_EXECUTABLE
            NAMES light
            PATHS "$ENV{WIX}bin"
        )
 
        set(CPACK_WIX_LICENSE_RTF "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/License.rtf")

        set(CPACK_WIX_PRODUCT_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/generated/weaver.ico")

        # Start Menu shortcuts. Syntax: "TargetExecutableName" "Display Name"
        # The first field must match the add_executable() target name.
        # The GUI shortcut only exists when the GUI is built.
        set(CPACK_PACKAGE_EXECUTABLES "${PROJECT_NAME}CLI" "${PROJECT_NAME} ${PROGRAM_VERSION_PADDED} Terminal")
        if(ENABLE_GUI)
            list(PREPEND CPACK_PACKAGE_EXECUTABLES "${PROJECT_NAME}GUI" "${PROJECT_NAME} ${PROGRAM_VERSION_PADDED} Simulator")
        endif()
    endif()
 
    # ------------------------------------------------------------
    # Linux Specific CPack Settings (Debian Packaging)
    # ------------------------------------------------------------
    if(UNIX AND NOT APPLE)
        set(CPACK_GENERATOR "DEB")
        set(CPACK_PACKAGING_INSTALL_PREFIX "/opt/${PROJECT_NAME}")

        if(ENABLE_GUI)
            set(WEAVER_DESKTOP_ID "${PROJECT_NAME_LOWER}-${PROGRAM_VERSION_PADDED}-${WEAVER_EDITION_LOWER}")
            set(WEAVER_DESKTOP_FILE "${CMAKE_CURRENT_BINARY_DIR}/${WEAVER_DESKTOP_ID}.desktop")
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/${PROJECT_NAME_LOWER}.desktop.in"
                "${WEAVER_DESKTOP_FILE}"
                @ONLY
            )
            install(FILES "${WEAVER_DESKTOP_FILE}"
                DESTINATION "/usr/share/applications"
                COMPONENT GUI
            )
            install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/source/weaver-icon-small.svg"
                DESTINATION "/usr/share/icons/hicolor/scalable/apps"
                RENAME "${WEAVER_DESKTOP_ID}.svg"
                COMPONENT GUI
            )
            install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/generated/weaver-icon-512.png"
                DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME_LOWER}/icons"
                COMPONENT GUI
            )
        endif()
 
        # Debian Maintainer Details
        set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${AUTHOR} <${CONTACT_EMAIL}>")
 
        # Debian package name
        set(CPACK_DEBIAN_PACKAGE_NAME "${PROJECT_NAME_LOWER}-${PROGRAM_VERSION_PADDED}-${WEAVER_EDITION_LOWER}")
        set(CPACK_DEBIAN_PACKAGE_VERSION "${PROGRAM_VERSION_PADDED}")
 
        set(CPACK_DEBIAN_PACKAGE_LICENSE "MIT")

        # Debian has no component-selection wizard. Emit a core package and,
        # when enabled, separate optional GUI and R integration packages.
        set(CPACK_DEB_COMPONENT_INSTALL ON)
        set(CPACK_COMPONENTS_GROUPING ONE_PER_GROUP)
        set(CPACK_COMPONENT_UNSPECIFIED_GROUP Weaver)
        set(CPACK_COMPONENT_CLI_GROUP Weaver)
        if(ENABLE_GUI)
            set(CPACK_COMPONENT_GUI_GROUP WeaverGUI)
        endif()

        set(CPACK_DEBIAN_WEAVER_PACKAGE_NAME
            "${PROJECT_NAME_LOWER}-${PROGRAM_VERSION_PADDED}-${WEAVER_EDITION_LOWER}")
        set(CPACK_DEBIAN_WEAVER_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}-Core.deb")
        set(CPACK_DEBIAN_WEAVER_DESCRIPTION "Weaver ${WEAVER_EDITION} application")
        set(CPACK_DEBIAN_WEAVER_PACKAGE_DEPENDS "debconf")

        # Encode the numeric version first; prefer Desktop for an equal version.
        string(REPLACE "." ";" _WEAVER_VERSION_COMPONENTS "${PROGRAM_VERSION}")
        list(GET _WEAVER_VERSION_COMPONENTS 0 _WEAVER_VERSION_MAJOR)
        list(GET _WEAVER_VERSION_COMPONENTS 1 _WEAVER_VERSION_MINOR)
        list(GET _WEAVER_VERSION_COMPONENTS 2 _WEAVER_VERSION_PATCH)
        if(WEAVER_EDITION STREQUAL "Desktop")
            set(_WEAVER_EDITION_PRIORITY 1)
        else()
            set(_WEAVER_EDITION_PRIORITY 0)
        endif()
        math(EXPR WEAVER_CLI_ALTERNATIVE_PRIORITY
            "${_WEAVER_VERSION_MAJOR} * 100000 + ${_WEAVER_VERSION_MINOR} * 1000 + ${_WEAVER_VERSION_PATCH} * 10 + ${_WEAVER_EDITION_PRIORITY}"
        )
        set(WEAVER_CLI_ALTERNATIVE_PATH
            "${CPACK_PACKAGING_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/${WEAVER_CLI_EXECUTABLE_NAME}"
        )

        if(ENABLE_GUI)
            set(CPACK_DEBIAN_WEAVERGUI_PACKAGE_NAME
                "${CPACK_DEBIAN_WEAVER_PACKAGE_NAME}-gui")
            set(CPACK_DEBIAN_WEAVERGUI_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}-GUI.deb")
            set(CPACK_DEBIAN_WEAVERGUI_DESCRIPTION "Optional Weaver graphical interface")
            set(CPACK_DEBIAN_WEAVERGUI_PACKAGE_DEPENDS
                "${CPACK_DEBIAN_WEAVER_PACKAGE_NAME} (= ${CPACK_DEBIAN_PACKAGE_VERSION})")
            set(WEAVER_GUI_ALTERNATIVE_PATH
                "${CPACK_PACKAGING_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/${WEAVER_GUI_EXECUTABLE_NAME}")
            set(WEAVER_GUI_ALTERNATIVE_PRIORITY "${WEAVER_CLI_ALTERNATIVE_PRIORITY}")
        endif()

        set(_WEAVER_DEBIAN_CONTROL_DIR "${CMAKE_CURRENT_BINARY_DIR}/debian/weaver")
        file(MAKE_DIRECTORY "${_WEAVER_DEBIAN_CONTROL_DIR}")
        file(READ "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" WEAVER_LICENSE_DEBCONF)
        string(REPLACE "\r\n" "\n" WEAVER_LICENSE_DEBCONF "${WEAVER_LICENSE_DEBCONF}")
        string(REPLACE "\n\n" "\n.\n" WEAVER_LICENSE_DEBCONF "${WEAVER_LICENSE_DEBCONF}")
        string(REPLACE "\n" "\n " WEAVER_LICENSE_DEBCONF "${WEAVER_LICENSE_DEBCONF}")
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-license-config.in"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/config"
            @ONLY NEWLINE_STYLE UNIX
        )
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-license-templates.in"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/templates"
            @ONLY NEWLINE_STYLE UNIX
        )
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-license-preinst.in"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/preinst"
            @ONLY NEWLINE_STYLE UNIX
        )
        set(WEAVER_ALTERNATIVE_NAME weaver-cli)
        set(WEAVER_ALTERNATIVE_PATH "${WEAVER_CLI_ALTERNATIVE_PATH}")
        set(WEAVER_ALTERNATIVE_PRIORITY "${WEAVER_CLI_ALTERNATIVE_PRIORITY}")
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-alternative-postinst.in"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/postinst"
            @ONLY NEWLINE_STYLE UNIX
        )
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-alternative-prerm.in"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/prerm"
            @ONLY NEWLINE_STYLE UNIX
        )
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-license-postrm.in"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/postrm"
            @ONLY NEWLINE_STYLE UNIX
        )
        set(CPACK_DEBIAN_WEAVER_PACKAGE_CONTROL_EXTRA
            "${_WEAVER_DEBIAN_CONTROL_DIR}/config"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/templates"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/preinst"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/postinst"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/prerm"
            "${_WEAVER_DEBIAN_CONTROL_DIR}/postrm"
        )
        set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION TRUE)

        if(ENABLE_GUI)
            set(_WEAVER_GUI_DEBIAN_CONTROL_DIR "${CMAKE_CURRENT_BINARY_DIR}/debian/weavergui")
            file(MAKE_DIRECTORY "${_WEAVER_GUI_DEBIAN_CONTROL_DIR}")
            set(WEAVER_ALTERNATIVE_NAME weaver-gui)
            set(WEAVER_ALTERNATIVE_PATH "${WEAVER_GUI_ALTERNATIVE_PATH}")
            set(WEAVER_ALTERNATIVE_PRIORITY "${WEAVER_GUI_ALTERNATIVE_PRIORITY}")
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-alternative-postinst.in"
                "${_WEAVER_GUI_DEBIAN_CONTROL_DIR}/postinst"
                @ONLY NEWLINE_STYLE UNIX
            )
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/weaver-alternative-prerm.in"
                "${_WEAVER_GUI_DEBIAN_CONTROL_DIR}/prerm"
                @ONLY NEWLINE_STYLE UNIX
            )
            set(CPACK_DEBIAN_WEAVERGUI_PACKAGE_CONTROL_EXTRA
                "${_WEAVER_GUI_DEBIAN_CONTROL_DIR}/postinst"
                "${_WEAVER_GUI_DEBIAN_CONTROL_DIR}/prerm"
            )
        endif()

        if(INSTALLER_INCLUDE_R)
            set(CPACK_COMPONENT_RPACKAGES_GROUP RIntegration)
            set(CPACK_DEBIAN_RINTEGRATION_PACKAGE_NAME
                "${CPACK_DEBIAN_WEAVER_PACKAGE_NAME}-r")
            set(CPACK_DEBIAN_RINTEGRATION_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}-R.deb")
            if(ENABLE_GUI)
                set(CPACK_DEBIAN_RINTEGRATION_DESCRIPTION
                    "Optional R integration with the Shiny tool hub and GUI modules")
            else()
                set(CPACK_DEBIAN_RINTEGRATION_DESCRIPTION
                    "Optional headless R integration without the Shiny web hub")
            endif()
            set(CPACK_DEBIAN_RINTEGRATION_PACKAGE_DEPENDS
                "${CPACK_DEBIAN_WEAVER_PACKAGE_NAME} (= ${CPACK_DEBIAN_PACKAGE_VERSION}), r-base-dev, pkg-config, libcurl4-openssl-dev, libuv1-dev, libssl-dev, libfontconfig1-dev, libharfbuzz-dev, libfribidi-dev, libfreetype-dev | libfreetype6-dev"
            )

            # Keep payload and library paths in sync with R/weaverR/CMakeLists.txt.
            set(WEAVER_R_PAYLOAD_DIR "${CPACK_PACKAGING_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME_LOWER}/R")
            set(WEAVER_R_LIBRARY_DIR "${CPACK_PACKAGING_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/R")
            set(_WEAVER_R_DEBIAN_CONTROL_DIR "${CMAKE_CURRENT_BINARY_DIR}/debian/rpackages")
            file(MAKE_DIRECTORY "${_WEAVER_R_DEBIAN_CONTROL_DIR}")
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/postinst.in"
                "${_WEAVER_R_DEBIAN_CONTROL_DIR}/postinst"
                @ONLY NEWLINE_STYLE UNIX
            )
            configure_file(
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/res/Linux/postrm.in"
                "${_WEAVER_R_DEBIAN_CONTROL_DIR}/postrm"
                @ONLY NEWLINE_STYLE UNIX
            )
            set(CPACK_DEBIAN_RINTEGRATION_PACKAGE_CONTROL_EXTRA
                "${_WEAVER_R_DEBIAN_CONTROL_DIR}/postinst"
                "${_WEAVER_R_DEBIAN_CONTROL_DIR}/postrm"
            )
        endif()
    endif()
 
    # Load CPack Engine (must remain at the absolute end of the BUILD_APP block)
    include(CPack)
endif()

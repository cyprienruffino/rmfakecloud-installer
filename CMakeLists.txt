cmake_minimum_required(VERSION 3.16)
project(rmfakecloud-installer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# appload.h, AppLoad's backend protocol, from xochitl-helpers: its source in
# XOCHITL_HELPERS (the Nix package gives it), or fetched at this revision
if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)   # FetchContent_Populate, for headers only
endif()
if(NOT XOCHITL_HELPERS)
    include(FetchContent)
    FetchContent_Declare(xochitl-helpers
        GIT_REPOSITORY https://github.com/cyprienruffino/xochitl-helpers.git
        GIT_TAG 66f0e1b39391c38788ea183a4c4359db2cc2ca84)
    FetchContent_Populate(xochitl-helpers)
    set(XOCHITL_HELPERS ${xochitl-helpers_SOURCE_DIR})
endif()

# The backend, started by AppLoad as backend/entry
add_executable(entry backend/main.cpp)
target_include_directories(entry PRIVATE ${XOCHITL_HELPERS}/backend)

# The frontend, packed into resources.rcc
find_program(RCC_EXECUTABLE NAMES rcc REQUIRED)
file(GLOB QML_FILES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/ui/*)
add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/resources.rcc
    COMMAND ${RCC_EXECUTABLE} --binary -o ${CMAKE_BINARY_DIR}/resources.rcc ${CMAKE_SOURCE_DIR}/application.qrc
    DEPENDS ${CMAKE_SOURCE_DIR}/application.qrc ${QML_FILES}
)
add_custom_target(resources ALL DEPENDS ${CMAKE_BINARY_DIR}/resources.rcc)

install(TARGETS entry DESTINATION backend)

# The script doing the work, backend/rmfakecloud-installer, run by the backend or over SSH:
# with the tablet's own shell and tools by default (the Nix package gives
# its own)
set(SCRIPT_SHELL /bin/bash CACHE STRING "The script's shell")
set(RUNTIME_PATH /usr/bin:/bin:/usr/sbin:/sbin CACHE STRING "The script's PATH, before the system's")
file(READ ${CMAKE_SOURCE_DIR}/rmfakecloud-installer.sh SCRIPT)
string(REPLACE "@runtimePath@" "${RUNTIME_PATH}" SCRIPT "${SCRIPT}")
file(WRITE ${CMAKE_BINARY_DIR}/rmfakecloud-installer "#!${SCRIPT_SHELL}\n${SCRIPT}")
install(PROGRAMS ${CMAKE_BINARY_DIR}/rmfakecloud-installer DESTINATION backend)
install(FILES lib.sh DESTINATION backend)
install(FILES manifest.json icon.png ${CMAKE_BINARY_DIR}/resources.rcc DESTINATION .)

# rmfakecloud-proxy, a static binary (proxy.nix; the flake's proxy package)
set(RMFAKECLOUD_PROXY "" CACHE FILEPATH "The rmfakecloud-proxy binary to ship")
if(RMFAKECLOUD_PROXY)
    install(PROGRAMS ${RMFAKECLOUD_PROXY} DESTINATION backend RENAME rmfakecloud-proxy)
endif()

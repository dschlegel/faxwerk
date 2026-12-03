cmake_minimum_required(VERSION 3.21)

project(FaxProgramm
    VERSION 0.2.0
    DESCRIPTION "Send PDF documents as fax through a SIP-capable home router"
    LANGUAGES C CXX)

set(FAXPROGRAMM_PRODUCT_NAME "FaxProgramm" CACHE STRING
    "Product name shown to users (must not contain third-party trademarks)")
string(TOUPPER "${FAXPROGRAMM_PRODUCT_NAME}" _faxprogramm_name_upper)
if(_faxprogramm_name_upper MATCHES "FRITZ")
    message(FATAL_ERROR "FAXPROGRAMM_PRODUCT_NAME must not contain the trademark 'FRITZ'.")
endif()

option(FAXPROGRAMM_BUILD_TESTS "Build the unit and integration tests" ON)
option(FAXPROGRAMM_BUILD_GUI "Build the desktop application" ON)
option(FAXPROGRAMM_WERROR "Treat compiler warnings as errors" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Network Gui Pdf)
find_package(TIFF REQUIRED)
find_package(SpanDSP REQUIRED)
include(SpanDspApi)

# Passwords go into the keychain of the operating system with QtKeychain
# (Windows Credential Manager, macOS Keychain, Secret Service or KWallet on
# Linux). Without it they are stored in the INI file.
set(FAXPROGRAMM_KEYCHAIN "AUTO" CACHE STRING
    "Store passwords in the system keychain with QtKeychain (AUTO, ON, OFF)")
set_property(CACHE FAXPROGRAMM_KEYCHAIN PROPERTY STRINGS AUTO ON OFF)
set(FAXPROGRAMM_HAVE_KEYCHAIN OFF)
if(NOT FAXPROGRAMM_KEYCHAIN STREQUAL "OFF")
    find_package(Qt6Keychain CONFIG QUIET)
    if(Qt6Keychain_FOUND)
        set(FAXPROGRAMM_HAVE_KEYCHAIN ON)
    elseif(FAXPROGRAMM_KEYCHAIN STREQUAL "ON")
        message(FATAL_ERROR "QtKeychain for Qt 6 not found (FAXPROGRAMM_KEYCHAIN=ON)")
    endif()
endif()

function(faxprogramm_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        if(FAXPROGRAMM_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(FAXPROGRAMM_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

add_subdirectory(src/core)
add_subdirectory(src/cli)
if(FAXPROGRAMM_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    add_subdirectory(src/gui)
endif()

if(FAXPROGRAMM_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

message(STATUS "Product name:   ${FAXPROGRAMM_PRODUCT_NAME}")
message(STATUS "spandsp:        ${SpanDSP_LIBRARY} (version ${SpanDSP_VERSION})")
if(FAXPROGRAMM_HAVE_KEYCHAIN)
    message(STATUS "Passwords:      system keychain (QtKeychain ${Qt6Keychain_VERSION})")
else()
    message(STATUS "Passwords:      INI file (QtKeychain not used)")
endif()

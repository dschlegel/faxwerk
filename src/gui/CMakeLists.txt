# Everything except main.cpp lives in a library so that tests can link it.
add_library(faxprogramm_gui_lib STATIC
    AppImageUpdater.cpp
    AppImageUpdater.h
    AppSettings.cpp
    AppSettings.h
    ComposePage.cpp
    ComposePage.h
    Contacts.cpp
    Contacts.h
    ContactsPage.cpp
    ContactsPage.h
    FritzPhonebook.cpp
    FritzPhonebook.h
    GitHubReleaseUpdater.cpp
    GitHubReleaseUpdater.h
    Journal.cpp
    Journal.h
    JournalPage.cpp
    JournalPage.h
    LocationProbe.cpp
    LocationProbe.h
    MainWindow.cpp
    MainWindow.h
    Messages.cpp
    Messages.h
    SendReport.cpp
    SendReport.h
    SendingPage.cpp
    SendingPage.h
    SetupPage.cpp
    SetupPage.h
    Theme.cpp
    Theme.h
    UpdateService.cpp
    UpdateService.h
    Widgets.cpp
    Widgets.h
)

qt_add_resources(faxprogramm_gui_lib "faxprogramm_gui_resources"
    PREFIX "/faxprogramm"
    BASE resources
    FILES resources/faxprogramm.qss resources/colors.ini)

target_include_directories(faxprogramm_gui_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(faxprogramm_gui_lib PUBLIC faxprogramm_core Qt6::Widgets)
target_compile_definitions(faxprogramm_gui_lib PRIVATE QT_NO_CAST_FROM_ASCII)
faxprogramm_set_warnings(faxprogramm_gui_lib)

# Windows and macOS look for updates in the latest GitHub release of this
# repository (GitHubReleaseUpdater). Empty: no update check.
set(FAXPROGRAMM_UPDATE_REPOSITORY "dschlegel/faxprogramm" CACHE STRING
    "GitHub repository (owner/name) whose releases the desktop app offers as updates")
target_compile_definitions(faxprogramm_gui_lib PRIVATE FAXPROGRAMM_UPDATE_REPOSITORY="${FAXPROGRAMM_UPDATE_REPOSITORY}")

# Self-update of the Linux AppImage with libappimageupdate (AppImageUpdate
# project). The dev container builds it into /usr/local; see
# .devcontainer/Dockerfile.
if(UNIX AND NOT APPLE)
    set(FAXPROGRAMM_APPIMAGEUPDATE "AUTO" CACHE STRING
        "Update the AppImage from inside the app with libappimageupdate (AUTO, ON, OFF)")
    set_property(CACHE FAXPROGRAMM_APPIMAGEUPDATE PROPERTY STRINGS AUTO ON OFF)
    if(NOT FAXPROGRAMM_APPIMAGEUPDATE STREQUAL "OFF")
        find_path(AppImageUpdate_INCLUDE_DIR appimage/update.h)
        find_library(AppImageUpdate_LIBRARY NAMES appimageupdate)
        if(AppImageUpdate_INCLUDE_DIR AND AppImageUpdate_LIBRARY)
            target_include_directories(faxprogramm_gui_lib SYSTEM PRIVATE "${AppImageUpdate_INCLUDE_DIR}")
            target_link_libraries(faxprogramm_gui_lib PUBLIC "${AppImageUpdate_LIBRARY}")
            target_compile_definitions(faxprogramm_gui_lib PRIVATE FAXPROGRAMM_HAVE_APPIMAGEUPDATE)
            message(STATUS "libappimageupdate: ${AppImageUpdate_LIBRARY}")
        elseif(FAXPROGRAMM_APPIMAGEUPDATE STREQUAL "ON")
            message(FATAL_ERROR "libappimageupdate not found (FAXPROGRAMM_APPIMAGEUPDATE=ON)")
        else()
            message(STATUS "libappimageupdate: not found, building without AppImage self-update")
        endif()
    endif()
endif()

add_executable(faxprogramm_gui WIN32 MACOSX_BUNDLE main.cpp)
# macOS gets "FaxProgramm.app". Elsewhere the GUI is "faxprogramm-gui", because
# "FaxProgramm.exe" and the CLI's "faxprogramm.exe" would collide in one Windows folder.
if(APPLE)
    set(_faxprogramm_gui_name "${FAXPROGRAMM_PRODUCT_NAME}")
else()
    set(_faxprogramm_gui_name "faxprogramm-gui")
endif()
set_target_properties(faxprogramm_gui PROPERTIES
    OUTPUT_NAME "${_faxprogramm_gui_name}"
    MACOSX_BUNDLE_BUNDLE_NAME "${FAXPROGRAMM_PRODUCT_NAME}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
target_link_libraries(faxprogramm_gui PRIVATE faxprogramm_gui_lib)
target_compile_definitions(faxprogramm_gui PRIVATE QT_NO_CAST_FROM_ASCII)
faxprogramm_set_warnings(faxprogramm_gui)

if(WIN32)
    # Icon and version information of faxprogramm-gui.exe.
    set(FAXPROGRAMM_ICO "${PROJECT_SOURCE_DIR}/packaging/windows/faxprogramm.ico")
    configure_file("${PROJECT_SOURCE_DIR}/packaging/windows/faxprogramm.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/faxprogramm.rc" @ONLY)
    target_sources(faxprogramm_gui PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/faxprogramm.rc")
endif()

if(APPLE)
    set(FAXPROGRAMM_BUNDLE_ID "org.faxprogramm.FaxProgramm" CACHE STRING "macOS bundle identifier of the desktop app")

    # faxprogramm.icns from the 1024 px PNG, with the tools every Mac has.
    set(_png "${PROJECT_SOURCE_DIR}/packaging/icons/faxprogramm-1024.png")
    set(_iconset "${CMAKE_CURRENT_BINARY_DIR}/faxprogramm.iconset")
    set(_icns "${CMAKE_CURRENT_BINARY_DIR}/faxprogramm.icns")
    set(_icon_commands COMMAND "${CMAKE_COMMAND}" -E make_directory "${_iconset}")
    foreach(_size 16 32 128 256 512)
        math(EXPR _double "${_size} * 2")
        list(APPEND _icon_commands
            COMMAND sips -z ${_size} ${_size} "${_png}" --out "${_iconset}/icon_${_size}x${_size}.png"
            COMMAND sips -z ${_double} ${_double} "${_png}" --out "${_iconset}/icon_${_size}x${_size}@2x.png")
    endforeach()
    add_custom_command(OUTPUT "${_icns}"
        ${_icon_commands}
        COMMAND iconutil -c icns "${_iconset}" -o "${_icns}"
        DEPENDS "${_png}"
        COMMENT "Creating faxprogramm.icns"
        VERBATIM)
    target_sources(faxprogramm_gui PRIVATE "${_icns}")
    set_source_files_properties("${_icns}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

    set_target_properties(faxprogramm_gui PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/packaging/macos/Info.plist.in"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${FAXPROGRAMM_BUNDLE_ID}"
        MACOSX_BUNDLE_ICON_FILE faxprogramm.icns)
endif()

install(TARGETS faxprogramm_gui
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .)

if(UNIX AND NOT APPLE)
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/faxprogramm.desktop"
        DESTINATION share/applications)
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/faxprogramm.svg"
        DESTINATION share/icons/hicolor/scalable/apps)
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/faxprogramm-256.png"
        DESTINATION share/icons/hicolor/256x256/apps
        RENAME faxprogramm.png)
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" DESTINATION share/doc/faxprogramm)
endif()

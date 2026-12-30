set(QV2RAY_UI_COMMON_BASEDIR ${CMAKE_SOURCE_DIR}/src/ui/common)
add_definitions(-DQAPPLICATION_CLASS=QApplication)

set(QV2RAY_UI_COMMON_SOURCES
    # Common Utils
    ${QV2RAY_UI_COMMON_BASEDIR}/QRCodeHelper.cpp
    ${QV2RAY_UI_COMMON_BASEDIR}/QRCodeHelper.hpp
    ${QV2RAY_UI_COMMON_BASEDIR}/autolaunch/QvAutoLaunch.hpp
    ${QV2RAY_UI_COMMON_BASEDIR}/LogHighlighter.hpp
    ${QV2RAY_UI_COMMON_BASEDIR}/LogHighlighter.cpp
    # Message bus
    ${QV2RAY_UI_COMMON_BASEDIR}/QvMessageBus.hpp
    ${QV2RAY_UI_COMMON_BASEDIR}/QvMessageBus.cpp
    #
    ${QV2RAY_UI_COMMON_BASEDIR}/darkmode/DarkmodeDetector.cpp
    ${QV2RAY_UI_COMMON_BASEDIR}/darkmode/DarkmodeDetector.hpp
    #
    ${QV2RAY_UI_COMMON_BASEDIR}/speedchart/speedwidget.cpp
    ${QV2RAY_UI_COMMON_BASEDIR}/speedchart/speedwidget.hpp
    )

if(APPLE)
    enable_language(OBJCXX)
    set(QV2RAY_AUTOLAUNCH_SOURCE ${QV2RAY_UI_COMMON_BASEDIR}/autolaunch/QvAutoLaunch_macos.mm)
    # Not worth another precompiled header.
    set_source_files_properties(${QV2RAY_AUTOLAUNCH_SOURCE} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    list(APPEND QV2RAY_UI_COMMON_SOURCES ${QV2RAY_AUTOLAUNCH_SOURCE})
else()
    list(APPEND QV2RAY_UI_COMMON_SOURCES ${QV2RAY_UI_COMMON_BASEDIR}/autolaunch/QvAutoLaunch.cpp)
endif()

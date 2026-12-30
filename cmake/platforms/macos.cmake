find_package(Iconv REQUIRED)
find_library(CARBON NAMES Carbon)
find_library(COCOA NAMES Cocoa)
find_library(SECURITY NAMES Security)
find_library(SERVICE_MANAGEMENT NAMES ServiceManagement)

target_link_libraries(qv2ray PUBLIC
    Iconv::Iconv
    ${CARBON}
    ${COCOA}
    ${SECURITY}
    ${SERVICE_MANAGEMENT}
    )
target_include_directories(qv2ray PRIVATE
    ${Iconv_INCLUDE_DIR}
    )

set(MACOSX_ICON "${CMAKE_SOURCE_DIR}/assets/icons/qv2ray.icns")
set(MACOSX_PLIST "${CMAKE_SOURCE_DIR}/assets/MacOSXBundleInfo.plist.in")

if(CMAKE_OSX_DEPLOYMENT_TARGET)
    set(QV2RAY_PLIST_MINIMUM_SYSTEM "<key>LSMinimumSystemVersion</key>
	<string>${CMAKE_OSX_DEPLOYMENT_TARGET}</string>")
endif()

set_source_files_properties(${QV2RAY_QM_FILES}
    PROPERTIES
    MACOSX_PACKAGE_LOCATION Resources/lang
    )

target_sources(qv2ray PRIVATE
    ${MACOSX_ICON}
    )

set_target_properties(qv2ray
    PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST ${MACOSX_PLIST}
    MACOSX_BUNDLE_BUNDLE_NAME "Qv2ray"
    MACOSX_BUNDLE_BUNDLE_VERSION ${QV2RAY_VERSION_STRING}
    MACOSX_BUNDLE_COPYRIGHT "Copyright (c) 2019-2021 Qv2ray Development Group"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.github.qv2ray"
    MACOSX_BUNDLE_ICON_FILE "qv2ray.icns"
    MACOSX_BUNDLE_INFO_STRING "Created by Qv2ray Workgroup"
    MACOSX_BUNDLE_LONG_VERSION_STRING ${QV2RAY_VERSION_STRING}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${QV2RAY_VERSION_STRING}
    RESOURCE ${MACOSX_ICON}
    )

# Destination paths below are relative to ${CMAKE_INSTALL_PREFIX}
install(TARGETS qv2ray
    BUNDLE  DESTINATION .   COMPONENT Runtime
    RUNTIME DESTINATION bin COMPONENT Runtime
    )

set(QV2RAY_BUNDLED_CORE_DIR "" CACHE PATH "Directory with the xray executable, geoip.dat, geosite.dat and LICENSE to bundle")
if(QV2RAY_BUNDLED_CORE_DIR)
    install(PROGRAMS "${QV2RAY_BUNDLED_CORE_DIR}/xray"
        DESTINATION qv2ray.app/Contents/Resources/vcore COMPONENT Runtime)
    install(FILES
        "${QV2RAY_BUNDLED_CORE_DIR}/geoip.dat"
        "${QV2RAY_BUNDLED_CORE_DIR}/geosite.dat"
        "${QV2RAY_BUNDLED_CORE_DIR}/LICENSE"
        DESTINATION qv2ray.app/Contents/Resources/vcore COMPONENT Runtime)
endif()

include(cmake/deployment.cmake)

if(QV2RAY_AUTO_DEPLOY)
    # Let macdeployqt resolve the Qt frameworks through the rpath.
    # It replaces this rpath with one inside the bundle.
    set_target_properties(qv2ray PROPERTIES INSTALL_RPATH_USE_LINK_PATH TRUE)

    get_target_property(QV2RAY_QMAKE_EXECUTABLE ${QV_QT_LIBNAME}::qmake IMPORTED_LOCATION)
    get_filename_component(QV2RAY_QT_BIN_DIR "${QV2RAY_QMAKE_EXECUTABLE}" DIRECTORY)
    find_program(MACDEPLOYQT_EXECUTABLE macdeployqt HINTS "${QV2RAY_QT_BIN_DIR}" REQUIRED)

    # Apple Silicon refuses to run code without a valid signature, and macdeployqt modifies
    # the binaries, so an ad-hoc signature must be applied as the very last step.
    # Plugins and the core are in Resources, where "codesign --deep" doesn't look for code.
    install(CODE "
        set(QV2RAY_APP \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/qv2ray.app\")
        function(qv2ray_run)
            execute_process(COMMAND \${ARGV} RESULT_VARIABLE result)
            if(NOT result EQUAL 0)
                message(FATAL_ERROR \"Command failed (\${result}): \${ARGV}\")
            endif()
        endfunction()
        qv2ray_run(\"${MACDEPLOYQT_EXECUTABLE}\" \"\${QV2RAY_APP}\" -verbose=1)
        file(GLOB QV2RAY_BUNDLED_PLUGINS \"\${QV2RAY_APP}/Contents/Resources/plugins/*\")
        file(GLOB QV2RAY_BUNDLED_CORE \"\${QV2RAY_APP}/Contents/Resources/vcore/xray\")
        foreach(code \${QV2RAY_BUNDLED_PLUGINS} \${QV2RAY_BUNDLED_CORE})
            qv2ray_run(codesign --force --sign - \"\${code}\")
        endforeach()
        qv2ray_run(codesign --force --deep --sign - \"\${QV2RAY_APP}\")
        " COMPONENT Runtime)
endif()

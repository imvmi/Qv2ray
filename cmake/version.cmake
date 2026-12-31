# The version comes from the Git tag, for example v2.8.0 or v2.8.0-beta.1.
# CI passes the tag and a build number. Other builds use the latest tag before the current commit.
set(_version_regex "^v([0-9]+)\\.([0-9]+)\\.([0-9]+)(-[0-9A-Za-z.-]+)?$")

if(DEFINED ENV{_QV2RAY_VERSION_TAG_})
    set(_version_tag "$ENV{_QV2RAY_VERSION_TAG_}")
    if(NOT _version_tag MATCHES "${_version_regex}")
        message(FATAL_ERROR "_QV2RAY_VERSION_TAG_ is \"${_version_tag}\", expected something like v2.8.0 or v2.8.0-beta.1.")
    endif()
elseif(EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
        COMMAND git describe --tags --abbrev=0 --match "v[0-9]*"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE _version_tag
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
        )
endif()

if(NOT "${_version_tag}" MATCHES "${_version_regex}")
    message(STATUS "No version tag found, using 0.0.0. Fetch the tags, or set _QV2RAY_VERSION_TAG_.")
    set(_version_tag "v0.0.0")
endif()

string(REGEX REPLACE "^v" "" QV2RAY_VERSION_STRING "${_version_tag}")

# A starting app compares this with the running one, to offer switching to a newer build.
set(QV2RAY_BUILD_VERSION 0)
if(DEFINED ENV{_QV2RAY_BUILD_NUMBER_})
    set(QV2RAY_BUILD_VERSION "$ENV{_QV2RAY_BUILD_NUMBER_}")
    if(NOT QV2RAY_BUILD_VERSION MATCHES "^[0-9]+$")
        message(FATAL_ERROR "_QV2RAY_BUILD_NUMBER_ is \"${QV2RAY_BUILD_VERSION}\", expected a number.")
    endif()
endif()

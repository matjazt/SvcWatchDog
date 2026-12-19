cmake_minimum_required(VERSION 3.24)

# Static CRT (/MT, /MTd). Must match the vcpkg triplet (x64-windows-static, see CMakePresets.json).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(SvcWatchDog LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Release is optimized for size (CMake's default would be /O2)
set(CMAKE_CXX_FLAGS_RELEASE "/O1 /DNDEBUG")

# Libraries come from vcpkg (see vcpkg.json)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(botan CONFIG REQUIRED)
find_package(CURL REQUIRED)

# Botan's CMake config knows only the release library, so Debug has to be pointed to the debug one
get_target_property(BOTAN_LIB botan::botan-static IMPORTED_LOCATION)
cmake_path(GET BOTAN_LIB FILENAME BOTAN_LIB_NAME)
set_target_properties(botan::botan-static PROPERTIES
    IMPORTED_LOCATION_DEBUG "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/lib/${BOTAN_LIB_NAME}"
)

# The list is explicit on purpose: Source/ also holds shared files which are not part of this executable.
add_executable(SvcWatchDog
    Source/CryptoTools/CryptoTools.cpp
    Source/Email/EmailSender.cpp
    Source/JsonConfig/JsonConfig.cpp
    Source/JsonConfig/JsonProtector.cpp
    Source/Logger/Logger.cpp
    Source/Logger/LoggerEmailPlugin.cpp
    Source/Rest/RestClient.cpp
    Source/SimpleTools/SimpleCrypto.cpp
    Source/SimpleTools/SimpleTools.cpp
    Source/SimpleTools/SyncEvent.cpp
    Source/SvcWatchDog/Main.cpp
    Source/SvcWatchDog/SvcWatchDog.cpp
    Source/Test/SyncEventTest.cpp
    Include/SvcWatchDog/SvcWatchDog.rc
)

target_include_directories(SvcWatchDog PRIVATE Include)

target_compile_definitions(SvcWatchDog PRIVATE
    WIN32
    _CONSOLE
    _CRT_SECURE_NO_DEPRECATE
    _WINSOCK_DEPRECATED_NO_WARNINGS
    "$<$<CONFIG:Debug>:_DEBUG;_CRTDBG_MAP_ALLOC>"
)

target_compile_options(SvcWatchDog PRIVATE
    /W4 /WX             # warning level 4, warnings are errors
    /utf-8
    /Zc:preprocessor    # standard conforming preprocessor
    /MP                 # compile source files in parallel
)

target_link_libraries(SvcWatchDog PRIVATE
    nlohmann_json::nlohmann_json
    botan::botan-static
    CURL::libcurl
    bcrypt iphlpapi secur32 ws2_32 crypt32
)

target_link_options(SvcWatchDog PRIVATE
    /INCREMENTAL:NO
    "$<$<CONFIG:Release>:/OPT:REF;/OPT:ICF>"
)

# SvcWatchDog reads <exe name>.json from the folder of the executable
add_custom_command(TARGET SvcWatchDog POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/SvcWatchDog.json" "$<TARGET_FILE_DIR:SvcWatchDog>"
)

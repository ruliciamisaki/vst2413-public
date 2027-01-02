cmake_minimum_required(VERSION 3.25)
project(vst2413 VERSION 2.2.0 LANGUAGES C CXX)

if (NOT WIN32)
    message(FATAL_ERROR "VST2413 is Windows only: its editors are native Win32 views.")
endif()

# The SDK is intentionally not tracked in this repository.  Point this cache
# variable at a VST 3 SDK checkout, or let scripts/build-windows.ps1 create the
# documented local checkout under third_party/vst3sdk.
set(VST3_SDK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vst3sdk" CACHE PATH
    "Path to a Steinberg VST 3 SDK checkout")
if (NOT EXISTS "${VST3_SDK_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR
        "VST 3 SDK was not found at '${VST3_SDK_ROOT}'. See docs/BUILD.md or run scripts/build-windows.ps1 -BootstrapSdk.")
endif()

# Link the C++ runtime into the plug-ins so that users need no Visual C++ redistributable.
# The SDK adds its own runtime option to its targets, so switch that as well.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(SMTG_USE_STATIC_CRT ON CACHE BOOL "" FORCE)

# Keep SDK examples and VSTGUI out of the product build. The editors do not use VSTGUI.
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
add_subdirectory("${VST3_SDK_ROOT}" "${CMAKE_BINARY_DIR}/vst3sdk")

# Melody instrument
smtg_add_vst3plugin(vst2413
    source/Engine.cpp
    source/Engine.h
    source/Plugin.cpp
    source/Plugin.h
    source/Ui.cpp
    source/Ui.h
    source/View_win32.cpp
    source/Font.h
    source/FontData.cpp
    source/emu2413/emu2413.c
    source/emu2413/emu2413.h
    ${VST3_SDK_ROOT}/public.sdk/source/common/memorystream.cpp
    ${VST3_SDK_ROOT}/public.sdk/source/main/dllmain.cpp
    ${VST3_SDK_ROOT}/public.sdk/source/vst/vstsinglecomponenteffect.cpp)
target_link_libraries(vst2413 PRIVATE sdk advapi32 comdlg32 gdi32 shell32 ole32 user32)
set_target_properties(vst2413 PROPERTIES OUTPUT_NAME "VST2413")

# Rhythm instrument
smtg_add_vst3plugin(vst2413r
    source/rhythm/RhythmDriver.cpp
    source/rhythm/RhythmDriver.h
    source/rhythm/RhythmFont.h
    source/rhythm/RhythmUi.cpp
    source/rhythm/RhythmUi.h
    source/rhythm/Vst2413R.cpp
    source/rhythm/Vst2413R.h
    source/rhythm/Vst2413RController.cpp
    source/rhythm/Vst2413RController.h
    source/rhythm/Vst2413RFactory.cpp
    source/rhythm/Vst2413RIds.h
    source/rhythm/Vst2413RView.cpp
    source/emu2413/emu2413.c
    source/emu2413/emu2413.h
    ${VST3_SDK_ROOT}/public.sdk/source/main/dllmain.cpp)
target_link_libraries(vst2413r PRIVATE sdk gdi32 user32)
set_target_properties(vst2413r PROPERTIES OUTPUT_NAME "VST2413R")

foreach (plugin vst2413 vst2413r)
    target_include_directories(${plugin} PRIVATE source)
    target_compile_features(${plugin} PRIVATE cxx_std_17)
    target_compile_definitions(${plugin} PRIVATE NOMINMAX VST2413_VERSION="${PROJECT_VERSION}")
    if (MSVC)
        target_compile_options(${plugin} PRIVATE /utf-8)
    endif()
    smtg_target_add_plugin_resources(${plugin}
        RESOURCES
            resource/THIRD_PARTY_NOTICES.txt)
endforeach()

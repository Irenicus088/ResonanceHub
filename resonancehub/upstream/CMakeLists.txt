cmake_minimum_required(VERSION 3.24)

project(
    ResonanceHub
    VERSION 2.6.1
    LANGUAGES CXX
)

set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/extern/deps-src/imgui")

add_library(imgui_static STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_dx11.cpp"
)
target_include_directories(imgui_static PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)
target_compile_definitions(imgui_static PUBLIC UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(imgui_static PRIVATE /W0 /MP)
endif()

set(SOURCES
    src/PCH.h
    src/Config.h
    src/Config.cpp
    src/Localization.h
    src/RisaMenuIntegrationAPI.h
    src/RisaIntegration.h
    src/RisaIntegration.cpp
    src/SuiteController.h
    src/SuiteController.cpp
    src/CodexData.h
    src/CodexData.cpp
    src/ItemTooltipTracker.h
    src/ItemTooltipTracker.cpp
    src/FlowHudOverlay.h
    src/FlowHudOverlay.cpp
    src/ShadowMaskHudOverlay.h
    src/ShadowMaskHudOverlay.cpp
    src/ArtisanHudOverlay.h
    src/ArtisanHudOverlay.cpp
    src/HubUI.h
    src/HubUI.cpp
    src/SMFBridge.h
    src/SMFBridge.cpp
    src/RenderBridge.h
    src/OverlayRenderer.h
    src/OverlayRenderer.cpp
    src/main.cpp
)

add_commonlibsse_plugin(${PROJECT_NAME}
    NAME "ResonanceHub"
    AUTHOR "SkyrimSECombatSuite"
    VERSION "${PROJECT_VERSION}"
    USE_ADDRESS_LIBRARY
    SOURCES ${SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

target_link_libraries(${PROJECT_NAME} PRIVATE imgui_static d3d11.lib dxgi.lib)

if(COMMAND configure_suite_plugin)
    configure_suite_plugin(${PROJECT_NAME} "${CMAKE_CURRENT_SOURCE_DIR}")
else()
    target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
    find_package(nlohmann_json CONFIG REQUIRED)
    find_package(spdlog CONFIG REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json::nlohmann_json spdlog::spdlog)
    target_precompile_headers(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h")
endif()

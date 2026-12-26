// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#include "ArtisanHudOverlay.h"
#include "Config.h"
#include "FlowHudOverlay.h"
#include "ItemTooltipTracker.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "RisaIntegration.h"
#include "SMFBridge.h"
#include "ShadowMaskHudOverlay.h"
#include "SuiteController.h"

namespace
{
    void InitializeLogging()
    {
        auto path = SKSE::log::log_directory();
        if (!path) return;
        *path /= "ResonanceHub.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto logger = std::make_shared<spdlog::logger>("global log", std::move(sink));
        logger->set_level(spdlog::level::info);
        logger->flush_on(spdlog::level::info);
        spdlog::set_default_logger(std::move(logger));
        spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
    }

    void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) return;
        auto& cfg = ResonanceHub::Config::GetSingleton();

        switch (a_msg->type) {
        case SKSE::MessagingInterface::kPostLoad:
            cfg.Load();
            ResonanceHub::Localization::GetSingleton().Load(cfg.language);
            ResonanceHub::RisaIntegration::Register();
            ResonanceHub::FlowHudOverlay::GetSingleton().RegisterListener();
            ResonanceHub::ShadowMaskHudOverlay::GetSingleton().RegisterListener();
            ResonanceHub::ArtisanHudOverlay::GetSingleton().RegisterListener();
            break;
        case SKSE::MessagingInterface::kDataLoaded:
            cfg.Load();
            ResonanceHub::Localization::GetSingleton().Load(cfg.language);
            ResonanceHub::SuiteController::GetSingleton().BroadcastDiscovery();
            ResonanceHub::SuiteController::GetSingleton().RefreshAll();
            if (cfg.muteIndividualHotkeys) {
                ResonanceHub::SuiteController::GetSingleton().ApplyMuteHotkeys(true);
            }
            // Register SKSE Menu Framework FIRST so F6 popup & HUD elements route through SMF natively
            // (zero D3D11 SwapChain hook when SMF is present -> 100% PureDark DLSS + FrameGen + HDR safe!).
            ResonanceHub::SMFBridge::Register();
            ResonanceHub::OverlayRenderer::GetSingleton().RegisterInputSink();
            ResonanceHub::ItemTooltipTracker::GetSingleton().Register();
            SKSE::log::info("ResonanceHub v2.6.1: DataLoaded complete ({}/{} mods active; Single-Key Mode={}, RenderMode={}, SMF={}, Popup={}, Hud={}, Lang={}, FontScale={:.2f}, Theme={}).",
                ResonanceHub::SuiteController::GetSingleton().LoadedCount(),
                ResonanceHub::SuiteController::GetSingleton().TotalTrackedCount(),
                cfg.muteIndividualHotkeys,
                cfg.renderTargetMode,
                ResonanceHub::SMFBridge::IsConnected(),
                ResonanceHub::SMFBridge::IsPopupAvailable(),
                ResonanceHub::SMFBridge::IsHudRegistered(),
                cfg.language,
                cfg.fontScale,
                cfg.uiTheme);
            break;
        case SKSE::MessagingInterface::kPreLoadGame:
        case SKSE::MessagingInterface::kNewGame:
            ResonanceHub::OverlayRenderer::GetSingleton().SetOpen(false);
            ResonanceHub::FlowHudOverlay::GetSingleton().Reset();
            ResonanceHub::ShadowMaskHudOverlay::GetSingleton().Reset();
            ResonanceHub::ArtisanHudOverlay::GetSingleton().Reset();
            break;
        case SKSE::MessagingInterface::kPostLoadGame:
            ResonanceHub::SuiteController::GetSingleton().RefreshAll();
            if (cfg.muteIndividualHotkeys) {
                ResonanceHub::SuiteController::GetSingleton().ApplyMuteHotkeys(true);
            }
            break;
        default:
            break;
        }
    }
}

// Stable C ABI exports for dynamic plugin registration & seamless Hub <-> Mod overlay handoff.
// Any current or future SKSE plugin can discover these via GetModuleHandleW(L"ResonanceHub.dll") + GetProcAddress!
extern "C" __declspec(dllexport) bool __cdecl ResonanceHub_RegisterModJson(const char* a_jsonUtf8)
{
    if (!a_jsonUtf8 || !*a_jsonUtf8) return false;
    return ResonanceHub::SuiteController::GetSingleton().RegisterExternalModFromJson(a_jsonUtf8);
}

extern "C" __declspec(dllexport) bool __cdecl ResonanceHub_OpenHub()
{
    if (auto* tasks = SKSE::GetTaskInterface()) {
        tasks->AddTask([]() {
            ResonanceHub::OverlayRenderer::GetSingleton().SetOpen(true);
        });
        return true;
    }
    ResonanceHub::OverlayRenderer::GetSingleton().SetOpen(true);
    return true;
}

extern "C" __declspec(dllexport) bool __cdecl ResonanceHub_IsSingleKeyMuted()
{
    return ResonanceHub::Config::GetSingleton().muteIndividualHotkeys;
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse, { .log = false });
    InitializeLogging();

    const auto runtime = a_skse->RuntimeVersion();
    SKSE::log::info("ResonanceHub v2.6.1 loading on Skyrim runtime {}.{}.{}.{}",
        runtime.major(), runtime.minor(), runtime.patch(), runtime.build());

    if (auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnSKSEMessage);
    }

    return true;
}

// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#include "SMFBridge.h"
#include "ArtisanHudOverlay.h"
#include "Config.h"
#include "FlowHudOverlay.h"
#include "HubUI.h"
#include "ItemTooltipTracker.h"
#include "OverlayRenderer.h"
#include "ShadowMaskHudOverlay.h"
#include "SuiteController.h"

#include <Windows.h>

#include <atomic>
#include <chrono>
#include <cstdio>

namespace ResonanceHub
{
    namespace
    {
        // Exact binary layout of SKSEMenuFramework::Model::WindowInterface (verified against SMF v2 & v3)
        struct SmfWindowInterface
        {
            std::atomic<bool> IsOpen{ false };
            std::atomic<bool> BlockUserInput{ true };
        };

        using RenderFn                    = void(__stdcall*)();
        using InputEventCallbackFn        = bool(__stdcall*)(RE::InputEvent*);
        using AddSectionItemFn            = void(__cdecl*)(const char* path, RenderFn fn);
        using AddWindowFn                 = SmfWindowInterface*(__cdecl*)(RenderFn fn);
        using AddInputEventFn             = void*(__cdecl*)(InputEventCallbackFn fn);
        using RegisterHudElementFn        = std::int64_t(__cdecl*)(RenderFn fn);
        using MainMenuControlFn           = bool(__cdecl*)();
        using GetMenuFrameworkVerFn       = float(__cdecl*)();

        // Exact cimgui C-ABI function pointer types verified against SKSE Menu Framework v2 & v3
        using igBeginFn                        = bool(__cdecl*)(const char*, bool*, ImGuiWindowFlags);
        using igEndFn                          = void(__cdecl*)();
        using igSetNextWindowPosFn             = void(__cdecl*)(const ImVec2, ImGuiCond, const ImVec2);
        using igSetNextWindowSizeFn            = void(__cdecl*)(const ImVec2, ImGuiCond);
        using igSetNextWindowSizeConstraintsFn = void(__cdecl*)(const ImVec2, const ImVec2, ImGuiSizeCallback, void*);
        using igSetNextWindowBgAlphaFn         = void(__cdecl*)(float);
        using igSetWindowFontScaleFn           = void(__cdecl*)(float);
        using igGetMainViewportFn              = ImGuiViewport*(__cdecl*)();
        using igGetTimeFn                      = double(__cdecl*)();
        using igCalcTextSizeFn                 = void(__cdecl*)(ImVec2*, const char*, const char*, bool, float);
        using igGetWindowContentRegionMaxFn    = void(__cdecl*)(ImVec2*);
        using igGetCursorScreenPosFn           = void(__cdecl*)(ImVec2*);
        using igGetCursorPosXFn                = float(__cdecl*)();
        using igSetCursorPosXFn                = void(__cdecl*)(float);
        using igGetWindowDrawListFn            = ImDrawList*(__cdecl*)();
        using igDummyFn                        = void(__cdecl*)(const ImVec2);
        using igAlignTextToFramePaddingFn      = void(__cdecl*)();
        using igPushStyleVarFloatFn            = void(__cdecl*)(ImGuiStyleVar, float);
        using igPushStyleVarVec2Fn             = void(__cdecl*)(ImGuiStyleVar, const ImVec2);
        using igPopStyleVarFn                  = void(__cdecl*)(int);
        using igColorConvertFloat4ToU32Fn      = ImU32(__cdecl*)(const ImVec4);
        using ImDrawListAddRectFilledFn        = void(__cdecl*)(ImDrawList*, const ImVec2, const ImVec2, ImU32, float, ImDrawFlags);
        using ImDrawListAddRectFilledMultiFn   = void(__cdecl*)(ImDrawList*, const ImVec2, const ImVec2, ImU32, ImU32, ImU32, ImU32);
        using ImDrawListAddRectFn              = void(__cdecl*)(ImDrawList*, const ImVec2, const ImVec2, ImU32, float, ImDrawFlags, float);
        using ImDrawListAddLineFn              = void(__cdecl*)(ImDrawList*, const ImVec2, const ImVec2, ImU32, float);

        using igBeginChildStrFn                = bool(__cdecl*)(const char*, const ImVec2, ImGuiChildFlags, ImGuiWindowFlags);
        using igEndChildFn                     = void(__cdecl*)();
        using igBeginDisabledFn                = void(__cdecl*)(bool);
        using igEndDisabledFn                  = void(__cdecl*)();
        using igBeginTabBarFn                  = bool(__cdecl*)(const char*, ImGuiTabBarFlags);
        using igEndTabBarFn                    = void(__cdecl*)();
        using igBeginTabItemFn                 = bool(__cdecl*)(const char*, bool*, ImGuiTabItemFlags);
        using igEndTabItemFn                   = void(__cdecl*)();
        using igBeginTableFn                   = bool(__cdecl*)(const char*, int, ImGuiTableFlags, const ImVec2, float);
        using igEndTableFn                     = void(__cdecl*)();
        using igTableSetupColumnFn             = void(__cdecl*)(const char*, ImGuiTableColumnFlags, float, ImGuiID);
        using igTableHeadersRowFn              = void(__cdecl*)();
        using igTableNextRowFn                 = void(__cdecl*)(ImGuiTableRowFlags, float);
        using igTableNextColumnFn              = bool(__cdecl*)();
        using igBeginTooltipFn                 = bool(__cdecl*)();
        using igEndTooltipFn                   = void(__cdecl*)();
        using igButtonFn                       = bool(__cdecl*)(const char*, const ImVec2);
        using igSmallButtonFn                  = bool(__cdecl*)(const char*);
        using igCheckboxFn                     = bool(__cdecl*)(const char*, bool*);
        using igCollapsingHeaderFn             = bool(__cdecl*)(const char*, ImGuiTreeNodeFlags);
        using igComboStrArrFn                  = bool(__cdecl*)(const char*, int*, const char* const[], int, int);
        using igDragFloatFn                    = bool(__cdecl*)(const char*, float*, float, float, float, const char*, ImGuiSliderFlags);
        using igDragIntFn                      = bool(__cdecl*)(const char*, int*, float, int, int, const char*, ImGuiSliderFlags);
        using igSliderFloatFn                  = bool(__cdecl*)(const char*, float*, float, float, const char*, ImGuiSliderFlags);
        using igSliderIntFn                    = bool(__cdecl*)(const char*, int*, int, int, const char*, ImGuiSliderFlags);
        using igInputTextFn                    = bool(__cdecl*)(const char*, char*, std::size_t, ImGuiInputTextFlags, ImGuiInputTextCallback, void*);
        using igGetContentRegionAvailFn        = void(__cdecl*)(ImVec2*);
        using igGetCursorPosYFn                = float(__cdecl*)();
        using igSetCursorPosYFn                = void(__cdecl*)(float);
        using igGetWindowWidthFn               = float(__cdecl*)();
        using igIndentFn                       = void(__cdecl*)(float);
        using igUnindentFn                     = void(__cdecl*)(float);
        using igIsItemHoveredFn                = bool(__cdecl*)(ImGuiHoveredFlags);
        using igPushIDStrFn                    = void(__cdecl*)(const char*);
        using igPushIDIntFn                    = void(__cdecl*)(int);
        using igPopIDFn                        = void(__cdecl*)();
        using igPushStyleColorVec4Fn           = void(__cdecl*)(ImGuiCol, const ImVec4);
        using igPopStyleColorFn                = void(__cdecl*)(int);
        using igPushTextWrapPosFn              = void(__cdecl*)(float);
        using igPopTextWrapPosFn               = void(__cdecl*)();
        using igSameLineFn                     = void(__cdecl*)(float, float);
        using igSeparatorFn                    = void(__cdecl*)();
        using igSetNextItemWidthFn             = void(__cdecl*)(float);
        using igSpacingFn                      = void(__cdecl*)();
        using igTextUnformattedFn              = void(__cdecl*)(const char*, const char*);
        using igTreeNodeStrFn                  = bool(__cdecl*)(const char*);
        using igTreePopFn                      = void(__cdecl*)();

        struct SmfApiTable
        {
            AddSectionItemFn                 addSectionItem{ nullptr };
            AddWindowFn                      addWindow{ nullptr };
            AddInputEventFn                  addInputEvent{ nullptr };
            RegisterHudElementFn             registerHudElement{ nullptr };
            MainMenuControlFn                closeMainMenu{ nullptr };
            GetMenuFrameworkVerFn            getVersion{ nullptr };

            igBeginFn                        begin{ nullptr };
            igEndFn                          end{ nullptr };
            igSetNextWindowPosFn             setNextWindowPos{ nullptr };
            igSetNextWindowSizeFn            setNextWindowSize{ nullptr };
            igSetNextWindowSizeConstraintsFn setNextWindowSizeConstraints{ nullptr };
            igSetNextWindowBgAlphaFn         setNextWindowBgAlpha{ nullptr };
            igSetWindowFontScaleFn           setWindowFontScale{ nullptr };
            igGetMainViewportFn              getMainViewport{ nullptr };
            igGetTimeFn                      getTime{ nullptr };
            igCalcTextSizeFn                 calcTextSize{ nullptr };
            igGetWindowContentRegionMaxFn    getWindowContentRegionMax{ nullptr };
            igGetCursorScreenPosFn           getCursorScreenPos{ nullptr };
            igGetCursorPosXFn                getCursorPosX{ nullptr };
            igSetCursorPosXFn                setCursorPosX{ nullptr };
            igGetWindowDrawListFn            getWindowDrawList{ nullptr };
            igDummyFn                        dummy{ nullptr };
            igAlignTextToFramePaddingFn      alignTextToFramePadding{ nullptr };
            igPushStyleVarFloatFn            pushStyleVarFloat{ nullptr };
            igPushStyleVarVec2Fn             pushStyleVarVec2{ nullptr };
            igPopStyleVarFn                  popStyleVar{ nullptr };
            igColorConvertFloat4ToU32Fn      colorConvertFloat4ToU32{ nullptr };
            ImDrawListAddRectFilledFn        dlAddRectFilled{ nullptr };
            ImDrawListAddRectFilledMultiFn   dlAddRectFilledMultiColor{ nullptr };
            ImDrawListAddRectFn              dlAddRect{ nullptr };
            ImDrawListAddLineFn              dlAddLine{ nullptr };

            igBeginChildStrFn                beginChild{ nullptr };
            igEndChildFn                     endChild{ nullptr };
            igBeginDisabledFn                beginDisabled{ nullptr };
            igEndDisabledFn                  endDisabled{ nullptr };
            igBeginTabBarFn                  beginTabBar{ nullptr };
            igEndTabBarFn                    endTabBar{ nullptr };
            igBeginTabItemFn                 beginTabItem{ nullptr };
            igEndTabItemFn                   endTabItem{ nullptr };
            igBeginTableFn                   beginTable{ nullptr };
            igEndTableFn                     endTable{ nullptr };
            igTableSetupColumnFn             tableSetupColumn{ nullptr };
            igTableHeadersRowFn              tableHeadersRow{ nullptr };
            igTableNextRowFn                 tableNextRow{ nullptr };
            igTableNextColumnFn              tableNextColumn{ nullptr };
            igBeginTooltipFn                 beginTooltip{ nullptr };
            igEndTooltipFn                   endTooltip{ nullptr };
            igButtonFn                       button{ nullptr };
            igSmallButtonFn                  smallButton{ nullptr };
            igCheckboxFn                     checkbox{ nullptr };
            igCollapsingHeaderFn             collapsingHeader{ nullptr };
            igComboStrArrFn                  combo{ nullptr };
            igDragFloatFn                    dragFloat{ nullptr };
            igDragIntFn                      dragInt{ nullptr };
            igSliderFloatFn                  sliderFloat{ nullptr };
            igSliderIntFn                    sliderInt{ nullptr };
            igInputTextFn                    inputText{ nullptr };
            igGetContentRegionAvailFn        getContentRegionAvail{ nullptr };
            igGetCursorPosYFn                getCursorPosY{ nullptr };
            igSetCursorPosYFn                setCursorPosY{ nullptr };
            igGetWindowWidthFn               getWindowWidth{ nullptr };
            igIndentFn                       indent{ nullptr };
            igUnindentFn                     unindent{ nullptr };
            igIsItemHoveredFn                isItemHovered{ nullptr };
            igPushIDStrFn                    pushIDStr{ nullptr };
            igPushIDIntFn                    pushIDInt{ nullptr };
            igPopIDFn                        popID{ nullptr };
            igPushStyleColorVec4Fn           pushStyleColor{ nullptr };
            igPopStyleColorFn                popStyleColor{ nullptr };
            igPushTextWrapPosFn              pushTextWrapPos{ nullptr };
            igPopTextWrapPosFn               popTextWrapPos{ nullptr };
            igSameLineFn                     sameLine{ nullptr };
            igSeparatorFn                    separator{ nullptr };
            igSetNextItemWidthFn             setNextItemWidth{ nullptr };
            igSpacingFn                      spacing{ nullptr };
            igTextUnformattedFn              textUnformatted{ nullptr };
            igTreeNodeStrFn                  treeNode{ nullptr };
            igTreePopFn                      treePop{ nullptr };
        };

        SmfApiTable           g_smf{};
        std::atomic<bool>     g_smfConnected{ false };
        std::atomic<bool>     g_smfPopupAvailable{ false };
        std::atomic<bool>     g_smfHudRegistered{ false };
        std::atomic<bool>     g_registered{ false };
        SmfWindowInterface*   g_smfPopupWin{ nullptr };
        float                 g_smfVersion{ 0.0f };
        thread_local bool     g_inSmfRender{ false };

        std::chrono::steady_clock::time_point g_lastSmfFrame{};
        bool                                  g_hasSmfFrame{ false };

        template <class T>
        bool LoadProc(HMODULE a_mod, const char* a_name, T& a_out) noexcept
        {
            a_out = reinterpret_cast<T>(GetProcAddress(a_mod, a_name));
            return a_out != nullptr;
        }

        void RenderSmfTab(int a_tab)
        {
            if (!g_smfConnected.load(std::memory_order_acquire)) {
                return;
            }

            // Trigger a safe main-thread data refresh whenever the user opens SMF fresh (> 2.5s idle)
            const auto now = std::chrono::steady_clock::now();
            const bool freshOpen = !g_hasSmfFrame ||
                std::chrono::duration_cast<std::chrono::milliseconds>(now - g_lastSmfFrame).count() > 2500;
            g_lastSmfFrame = now;
            g_hasSmfFrame = true;
            if (freshOpen) {
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([]() {
                        SuiteController::GetSingleton().RefreshAll();
                    });
                }
            }

            SMFBridge::ScopedSmfRender guard;
            HubUI::GetSingleton().RenderTabForSMF(a_tab);
        }

        bool __stdcall SmfOnInputEvent(RE::InputEvent* a_ev)
        {
            if (!a_ev || !g_smfPopupWin || !g_smfPopupWin->IsOpen.load(std::memory_order_acquire)) {
                return false;
            }
            if (a_ev->GetEventType() != RE::INPUT_EVENT_TYPE::kButton ||
                a_ev->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
                return false;
            }
            auto* btn = a_ev->AsButtonEvent();
            if (!btn || !btn->IsDown()) {
                return false;
            }

            const std::uint32_t code = btn->GetIDCode();
            auto& ui = HubUI::GetSingleton();
            if (ui.IsCapturingKeybind()) {
                if (code == 0x01u) {
                    ui.CancelKeybindCapture();
                } else if (code != 0x2Au && code != 0x36u && code != 0x1Du && code != 0x9Du &&
                           code != 0x38u && code != 0xB8u && code != 0xDBu && code != 0xDCu) {
                    if (const auto vk = Config::DXScanCodeToVirtualKey(code); vk != 0) {
                        ui.FinishKeybindCapture(vk);
                    }
                }
                return true;
            }

            auto& renderer = OverlayRenderer::GetSingleton();
            const std::uint32_t toggleScan = Config::VirtualKeyToDXScanCode(Config::GetSingleton().toggleKeyVK);
            if ((code == toggleScan && toggleScan != 0 && renderer.IsNativeHotkeyEnabled()) || code == 0x01u) {
                renderer.SetOpen(false);
                return true;
            }
            return false;
        }

        void __stdcall SmfRenderHubPopup()
        {
            if (!g_smfConnected.load(std::memory_order_acquire) || !g_smfPopupWin) {
                return;
            }
            if (!g_smfPopupWin->IsOpen.load(std::memory_order_acquire)) {
                return;
            }
            // Bulletproof rising-edge F6 / ESC / Keybind Capture check even when SMF BlockUserInput swallows BSInputDeviceManager!
            if (OverlayRenderer::GetSingleton().PollOpenHotkeysFromRenderThread()) {
                return;
            }
            SMFBridge::ScopedSmfRender guard;
            HubUI::GetSingleton().Render();
        }

        void __stdcall SmfRenderHudElements()
        {
            if (!g_smfConnected.load(std::memory_order_acquire)) {
                return;
            }
            if (g_smfPopupWin && g_smfPopupWin->IsOpen.load(std::memory_order_acquire)) {
                return;
            }
            const bool showTooltip    = ItemTooltipTracker::GetSingleton().HasActiveTooltip();
            const bool showFlowBar    = !showTooltip && FlowHudOverlay::GetSingleton().ShouldRender();
            const bool showShadowHud  = !showTooltip && ShadowMaskHudOverlay::GetSingleton().ShouldRender();
            const bool showArtisanHud = !showTooltip && ArtisanHudOverlay::GetSingleton().ShouldRender();
            if (!showTooltip && !showFlowBar && !showShadowHud && !showArtisanHud) {
                return;
            }
            SMFBridge::ScopedSmfRender guard;
            if (showTooltip) {
                ItemTooltipTracker::GetSingleton().RenderFloatingCard();
            } else {
                if (showFlowBar) {
                    FlowHudOverlay::GetSingleton().RenderHudBar();
                }
                if (showShadowHud) {
                    ShadowMaskHudOverlay::GetSingleton().RenderHudBar();
                }
                if (showArtisanHud) {
                    ArtisanHudOverlay::GetSingleton().RenderHudBar();
                }
            }
        }

        void __stdcall SmfRenderOverview()      { RenderSmfTab(0); }
        void __stdcall SmfRenderTamrielWorld()  { RenderSmfTab(13); }
        void __stdcall SmfRenderWeapon()        { RenderSmfTab(1); }
        void __stdcall SmfRenderTrials()        { RenderSmfTab(2); }
        void __stdcall SmfRenderCombatFlow()    { RenderSmfTab(3); }
        void __stdcall SmfRenderArcane()        { RenderSmfTab(4); }
        void __stdcall SmfRenderThuum()         { RenderSmfTab(5); }
        void __stdcall SmfRenderRelic()         { RenderSmfTab(6); }
        void __stdcall SmfRenderAegis()         { RenderSmfTab(7); }
        void __stdcall SmfRenderVanguard()      { RenderSmfTab(8); }
        void __stdcall SmfRenderForge()         { RenderSmfTab(9); }
        void __stdcall SmfRenderShadowMask()    { RenderSmfTab(14); }
        void __stdcall SmfRenderArtisan()       { RenderSmfTab(15); }
        void __stdcall SmfRenderChronicles()    { RenderSmfTab(10); }
        void __stdcall SmfRenderCodex()         { RenderSmfTab(11); }
        void __stdcall SmfRenderSettings()      { RenderSmfTab(12); }
    }

    namespace SMFBridge
    {
        ScopedSmfRender::ScopedSmfRender() noexcept
            : prev(g_inSmfRender)
        {
            g_inSmfRender = true;
        }

        ScopedSmfRender::~ScopedSmfRender() noexcept
        {
            g_inSmfRender = prev;
        }

        bool IsConnected() noexcept
        {
            return g_smfConnected.load(std::memory_order_acquire);
        }

        bool IsPopupAvailable() noexcept
        {
            return g_smfPopupAvailable.load(std::memory_order_acquire);
        }

        bool IsHudRegistered() noexcept
        {
            return g_smfHudRegistered.load(std::memory_order_acquire);
        }

        bool IsPopupOpen() noexcept
        {
            return g_smfPopupWin && g_smfPopupWin->IsOpen.load(std::memory_order_acquire);
        }

        void SetPopupOpen(bool a_open) noexcept
        {
            if (!g_smfPopupWin) return;
            g_smfPopupWin->BlockUserInput.store(a_open, std::memory_order_release);
            g_smfPopupWin->IsOpen.store(a_open, std::memory_order_release);
        }

        void CloseMainMenu() noexcept
        {
            if (g_smf.closeMainMenu) {
                g_smf.closeMainMenu();
            }
        }

        float GetVersion() noexcept
        {
            return g_smfVersion;
        }

        bool IsInSmfRender() noexcept
        {
            return g_inSmfRender;
        }

        bool Register()
        {
            if (g_registered.exchange(true, std::memory_order_acq_rel)) {
                return g_smfConnected.load(std::memory_order_acquire);
            }

            HMODULE mod = GetModuleHandleW(L"SKSEMenuFramework.dll");
            if (!mod) {
                mod = GetModuleHandleW(L"SKSEMenuFramework");
            }
            if (!mod) {
                SKSE::log::info("ResonanceHub: SKSE Menu Framework not detected (built-in standalone F6 overlay active).");
                return false;
            }

            bool ok = true;
            ok &= LoadProc(mod, "AddSectionItem",                   g_smf.addSectionItem);
            ok &= LoadProc(mod, "igBeginChild_Str",                 g_smf.beginChild);
            ok &= LoadProc(mod, "igEndChild",                       g_smf.endChild);
            ok &= LoadProc(mod, "igBeginDisabled",                  g_smf.beginDisabled);
            ok &= LoadProc(mod, "igEndDisabled",                    g_smf.endDisabled);
            ok &= LoadProc(mod, "igBeginTabBar",                    g_smf.beginTabBar);
            ok &= LoadProc(mod, "igEndTabBar",                      g_smf.endTabBar);
            ok &= LoadProc(mod, "igBeginTabItem",                   g_smf.beginTabItem);
            ok &= LoadProc(mod, "igEndTabItem",                     g_smf.endTabItem);
            ok &= LoadProc(mod, "igBeginTable",                     g_smf.beginTable);
            ok &= LoadProc(mod, "igEndTable",                       g_smf.endTable);
            ok &= LoadProc(mod, "igTableSetupColumn",               g_smf.tableSetupColumn);
            ok &= LoadProc(mod, "igTableHeadersRow",                g_smf.tableHeadersRow);
            ok &= LoadProc(mod, "igTableNextRow",                   g_smf.tableNextRow);
            ok &= LoadProc(mod, "igTableNextColumn",                g_smf.tableNextColumn);
            ok &= LoadProc(mod, "igBeginTooltip",                   g_smf.beginTooltip);
            ok &= LoadProc(mod, "igEndTooltip",                     g_smf.endTooltip);
            ok &= LoadProc(mod, "igButton",                         g_smf.button);
            ok &= LoadProc(mod, "igCheckbox",                       g_smf.checkbox);
            ok &= LoadProc(mod, "igCollapsingHeader_TreeNodeFlags", g_smf.collapsingHeader);
            ok &= LoadProc(mod, "igCombo_Str_arr",                  g_smf.combo);
            ok &= LoadProc(mod, "igDragFloat",                      g_smf.dragFloat);
            ok &= LoadProc(mod, "igDragInt",                        g_smf.dragInt);
            ok &= LoadProc(mod, "igSliderFloat",                    g_smf.sliderFloat);
            ok &= LoadProc(mod, "igSliderInt",                      g_smf.sliderInt);
            ok &= LoadProc(mod, "igInputText",                      g_smf.inputText);
            ok &= LoadProc(mod, "igGetContentRegionAvail",          g_smf.getContentRegionAvail);
            ok &= LoadProc(mod, "igGetCursorPosY",                  g_smf.getCursorPosY);
            ok &= LoadProc(mod, "igSetCursorPosY",                  g_smf.setCursorPosY);
            ok &= LoadProc(mod, "igGetWindowWidth",                 g_smf.getWindowWidth);
            ok &= LoadProc(mod, "igIndent",                         g_smf.indent);
            ok &= LoadProc(mod, "igUnindent",                       g_smf.unindent);
            ok &= LoadProc(mod, "igIsItemHovered",                  g_smf.isItemHovered);
            ok &= LoadProc(mod, "igPushID_Str",                     g_smf.pushIDStr);
            ok &= LoadProc(mod, "igPushID_Int",                     g_smf.pushIDInt);
            ok &= LoadProc(mod, "igPopID",                          g_smf.popID);
            ok &= LoadProc(mod, "igPushStyleColor_Vec4",            g_smf.pushStyleColor);
            ok &= LoadProc(mod, "igPopStyleColor",                  g_smf.popStyleColor);
            ok &= LoadProc(mod, "igPushTextWrapPos",                g_smf.pushTextWrapPos);
            ok &= LoadProc(mod, "igPopTextWrapPos",                 g_smf.popTextWrapPos);
            ok &= LoadProc(mod, "igSameLine",                       g_smf.sameLine);
            ok &= LoadProc(mod, "igSeparator",                      g_smf.separator);
            ok &= LoadProc(mod, "igSetNextItemWidth",               g_smf.setNextItemWidth);
            ok &= LoadProc(mod, "igSpacing",                        g_smf.spacing);
            ok &= LoadProc(mod, "igTextUnformatted",                g_smf.textUnformatted);
            ok &= LoadProc(mod, "igTreeNode_Str",                   g_smf.treeNode);
            ok &= LoadProc(mod, "igTreePop",                        g_smf.treePop);

            if (!ok) {
                SKSE::log::warn("ResonanceHub: SKSEMenuFramework.dll loaded, but one or more core cimgui exports were missing; skipping SMF registration.");
                return false;
            }

            // Optional convenience exports
            (void)LoadProc(mod, "CloseMainMenu",             g_smf.closeMainMenu);
            (void)LoadProc(mod, "AddInputEvent",             g_smf.addInputEvent);
            (void)LoadProc(mod, "igSetWindowFontScale",      g_smf.setWindowFontScale);
            (void)LoadProc(mod, "igGetMainViewport",         g_smf.getMainViewport);
            (void)LoadProc(mod, "igSmallButton",             g_smf.smallButton);
            (void)LoadProc(mod, "igAlignTextToFramePadding", g_smf.alignTextToFramePadding);
            (void)LoadProc(mod, "igGetCursorPosX",           g_smf.getCursorPosX);
            (void)LoadProc(mod, "igSetCursorPosX",           g_smf.setCursorPosX);

            if (LoadProc(mod, "GetMenuFrameworkVersion", g_smf.getVersion)) {
                g_smfVersion = g_smf.getVersion();
            }

            // Load extended window + drawlist exports needed for native SMF AddWindow popup & RegisterHudElement
            bool winOk = true;
            winOk &= LoadProc(mod, "AddWindow",                       g_smf.addWindow);
            winOk &= LoadProc(mod, "igBegin",                         g_smf.begin);
            winOk &= LoadProc(mod, "igEnd",                           g_smf.end);
            winOk &= LoadProc(mod, "igSetNextWindowPos",              g_smf.setNextWindowPos);
            winOk &= LoadProc(mod, "igSetNextWindowSize",             g_smf.setNextWindowSize);
            winOk &= LoadProc(mod, "igSetNextWindowSizeConstraints",  g_smf.setNextWindowSizeConstraints);
            winOk &= LoadProc(mod, "igSetNextWindowBgAlpha",          g_smf.setNextWindowBgAlpha);
            winOk &= LoadProc(mod, "igPushStyleVar_Float",            g_smf.pushStyleVarFloat);
            winOk &= LoadProc(mod, "igPushStyleVar_Vec2",             g_smf.pushStyleVarVec2);
            winOk &= LoadProc(mod, "igPopStyleVar",                   g_smf.popStyleVar);

            bool hudOk = winOk;
            hudOk &= LoadProc(mod, "RegisterHudElement",               g_smf.registerHudElement);
            hudOk &= LoadProc(mod, "igGetTime",                        g_smf.getTime);
            hudOk &= LoadProc(mod, "igCalcTextSize",                   g_smf.calcTextSize);
            hudOk &= LoadProc(mod, "igGetWindowContentRegionMax",      g_smf.getWindowContentRegionMax);
            hudOk &= LoadProc(mod, "igGetCursorScreenPos",             g_smf.getCursorScreenPos);
            hudOk &= LoadProc(mod, "igGetWindowDrawList",              g_smf.getWindowDrawList);
            hudOk &= LoadProc(mod, "igDummy",                          g_smf.dummy);
            hudOk &= LoadProc(mod, "igColorConvertFloat4ToU32",        g_smf.colorConvertFloat4ToU32);
            hudOk &= LoadProc(mod, "ImDrawList_AddRectFilled",         g_smf.dlAddRectFilled);
            hudOk &= LoadProc(mod, "ImDrawList_AddRectFilledMultiColor", g_smf.dlAddRectFilledMultiColor);
            hudOk &= LoadProc(mod, "ImDrawList_AddRect",               g_smf.dlAddRect);
            hudOk &= LoadProc(mod, "ImDrawList_AddLine",               g_smf.dlAddLine);

            g_smfConnected.store(true, std::memory_order_release);

            // 1. Register all 16 Resonance Hub panels inside SMF's Control Panel
            g_smf.addSectionItem("Resonance Hub/Overview & Quick Actions",          SmfRenderOverview);
            g_smf.addSectionItem("Resonance Hub/Tamriel World & Extensions",        SmfRenderTamrielWorld);
            g_smf.addSectionItem("Resonance Hub/ShadowMask (Disguises & Masks)",    SmfRenderShadowMask);
            g_smf.addSectionItem("Resonance Hub/Artisan Services NG (Honed Metal)", SmfRenderArtisan);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Weapon Resonance",     SmfRenderWeapon);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Trials of Skyrim",     SmfRenderTrials);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Combat Flow",          SmfRenderCombatFlow);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Arcane Resonance",     SmfRenderArcane);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Echoes of the Thu'um", SmfRenderThuum);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Relic Resonance",      SmfRenderRelic);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Aegis Resonance",      SmfRenderAegis);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Vanguard Resonance",   SmfRenderVanguard);
            g_smf.addSectionItem("Resonance Hub/Combat Suite/Forge Resonance",      SmfRenderForge);
            g_smf.addSectionItem("Resonance Hub/Chronicles & Live Stats",           SmfRenderChronicles);
            g_smf.addSectionItem("Resonance Hub/Suite Codex",                       SmfRenderCodex);
            g_smf.addSectionItem("Resonance Hub/Hub Settings & Presets",            SmfRenderSettings);

            // 2. Register native SMF AddWindow for hotkey popup (100% PureDark DLSS + FrameGen + ENB + HDR safe!)
            if (winOk) {
                g_smfPopupWin = g_smf.addWindow(SmfRenderHubPopup);
                if (g_smfPopupWin) {
                    g_smfPopupWin->IsOpen.store(false, std::memory_order_release);
                    g_smfPopupWin->BlockUserInput.store(false, std::memory_order_release);
                    g_smfPopupAvailable.store(true, std::memory_order_release);
                    if (g_smf.addInputEvent) {
                        (void)g_smf.addInputEvent(SmfOnInputEvent);
                    }
                }
            }

            // 3. Register native SMF HUD element for Combat Flow Bar & Floating Inventory Tooltip Cards
            if (hudOk) {
                const auto hudId = g_smf.registerHudElement(SmfRenderHudElements);
                if (hudId >= 0) {
                    g_smfHudRegistered.store(true, std::memory_order_release);
                }
            }

            SKSE::log::info("ResonanceHub v2.4.0: Connected to SKSE Menu Framework (v{:.2f}) - 16 sections + Native Popup={} + Native HUD={} (PureDark DLSS/FrameGen/HDR/TRP/VR safe, zero D3D11 hook needed).",
                g_smfVersion,
                g_smfPopupAvailable.load(std::memory_order_acquire),
                g_smfHudRegistered.load(std::memory_order_acquire));
            return true;
        }
    }

    namespace UI
    {
        bool Begin(const char* a_name, bool* a_pOpen, ImGuiWindowFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.begin(a_name, a_pOpen, a_flags);
            return ImGui::Begin(a_name, a_pOpen, a_flags);
        }

        void End()
        {
            if (g_inSmfRender) { g_smf.end(); return; }
            ImGui::End();
        }

        void SetNextWindowPos(const ImVec2& a_pos, ImGuiCond a_cond, const ImVec2& a_pivot)
        {
            if (g_inSmfRender) { g_smf.setNextWindowPos(a_pos, a_cond, a_pivot); return; }
            ImGui::SetNextWindowPos(a_pos, a_cond, a_pivot);
        }

        void SetNextWindowSize(const ImVec2& a_size, ImGuiCond a_cond)
        {
            if (g_inSmfRender) { g_smf.setNextWindowSize(a_size, a_cond); return; }
            ImGui::SetNextWindowSize(a_size, a_cond);
        }

        void SetNextWindowSizeConstraints(const ImVec2& a_min, const ImVec2& a_max)
        {
            if (g_inSmfRender) { g_smf.setNextWindowSizeConstraints(a_min, a_max, nullptr, nullptr); return; }
            ImGui::SetNextWindowSizeConstraints(a_min, a_max);
        }

        void SetNextWindowBgAlpha(float a_alpha)
        {
            if (g_inSmfRender) { g_smf.setNextWindowBgAlpha(a_alpha); return; }
            ImGui::SetNextWindowBgAlpha(a_alpha);
        }

        void SetWindowFontScale(float a_scale)
        {
            if (g_inSmfRender) {
                if (g_smf.setWindowFontScale) g_smf.setWindowFontScale(a_scale);
                return;
            }
            ImGui::SetWindowFontScale(a_scale);
        }

        ImVec2 GetDisplaySize()
        {
            if (g_inSmfRender) {
                if (g_smf.getMainViewport) {
                    if (auto* vp = g_smf.getMainViewport()) {
                        if (vp->Size.x >= 320.0f && vp->Size.x <= 16384.0f &&
                            vp->Size.y >= 200.0f && vp->Size.y <= 16384.0f) {
                            return vp->Size;
                        }
                    }
                }
                const auto sz = RE::BSGraphics::Renderer::GetScreenSize();
                if (sz.width > 0 && sz.height > 0) {
                    return ImVec2(static_cast<float>(sz.width), static_cast<float>(sz.height));
                }
                return ImVec2(1920.0f, 1080.0f);
            }
            return ImGui::GetIO().DisplaySize;
        }

        float GetEmScale()
        {
            ImVec2 mSz{};
            if (g_inSmfRender && g_smf.calcTextSize) {
                g_smf.calcTextSize(&mSz, "M", nullptr, false, -1.0f);
            } else if (!g_inSmfRender) {
                mSz = ImGui::CalcTextSize("M");
            }
            if (mSz.y > 4.0f && mSz.y < 200.0f) {
                return std::clamp(mSz.y / 18.0f, 0.65f, 3.00f);
            }
            return 1.0f;
        }

        double GetTime()
        {
            if (g_inSmfRender) return g_smf.getTime();
            return ImGui::GetTime();
        }

        ImVec2 CalcTextSize(const char* a_text, const char* a_textEnd, bool a_hideAfterDoubleHash, float a_wrapWidth)
        {
            if (g_inSmfRender) {
                ImVec2 out{};
                g_smf.calcTextSize(&out, a_text, a_textEnd, a_hideAfterDoubleHash, a_wrapWidth);
                return out;
            }
            return ImGui::CalcTextSize(a_text, a_textEnd, a_hideAfterDoubleHash, a_wrapWidth);
        }

        ImVec2 GetWindowContentRegionMax()
        {
            if (g_inSmfRender) {
                ImVec2 out{};
                g_smf.getWindowContentRegionMax(&out);
                return out;
            }
            return ImGui::GetWindowContentRegionMax();
        }

        ImVec2 GetCursorScreenPos()
        {
            if (g_inSmfRender) {
                ImVec2 out{};
                g_smf.getCursorScreenPos(&out);
                return out;
            }
            return ImGui::GetCursorScreenPos();
        }

        float GetCursorPosX()
        {
            if (g_inSmfRender) return g_smf.getCursorPosX ? g_smf.getCursorPosX() : 0.0f;
            return ImGui::GetCursorPosX();
        }

        void SetCursorPosX(float a_localX)
        {
            if (g_inSmfRender) {
                if (g_smf.setCursorPosX) g_smf.setCursorPosX(a_localX);
                return;
            }
            ImGui::SetCursorPosX(a_localX);
        }

        ImDrawList* GetWindowDrawList()
        {
            if (g_inSmfRender) return g_smf.getWindowDrawList();
            return ImGui::GetWindowDrawList();
        }

        void Dummy(const ImVec2& a_size)
        {
            if (g_inSmfRender) { g_smf.dummy(a_size); return; }
            ImGui::Dummy(a_size);
        }

        void AlignTextToFramePadding()
        {
            if (g_inSmfRender) {
                if (g_smf.alignTextToFramePadding) g_smf.alignTextToFramePadding();
                return;
            }
            ImGui::AlignTextToFramePadding();
        }

        void PushFont(ImFont* a_font)
        {
            if (g_inSmfRender) return;  // SMF manages its own font atlas; use SetWindowFontScale instead
            if (a_font) ImGui::PushFont(a_font);
        }

        void PopFont()
        {
            if (g_inSmfRender) return;
            ImGui::PopFont();
        }

        void PushStyleVar(ImGuiStyleVar a_idx, float a_val)
        {
            if (g_inSmfRender) { g_smf.pushStyleVarFloat(a_idx, a_val); return; }
            ImGui::PushStyleVar(a_idx, a_val);
        }

        void PushStyleVar(ImGuiStyleVar a_idx, const ImVec2& a_val)
        {
            if (g_inSmfRender) { g_smf.pushStyleVarVec2(a_idx, a_val); return; }
            ImGui::PushStyleVar(a_idx, a_val);
        }

        void PopStyleVar(int a_count)
        {
            if (g_inSmfRender) { g_smf.popStyleVar(a_count); return; }
            ImGui::PopStyleVar(a_count);
        }

        ImU32 ColorConvertFloat4ToU32(const ImVec4& a_in)
        {
            if (g_inSmfRender) return g_smf.colorConvertFloat4ToU32(a_in);
            return ImGui::ColorConvertFloat4ToU32(a_in);
        }

        void DrawRectFilled(ImDrawList* a_dl, const ImVec2& a_pMin, const ImVec2& a_pMax, ImU32 a_col, float a_rounding, ImDrawFlags a_flags)
        {
            if (!a_dl) return;
            if (g_inSmfRender) { g_smf.dlAddRectFilled(a_dl, a_pMin, a_pMax, a_col, a_rounding, a_flags); return; }
            a_dl->AddRectFilled(a_pMin, a_pMax, a_col, a_rounding, a_flags);
        }

        void DrawRectFilledMultiColor(ImDrawList* a_dl, const ImVec2& a_pMin, const ImVec2& a_pMax, ImU32 a_colUL, ImU32 a_colUR, ImU32 a_colBR, ImU32 a_colBL)
        {
            if (!a_dl) return;
            if (g_inSmfRender) { g_smf.dlAddRectFilledMultiColor(a_dl, a_pMin, a_pMax, a_colUL, a_colUR, a_colBR, a_colBL); return; }
            a_dl->AddRectFilledMultiColor(a_pMin, a_pMax, a_colUL, a_colUR, a_colBR, a_colBL);
        }

        void DrawRect(ImDrawList* a_dl, const ImVec2& a_pMin, const ImVec2& a_pMax, ImU32 a_col, float a_rounding, ImDrawFlags a_flags, float a_thickness)
        {
            if (!a_dl) return;
            if (g_inSmfRender) { g_smf.dlAddRect(a_dl, a_pMin, a_pMax, a_col, a_rounding, a_flags, a_thickness); return; }
            a_dl->AddRect(a_pMin, a_pMax, a_col, a_rounding, a_flags, a_thickness);
        }

        void DrawLine(ImDrawList* a_dl, const ImVec2& a_p1, const ImVec2& a_p2, ImU32 a_col, float a_thickness)
        {
            if (!a_dl) return;
            if (g_inSmfRender) { g_smf.dlAddLine(a_dl, a_p1, a_p2, a_col, a_thickness); return; }
            a_dl->AddLine(a_p1, a_p2, a_col, a_thickness);
        }

        bool BeginChild(const char* a_strId, const ImVec2& a_size, ImGuiChildFlags a_childFlags, ImGuiWindowFlags a_windowFlags)
        {
            if (g_inSmfRender) return g_smf.beginChild(a_strId, a_size, a_childFlags, a_windowFlags);
            return ImGui::BeginChild(a_strId, a_size, a_childFlags, a_windowFlags);
        }

        void EndChild()
        {
            if (g_inSmfRender) { g_smf.endChild(); return; }
            ImGui::EndChild();
        }

        void BeginDisabled(bool a_disabled)
        {
            if (g_inSmfRender) { g_smf.beginDisabled(a_disabled); return; }
            ImGui::BeginDisabled(a_disabled);
        }

        void EndDisabled()
        {
            if (g_inSmfRender) { g_smf.endDisabled(); return; }
            ImGui::EndDisabled();
        }

        bool BeginTabBar(const char* a_strId, ImGuiTabBarFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.beginTabBar(a_strId, a_flags);
            return ImGui::BeginTabBar(a_strId, a_flags);
        }

        void EndTabBar()
        {
            if (g_inSmfRender) { g_smf.endTabBar(); return; }
            ImGui::EndTabBar();
        }

        bool BeginTabItem(const char* a_label, bool* a_pOpen, ImGuiTabItemFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.beginTabItem(a_label, a_pOpen, a_flags);
            return ImGui::BeginTabItem(a_label, a_pOpen, a_flags);
        }

        void EndTabItem()
        {
            if (g_inSmfRender) { g_smf.endTabItem(); return; }
            ImGui::EndTabItem();
        }

        bool BeginTable(const char* a_strId, int a_column, ImGuiTableFlags a_flags, const ImVec2& a_outerSize, float a_innerWidth)
        {
            if (g_inSmfRender) return g_smf.beginTable(a_strId, a_column, a_flags, a_outerSize, a_innerWidth);
            return ImGui::BeginTable(a_strId, a_column, a_flags, a_outerSize, a_innerWidth);
        }

        void EndTable()
        {
            if (g_inSmfRender) { g_smf.endTable(); return; }
            ImGui::EndTable();
        }

        void TableSetupColumn(const char* a_label, ImGuiTableColumnFlags a_flags, float a_initWidthOrWeight, ImGuiID a_userId)
        {
            if (g_inSmfRender) { g_smf.tableSetupColumn(a_label, a_flags, a_initWidthOrWeight, a_userId); return; }
            ImGui::TableSetupColumn(a_label, a_flags, a_initWidthOrWeight, a_userId);
        }

        void TableHeadersRow()
        {
            if (g_inSmfRender) { g_smf.tableHeadersRow(); return; }
            ImGui::TableHeadersRow();
        }

        void TableNextRow(ImGuiTableRowFlags a_rowFlags, float a_minRowHeight)
        {
            if (g_inSmfRender) { g_smf.tableNextRow(a_rowFlags, a_minRowHeight); return; }
            ImGui::TableNextRow(a_rowFlags, a_minRowHeight);
        }

        bool TableNextColumn()
        {
            if (g_inSmfRender) return g_smf.tableNextColumn();
            return ImGui::TableNextColumn();
        }

        bool BeginTooltip()
        {
            if (g_inSmfRender) return g_smf.beginTooltip();
            return ImGui::BeginTooltip();
        }

        void EndTooltip()
        {
            if (g_inSmfRender) { g_smf.endTooltip(); return; }
            ImGui::EndTooltip();
        }

        bool Button(const char* a_label, const ImVec2& a_size)
        {
            if (g_inSmfRender) return g_smf.button(a_label, a_size);
            return ImGui::Button(a_label, a_size);
        }

        bool SmallButton(const char* a_label)
        {
            if (g_inSmfRender) {
                return g_smf.smallButton ? g_smf.smallButton(a_label) : g_smf.button(a_label, ImVec2(0.0f, 0.0f));
            }
            return ImGui::SmallButton(a_label);
        }

        bool Checkbox(const char* a_label, bool* a_v)
        {
            if (g_inSmfRender) return g_smf.checkbox(a_label, a_v);
            return ImGui::Checkbox(a_label, a_v);
        }

        bool CollapsingHeader(const char* a_label, ImGuiTreeNodeFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.collapsingHeader(a_label, a_flags);
            return ImGui::CollapsingHeader(a_label, a_flags);
        }

        bool Combo(const char* a_label, int* a_currentItem, const char* const a_items[], int a_itemsCount, int a_popupMaxHeightInItems)
        {
            if (g_inSmfRender) return g_smf.combo(a_label, a_currentItem, a_items, a_itemsCount, a_popupMaxHeightInItems);
            return ImGui::Combo(a_label, a_currentItem, a_items, a_itemsCount, a_popupMaxHeightInItems);
        }

        bool DragFloat(const char* a_label, float* a_v, float a_vSpeed, float a_vMin, float a_vMax, const char* a_format, ImGuiSliderFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.dragFloat(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
            return ImGui::DragFloat(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
        }

        bool DragInt(const char* a_label, int* a_v, float a_vSpeed, int a_vMin, int a_vMax, const char* a_format, ImGuiSliderFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.dragInt(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
            return ImGui::DragInt(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
        }

        bool SliderFloat(const char* a_label, float* a_v, float a_vMin, float a_vMax, const char* a_format, ImGuiSliderFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.sliderFloat(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
            return ImGui::SliderFloat(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
        }

        bool SliderInt(const char* a_label, int* a_v, int a_vMin, int a_vMax, const char* a_format, ImGuiSliderFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.sliderInt(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
            return ImGui::SliderInt(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
        }

        bool InputText(const char* a_label, char* a_buf, std::size_t a_bufSize, ImGuiInputTextFlags a_flags, ImGuiInputTextCallback a_callback, void* a_userData)
        {
            if (g_inSmfRender) return g_smf.inputText(a_label, a_buf, a_bufSize, a_flags, a_callback, a_userData);
            return ImGui::InputText(a_label, a_buf, a_bufSize, a_flags, a_callback, a_userData);
        }

        ImVec2 GetContentRegionAvail()
        {
            if (g_inSmfRender) {
                ImVec2 out{};
                g_smf.getContentRegionAvail(&out);
                return out;
            }
            return ImGui::GetContentRegionAvail();
        }

        float GetCursorPosY()
        {
            if (g_inSmfRender) return g_smf.getCursorPosY();
            return ImGui::GetCursorPosY();
        }

        void SetCursorPosY(float a_localY)
        {
            if (g_inSmfRender) { g_smf.setCursorPosY(a_localY); return; }
            ImGui::SetCursorPosY(a_localY);
        }

        float GetWindowWidth()
        {
            if (g_inSmfRender) return g_smf.getWindowWidth();
            return ImGui::GetWindowWidth();
        }

        void Indent(float a_indentW)
        {
            if (g_inSmfRender) { g_smf.indent(a_indentW); return; }
            ImGui::Indent(a_indentW);
        }

        void Unindent(float a_indentW)
        {
            if (g_inSmfRender) { g_smf.unindent(a_indentW); return; }
            ImGui::Unindent(a_indentW);
        }

        bool IsItemHovered(ImGuiHoveredFlags a_flags)
        {
            if (g_inSmfRender) return g_smf.isItemHovered(a_flags);
            return ImGui::IsItemHovered(a_flags);
        }

        void PushID(const char* a_strId)
        {
            if (g_inSmfRender) { g_smf.pushIDStr(a_strId); return; }
            ImGui::PushID(a_strId);
        }

        void PushID(int a_intId)
        {
            if (g_inSmfRender) { g_smf.pushIDInt(a_intId); return; }
            ImGui::PushID(a_intId);
        }

        void PopID()
        {
            if (g_inSmfRender) { g_smf.popID(); return; }
            ImGui::PopID();
        }

        void PushStyleColor(ImGuiCol a_idx, const ImVec4& a_col)
        {
            if (g_inSmfRender) { g_smf.pushStyleColor(a_idx, a_col); return; }
            ImGui::PushStyleColor(a_idx, a_col);
        }

        void PopStyleColor(int a_count)
        {
            if (g_inSmfRender) { g_smf.popStyleColor(a_count); return; }
            ImGui::PopStyleColor(a_count);
        }

        void PushTextWrapPos(float a_wrapLocalPosX)
        {
            if (g_inSmfRender) { g_smf.pushTextWrapPos(a_wrapLocalPosX); return; }
            ImGui::PushTextWrapPos(a_wrapLocalPosX);
        }

        void PopTextWrapPos()
        {
            if (g_inSmfRender) { g_smf.popTextWrapPos(); return; }
            ImGui::PopTextWrapPos();
        }

        void SameLine(float a_offsetFromStartX, float a_spacing)
        {
            if (g_inSmfRender) { g_smf.sameLine(a_offsetFromStartX, a_spacing); return; }
            ImGui::SameLine(a_offsetFromStartX, a_spacing);
        }

        void Separator()
        {
            if (g_inSmfRender) { g_smf.separator(); return; }
            ImGui::Separator();
        }

        void SetNextItemWidth(float a_itemWidth)
        {
            if (g_inSmfRender) { g_smf.setNextItemWidth(a_itemWidth); return; }
            ImGui::SetNextItemWidth(a_itemWidth);
        }

        void Spacing()
        {
            if (g_inSmfRender) { g_smf.spacing(); return; }
            ImGui::Spacing();
        }

        void Text(const char* a_fmt, ...)
        {
            char buf[4096];
            va_list args;
            va_start(args, a_fmt);
            std::vsnprintf(buf, sizeof(buf), a_fmt, args);
            va_end(args);
            if (g_inSmfRender) {
                g_smf.textUnformatted(buf, nullptr);
            } else {
                ImGui::TextUnformatted(buf);
            }
        }

        void TextColored(const ImVec4& a_col, const char* a_fmt, ...)
        {
            char buf[4096];
            va_list args;
            va_start(args, a_fmt);
            std::vsnprintf(buf, sizeof(buf), a_fmt, args);
            va_end(args);
            if (g_inSmfRender) {
                g_smf.pushStyleColor(ImGuiCol_Text, a_col);
                g_smf.textUnformatted(buf, nullptr);
                g_smf.popStyleColor(1);
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, a_col);
                ImGui::TextUnformatted(buf);
                ImGui::PopStyleColor(1);
            }
        }

        void TextWrapped(const char* a_fmt, ...)
        {
            char buf[4096];
            va_list args;
            va_start(args, a_fmt);
            std::vsnprintf(buf, sizeof(buf), a_fmt, args);
            va_end(args);
            if (g_inSmfRender) {
                g_smf.pushTextWrapPos(0.0f);
                g_smf.textUnformatted(buf, nullptr);
                g_smf.popTextWrapPos();
            } else {
                ImGui::PushTextWrapPos(0.0f);
                ImGui::TextUnformatted(buf);
                ImGui::PopTextWrapPos();
            }
        }

        bool TreeNode(const char* a_label)
        {
            if (g_inSmfRender) return g_smf.treeNode(a_label);
            return ImGui::TreeNode(a_label);
        }

        void TreePop()
        {
            if (g_inSmfRender) { g_smf.treePop(); return; }
            ImGui::TreePop();
        }
    }
}

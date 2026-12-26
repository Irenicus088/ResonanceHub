// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.
//
// Zero-dependency optional SKSE Menu Framework (v2 & v3) bridge.
// Dynamically resolves SKSEMenuFramework.dll cimgui exports via GetProcAddress so
// ResonanceHub runs cleanly BOTH WITH SKSE Menu Framework (PureDark DLSS / FrameGen /
// TRP / HDR / ENB / ReShade / VR 100% native safe — Control Panel, F6 Popup Window,
// Combat Flow HUD Bar, and Floating Inventory Tooltip Cards all routed through SMF)
// AND WITHOUT it (built-in standalone DX11 RenderBridge overlay fallback).

#pragma once

#include <imgui.h>

#include <cstdarg>
#include <cstddef>

namespace ResonanceHub
{
    namespace SMFBridge
    {
        // Detects SKSEMenuFramework.dll at runtime, resolves its cimgui exports,
        // registers all 14 Resonance Hub sections in SMF Control Panel, plus native
        // SMF popup window (AddWindow) and HUD element (RegisterHudElement).
        // Safe no-op if SKSE Menu Framework is not installed.
        bool Register();

        [[nodiscard]] bool  IsConnected() noexcept;
        [[nodiscard]] bool  IsPopupAvailable() noexcept;
        [[nodiscard]] bool  IsHudRegistered() noexcept;
        [[nodiscard]] bool  IsPopupOpen() noexcept;
        void                SetPopupOpen(bool a_open) noexcept;
        void                CloseMainMenu() noexcept;
        [[nodiscard]] float GetVersion() noexcept;
        [[nodiscard]] bool  IsInSmfRender() noexcept;

        struct ScopedSmfRender
        {
            bool prev{ false };
            ScopedSmfRender() noexcept;
            ~ScopedSmfRender() noexcept;
            ScopedSmfRender(const ScopedSmfRender&) = delete;
            ScopedSmfRender& operator=(const ScopedSmfRender&) = delete;
        };
    }

    // Dual-backend Dear ImGui proxy used by HubUI, FlowHudOverlay, and ItemTooltipTracker:
    //   - Standalone DX11 overlay -> calls statically linked ImGui::* directly
    //   - SKSE Menu Framework -> routes through SKSEMenuFramework.dll cimgui ig* C-ABI exports
    namespace UI
    {
        bool   Begin(const char* a_name, bool* a_pOpen = nullptr, ImGuiWindowFlags a_flags = 0);
        void   End();
        void   SetNextWindowPos(const ImVec2& a_pos, ImGuiCond a_cond = 0, const ImVec2& a_pivot = ImVec2(0.0f, 0.0f));
        void   SetNextWindowSize(const ImVec2& a_size, ImGuiCond a_cond = 0);
        void   SetNextWindowSizeConstraints(const ImVec2& a_min, const ImVec2& a_max);
        void   SetNextWindowBgAlpha(float a_alpha);
        void   SetWindowFontScale(float a_scale);
        ImVec2 GetDisplaySize();
        float  GetEmScale();
        double GetTime();
        ImVec2 CalcTextSize(const char* a_text, const char* a_textEnd = nullptr, bool a_hideAfterDoubleHash = false, float a_wrapWidth = -1.0f);
        ImVec2 GetWindowContentRegionMax();
        ImVec2 GetCursorScreenPos();
        float  GetCursorPosX();
        void   SetCursorPosX(float a_localX);
        ImDrawList* GetWindowDrawList();
        void   Dummy(const ImVec2& a_size);
        void   AlignTextToFramePadding();

        void   PushFont(ImFont* a_font);
        void   PopFont();

        void   PushStyleVar(ImGuiStyleVar a_idx, float a_val);
        void   PushStyleVar(ImGuiStyleVar a_idx, const ImVec2& a_val);
        void   PopStyleVar(int a_count = 1);
        ImU32  ColorConvertFloat4ToU32(const ImVec4& a_in);

        void   DrawRectFilled(ImDrawList* a_dl, const ImVec2& a_pMin, const ImVec2& a_pMax, ImU32 a_col, float a_rounding = 0.0f, ImDrawFlags a_flags = 0);
        void   DrawRectFilledMultiColor(ImDrawList* a_dl, const ImVec2& a_pMin, const ImVec2& a_pMax, ImU32 a_colUL, ImU32 a_colUR, ImU32 a_colBR, ImU32 a_colBL);
        void   DrawRect(ImDrawList* a_dl, const ImVec2& a_pMin, const ImVec2& a_pMax, ImU32 a_col, float a_rounding = 0.0f, ImDrawFlags a_flags = 0, float a_thickness = 1.0f);
        void   DrawLine(ImDrawList* a_dl, const ImVec2& a_p1, const ImVec2& a_p2, ImU32 a_col, float a_thickness = 1.0f);

        bool   BeginChild(const char* a_strId, const ImVec2& a_size = ImVec2(0.0f, 0.0f), ImGuiChildFlags a_childFlags = 0, ImGuiWindowFlags a_windowFlags = 0);
        void   EndChild();
        void   BeginDisabled(bool a_disabled = true);
        void   EndDisabled();
        bool   BeginTabBar(const char* a_strId, ImGuiTabBarFlags a_flags = 0);
        void   EndTabBar();
        bool   BeginTabItem(const char* a_label, bool* a_pOpen = nullptr, ImGuiTabItemFlags a_flags = 0);
        void   EndTabItem();
        bool   BeginTable(const char* a_strId, int a_column, ImGuiTableFlags a_flags = 0, const ImVec2& a_outerSize = ImVec2(0.0f, 0.0f), float a_innerWidth = 0.0f);
        void   EndTable();
        void   TableSetupColumn(const char* a_label, ImGuiTableColumnFlags a_flags = 0, float a_initWidthOrWeight = 0.0f, ImGuiID a_userId = 0);
        void   TableHeadersRow();
        void   TableNextRow(ImGuiTableRowFlags a_rowFlags = 0, float a_minRowHeight = 0.0f);
        bool   TableNextColumn();
        bool   BeginTooltip();
        void   EndTooltip();
        bool   Button(const char* a_label, const ImVec2& a_size = ImVec2(0.0f, 0.0f));
        bool   SmallButton(const char* a_label);
        bool   Checkbox(const char* a_label, bool* a_v);
        bool   CollapsingHeader(const char* a_label, ImGuiTreeNodeFlags a_flags = 0);
        bool   Combo(const char* a_label, int* a_currentItem, const char* const a_items[], int a_itemsCount, int a_popupMaxHeightInItems = -1);
        bool   DragFloat(const char* a_label, float* a_v, float a_vSpeed = 1.0f, float a_vMin = 0.0f, float a_vMax = 0.0f, const char* a_format = "%.3f", ImGuiSliderFlags a_flags = 0);
        bool   DragInt(const char* a_label, int* a_v, float a_vSpeed = 1.0f, int a_vMin = 0, int a_vMax = 0, const char* a_format = "%d", ImGuiSliderFlags a_flags = 0);
        bool   SliderFloat(const char* a_label, float* a_v, float a_vMin, float a_vMax, const char* a_format = "%.3f", ImGuiSliderFlags a_flags = 0);
        bool   SliderInt(const char* a_label, int* a_v, int a_vMin, int a_vMax, const char* a_format = "%d", ImGuiSliderFlags a_flags = 0);
        bool   InputText(const char* a_label, char* a_buf, std::size_t a_bufSize, ImGuiInputTextFlags a_flags = 0, ImGuiInputTextCallback a_callback = nullptr, void* a_userData = nullptr);
        ImVec2 GetContentRegionAvail();
        float  GetCursorPosY();
        void   SetCursorPosY(float a_localY);
        float  GetWindowWidth();
        void   Indent(float a_indentW = 0.0f);
        void   Unindent(float a_indentW = 0.0f);
        bool   IsItemHovered(ImGuiHoveredFlags a_flags = 0);
        void   PushID(const char* a_strId);
        void   PushID(int a_intId);
        void   PopID();
        void   PushStyleColor(ImGuiCol a_idx, const ImVec4& a_col);
        void   PopStyleColor(int a_count = 1);
        void   PushTextWrapPos(float a_wrapLocalPosX = 0.0f);
        void   PopTextWrapPos();
        void   SameLine(float a_offsetFromStartX = 0.0f, float a_spacing = -1.0f);
        void   Separator();
        void   SetNextItemWidth(float a_itemWidth);
        void   Spacing();
        void   Text(const char* a_fmt, ...);
        void   TextColored(const ImVec4& a_col, const char* a_fmt, ...);
        void   TextWrapped(const char* a_fmt, ...);
        bool   TreeNode(const char* a_label);
        void   TreePop();
    }
}

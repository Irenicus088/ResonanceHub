// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#include "HubUI.h"
#include "ArtisanHudOverlay.h"
#include "CodexData.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "SMFBridge.h"
#include "ShadowMaskHudOverlay.h"
#include "SuiteController.h"

namespace ResonanceHub
{
    namespace
    {
        const ImVec4 kColGold      { 0.89f, 0.74f, 0.34f, 1.00f };
        const ImVec4 kColGoldBright{ 0.98f, 0.87f, 0.52f, 1.00f };
        const ImVec4 kColAmber     { 0.96f, 0.62f, 0.14f, 1.00f };
        const ImVec4 kColCrimson   { 0.94f, 0.33f, 0.31f, 1.00f };
        const ImVec4 kColCyan      { 0.35f, 0.78f, 0.98f, 1.00f };
        const ImVec4 kColViolet    { 0.74f, 0.45f, 0.98f, 1.00f };
        const ImVec4 kColSky       { 0.45f, 0.72f, 0.98f, 1.00f };
        const ImVec4 kColGreen     { 0.42f, 0.88f, 0.56f, 1.00f };
        const ImVec4 kColMuted     { 0.62f, 0.67f, 0.75f, 1.00f };
        const ImVec4 kColOff       { 0.55f, 0.42f, 0.42f, 1.00f };

        void DrawStatusBadge(bool a_loaded)
        {
            if (a_loaded) {
                UI::TextColored(kColGreen, "%s", Tr("status.active", "[ACTIVE]").c_str());
            } else {
                UI::TextColored(kColOff, "%s", Tr("status.not_installed", "[NOT INSTALLED]").c_str());
            }
        }

        void DrawSectionHeader(const char* a_title, const ImVec4& a_accent)
        {
            UI::Spacing();
            UI::TextColored(a_accent, "%s", a_title);
            UI::Separator();
            UI::Spacing();
        }

        struct HubThemePalette
        {
            ImVec4 windowBg;
            ImVec4 childBg;
            ImVec4 popupBg;
            ImVec4 border;
            ImVec4 text;
            ImVec4 textDisabled;
            ImVec4 frameBg;
            ImVec4 frameBgHovered;
            ImVec4 frameBgActive;
            ImVec4 titleBg;
            ImVec4 titleBgActive;
            ImVec4 checkMark;
            ImVec4 sliderGrab;
            ImVec4 sliderGrabActive;
            ImVec4 button;
            ImVec4 buttonHovered;
            ImVec4 buttonActive;
            ImVec4 header;
            ImVec4 headerHovered;
            ImVec4 headerActive;
            ImVec4 separator;
            ImVec4 tableHeaderBg;
            ImVec4 tableBorderStrong;
        };

        HubThemePalette GetThemePalette(const std::string& a_themeId)
        {
            if (a_themeId == "dragonborn_nordic") {
                return HubThemePalette{
                    ImVec4(0.055f, 0.058f, 0.064f, 0.95f),  // matte charcoal obsidian
                    ImVec4(0.080f, 0.085f, 0.092f, 0.86f),  // iron panel bg
                    ImVec4(0.070f, 0.074f, 0.080f, 0.97f),
                    ImVec4(0.68f, 0.72f, 0.78f, 0.42f),     // brushed Nordic silver border
                    ImVec4(0.94f, 0.92f, 0.87f, 1.00f),     // warm parchment ivory text
                    ImVec4(0.58f, 0.60f, 0.63f, 1.00f),
                    ImVec4(0.11f, 0.12f, 0.13f, 0.95f),
                    ImVec4(0.17f, 0.18f, 0.20f, 1.00f),
                    ImVec4(0.22f, 0.24f, 0.26f, 1.00f),
                    ImVec4(0.06f, 0.06f, 0.07f, 1.00f),
                    ImVec4(0.10f, 0.11f, 0.12f, 1.00f),
                    ImVec4(0.86f, 0.82f, 0.72f, 1.00f),
                    ImVec4(0.72f, 0.75f, 0.80f, 0.92f),
                    ImVec4(0.90f, 0.86f, 0.76f, 1.00f),
                    ImVec4(0.14f, 0.15f, 0.17f, 0.95f),
                    ImVec4(0.23f, 0.24f, 0.27f, 1.00f),
                    ImVec4(0.30f, 0.28f, 0.23f, 1.00f),
                    ImVec4(0.20f, 0.21f, 0.23f, 0.88f),
                    ImVec4(0.28f, 0.29f, 0.32f, 0.95f),
                    ImVec4(0.35f, 0.33f, 0.27f, 1.00f),
                    ImVec4(0.66f, 0.70f, 0.75f, 0.32f),
                    ImVec4(0.11f, 0.12f, 0.13f, 0.96f),
                    ImVec4(0.66f, 0.70f, 0.75f, 0.38f)
                };
            }
            if (a_themeId == "minimal_slate") {
                return HubThemePalette{
                    ImVec4(0.075f, 0.082f, 0.095f, 0.95f),
                    ImVec4(0.098f, 0.106f, 0.122f, 0.85f),
                    ImVec4(0.085f, 0.092f, 0.108f, 0.97f),
                    ImVec4(0.42f, 0.48f, 0.56f, 0.40f),
                    ImVec4(0.92f, 0.94f, 0.97f, 1.00f),
                    ImVec4(0.55f, 0.60f, 0.67f, 1.00f),
                    ImVec4(0.12f, 0.13f, 0.16f, 0.95f),
                    ImVec4(0.17f, 0.19f, 0.23f, 1.00f),
                    ImVec4(0.22f, 0.25f, 0.30f, 1.00f),
                    ImVec4(0.07f, 0.08f, 0.09f, 1.00f),
                    ImVec4(0.11f, 0.12f, 0.14f, 1.00f),
                    ImVec4(0.54f, 0.82f, 0.98f, 1.00f),
                    ImVec4(0.48f, 0.72f, 0.90f, 0.92f),
                    ImVec4(0.64f, 0.86f, 1.00f, 1.00f),
                    ImVec4(0.15f, 0.17f, 0.21f, 0.95f),
                    ImVec4(0.21f, 0.25f, 0.31f, 1.00f),
                    ImVec4(0.26f, 0.32f, 0.40f, 1.00f),
                    ImVec4(0.19f, 0.22f, 0.27f, 0.88f),
                    ImVec4(0.25f, 0.29f, 0.36f, 0.95f),
                    ImVec4(0.30f, 0.36f, 0.45f, 1.00f),
                    ImVec4(0.45f, 0.52f, 0.60f, 0.30f),
                    ImVec4(0.11f, 0.12f, 0.15f, 0.96f),
                    ImVec4(0.45f, 0.52f, 0.60f, 0.35f)
                };
            }
            if (a_themeId == "daedric_crimson") {
                return HubThemePalette{
                    ImVec4(0.065f, 0.038f, 0.044f, 0.96f),
                    ImVec4(0.092f, 0.052f, 0.060f, 0.86f),
                    ImVec4(0.078f, 0.044f, 0.052f, 0.97f),
                    ImVec4(0.78f, 0.22f, 0.24f, 0.52f),
                    ImVec4(0.95f, 0.91f, 0.88f, 1.00f),
                    ImVec4(0.62f, 0.52f, 0.54f, 1.00f),
                    ImVec4(0.13f, 0.07f, 0.08f, 0.95f),
                    ImVec4(0.20f, 0.10f, 0.11f, 1.00f),
                    ImVec4(0.28f, 0.12f, 0.14f, 1.00f),
                    ImVec4(0.07f, 0.04f, 0.05f, 1.00f),
                    ImVec4(0.13f, 0.06f, 0.07f, 1.00f),
                    ImVec4(0.95f, 0.36f, 0.32f, 1.00f),
                    ImVec4(0.84f, 0.26f, 0.26f, 0.92f),
                    ImVec4(0.98f, 0.42f, 0.34f, 1.00f),
                    ImVec4(0.19f, 0.09f, 0.10f, 0.95f),
                    ImVec4(0.30f, 0.13f, 0.14f, 1.00f),
                    ImVec4(0.42f, 0.16f, 0.16f, 1.00f),
                    ImVec4(0.26f, 0.11f, 0.12f, 0.88f),
                    ImVec4(0.36f, 0.14f, 0.16f, 0.95f),
                    ImVec4(0.46f, 0.18f, 0.18f, 1.00f),
                    ImVec4(0.78f, 0.24f, 0.24f, 0.38f),
                    ImVec4(0.14f, 0.07f, 0.08f, 0.96f),
                    ImVec4(0.78f, 0.24f, 0.24f, 0.42f)
                };
            }
            // Default: obsidian_gold
            return HubThemePalette{
                ImVec4(0.045f, 0.055f, 0.085f, 0.95f),
                ImVec4(0.065f, 0.078f, 0.118f, 0.82f),
                ImVec4(0.06f, 0.07f, 0.10f, 0.97f),
                ImVec4(0.83f, 0.69f, 0.22f, 0.45f),
                ImVec4(0.95f, 0.93f, 0.89f, 1.00f),
                ImVec4(0.54f, 0.58f, 0.65f, 1.00f),
                ImVec4(0.09f, 0.11f, 0.17f, 0.95f),
                ImVec4(0.14f, 0.17f, 0.25f, 1.00f),
                ImVec4(0.19f, 0.22f, 0.31f, 1.00f),
                ImVec4(0.05f, 0.06f, 0.10f, 1.00f),
                ImVec4(0.08f, 0.09f, 0.14f, 1.00f),
                ImVec4(0.95f, 0.78f, 0.28f, 1.00f),
                ImVec4(0.83f, 0.69f, 0.22f, 0.92f),
                ImVec4(0.98f, 0.84f, 0.38f, 1.00f),
                ImVec4(0.13f, 0.16f, 0.24f, 0.95f),
                ImVec4(0.24f, 0.22f, 0.16f, 1.00f),
                ImVec4(0.36f, 0.29f, 0.14f, 1.00f),
                ImVec4(0.24f, 0.20f, 0.12f, 0.85f),
                ImVec4(0.34f, 0.28f, 0.15f, 0.95f),
                ImVec4(0.42f, 0.34f, 0.16f, 1.00f),
                ImVec4(0.83f, 0.69f, 0.22f, 0.35f),
                ImVec4(0.10f, 0.12f, 0.18f, 0.95f),
                ImVec4(0.83f, 0.69f, 0.22f, 0.38f)
            };
        }

        void DrawQuickFontButtons(Config& a_cfg, const char* a_idSuffix)
        {
            const std::string lbl = Tr("header.font", "Font:");
            UI::TextColored(kColMuted, "%s", lbl.c_str());
            UI::SameLine();
            static constexpr std::array<std::pair<const char*, float>, 6> kPresets = {{
                { "0.7x",  0.70f },
                { "0.85x", 0.85f },
                { "1x",    1.00f },
                { "1.25x", 1.25f },
                { "1.5x",  1.50f },
                { "2x",    2.00f }
            }};
            for (const auto& [txt, val] : kPresets) {
                const bool active = std::abs(a_cfg.fontScale - val) < 0.06f;
                if (active) {
                    UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.33f, 0.14f, 0.98f));
                }
                const std::string btnId = std::format("{}##qf_{}", txt, a_idSuffix);
                if (UI::SmallButton(btnId.c_str())) {
                    a_cfg.fontScale = val;
                    a_cfg.Save();
                }
                if (active) {
                    UI::PopStyleColor();
                }
                UI::SameLine();
            }
        }

        void DrawLanguageCombo(Config& a_cfg, const char* a_idSuffix, float a_width)
        {
            static std::array<const char*, kSupportedLanguages.size()> kLangLabels{};
            for (std::size_t i = 0; i < kSupportedLanguages.size(); ++i) {
                kLangLabels[i] = kSupportedLanguages[i].label;
            }
            int langIdx = Localization::FindLanguageIndex(a_cfg.language);
            UI::SetNextItemWidth(a_width);
            const std::string comboId = std::format("##LangSel_{}", a_idSuffix);
            if (UI::Combo(comboId.c_str(), &langIdx, kLangLabels.data(), static_cast<int>(kLangLabels.size()))) {
                a_cfg.language = kSupportedLanguages[static_cast<std::size_t>(langIdx)].code;
                a_cfg.Save();
                Localization::GetSingleton().Load(a_cfg.language);
                SuiteController::GetSingleton().SetLastStatus(
                    std::format("{}: {}", Tr("status.lang_changed", "Language switched to"), kLangLabels[static_cast<std::size_t>(langIdx)]));
            }
        }

        std::string PrettyJsonKey(const std::string& a_key)
        {
            std::string out;
            out.reserve(a_key.size() + 8);
            for (std::size_t i = 0; i < a_key.size(); ++i) {
                const char ch = a_key[i];
                if (ch == '_') {
                    out.push_back(' ');
                    continue;
                }
                if (i == 0) {
                    out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
                } else if (std::isupper(static_cast<unsigned char>(ch)) &&
                           !std::isupper(static_cast<unsigned char>(a_key[i - 1])) &&
                           a_key[i - 1] != '_') {
                    out.push_back(' ');
                    out.push_back(ch);
                } else {
                    out.push_back(ch);
                }
            }
            return out;
        }
    }

    HubUI& HubUI::GetSingleton() noexcept
    {
        static HubUI instance;
        return instance;
    }

    void HubUI::InitThemeAndFonts()
    {
        auto& io = ImGui::GetIO();
        io.IniFilename = nullptr;  // Do not clutter Skyrim root folder with imgui.ini
        io.Fonts->TexDesiredWidth = 4096;

        // Persistent static glyph ranges (ImGui reads the pointer lazily during atlas Build())
        static ImVector<ImWchar> s_latinCyrillicRanges;
        if (s_latinCyrillicRanges.empty()) {
            ImFontGlyphRangesBuilder builder;
            builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
            builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
            static constexpr ImWchar kExtraRanges[] = {
                0x00A0, 0x017F,  // Latin-1 Supplement + Latin Extended-A (TR, PL, DE, FR, ES)
                0x2010, 0x2026,  // Dashes, bullets, middle dot, ellipsis
                0x2190, 0x2193,  // Arrows
                0
            };
            builder.AddRanges(kExtraRanges);
            builder.BuildRanges(&s_latinCyrillicRanges);
        }

        // Rasterize at high native size (32px body / 40px header) with oversampling so
        // 1.0x = 18px (crisp) AND 2.0x = 36px (razor-sharp with ZERO upscaling blur!).
        const char* bodyFontPath = std::filesystem::exists("C:/Windows/Fonts/segoeui.ttf")
            ? "C:/Windows/Fonts/segoeui.ttf"
            : (std::filesystem::exists("C:/Windows/Fonts/arial.ttf") ? "C:/Windows/Fonts/arial.ttf" : nullptr);

        if (bodyFontPath) {
            ImFontConfig cfgBody{};
            cfgBody.OversampleH = 2;
            cfgBody.OversampleV = 2;
            _fontBody = io.Fonts->AddFontFromFileTTF(bodyFontPath, 32.0f, &cfgBody, s_latinCyrillicRanges.Data);

            // Merge Simplified Chinese (msyh.ttc) when present on Windows for live 8-language switching
            if (_fontBody && std::filesystem::exists("C:/Windows/Fonts/msyh.ttc")) {
                ImFontConfig cfgCjk{};
                cfgCjk.MergeMode = true;
                cfgCjk.OversampleH = 1;
                cfgCjk.OversampleV = 1;
                cfgCjk.PixelSnapH = true;
                io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/msyh.ttc", 30.0f, &cfgCjk, io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
            }
        }

        const char* headerFontPath = std::filesystem::exists("C:/Windows/Fonts/segoeuib.ttf")
            ? "C:/Windows/Fonts/segoeuib.ttf"
            : (std::filesystem::exists("C:/Windows/Fonts/arialbd.ttf") ? "C:/Windows/Fonts/arialbd.ttf" : bodyFontPath);

        if (headerFontPath) {
            ImFontConfig cfgHdr{};
            cfgHdr.OversampleH = 2;
            cfgHdr.OversampleV = 2;
            _fontHeader = io.Fonts->AddFontFromFileTTF(headerFontPath, 40.0f, &cfgHdr, s_latinCyrillicRanges.Data);

            const char* cjkHdrPath = std::filesystem::exists("C:/Windows/Fonts/msyhbd.ttc")
                ? "C:/Windows/Fonts/msyhbd.ttc"
                : (std::filesystem::exists("C:/Windows/Fonts/msyh.ttc") ? "C:/Windows/Fonts/msyh.ttc" : nullptr);
            if (_fontHeader && cjkHdrPath) {
                ImFontConfig cfgCjkHdr{};
                cfgCjkHdr.MergeMode = true;
                cfgCjkHdr.OversampleH = 1;
                cfgCjkHdr.OversampleV = 1;
                cfgCjkHdr.PixelSnapH = true;
                io.Fonts->AddFontFromFileTTF(cjkHdrPath, 36.0f, &cfgCjkHdr, io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
            }
        }

        if (!_fontBody) {
            _fontBody = io.Fonts->AddFontDefault();
        }
        if (!_fontHeader) {
            _fontHeader = _fontBody;
        }

        // Skyrim Obsidian & Burnished Gold Palette
        auto& st = ImGui::GetStyle();
        st.WindowRounding    = 8.0f;
        st.ChildRounding     = 6.0f;
        st.FrameRounding     = 4.0f;
        st.GrabRounding      = 4.0f;
        st.PopupRounding     = 5.0f;
        st.ScrollbarRounding = 4.0f;
        st.TabRounding       = 4.0f;
        st.WindowBorderSize  = 1.5f;
        st.ChildBorderSize   = 1.0f;
        st.FrameBorderSize   = 1.0f;
        st.WindowPadding     = ImVec2(18.0f, 16.0f);
        st.FramePadding      = ImVec2(10.0f, 6.0f);
        st.ItemSpacing       = ImVec2(10.0f, 8.0f);

        ApplyThemePalette(Config::GetSingleton().uiTheme);
    }

    void HubUI::ApplyThemePalette(const std::string& a_themeId)
    {
        if (!ImGui::GetCurrentContext()) return;
        auto& st = ImGui::GetStyle();
        auto* c = st.Colors;
        const auto p = GetThemePalette(a_themeId);
        c[ImGuiCol_Text]                 = p.text;
        c[ImGuiCol_TextDisabled]         = p.textDisabled;
        c[ImGuiCol_WindowBg]             = p.windowBg;
        c[ImGuiCol_ChildBg]              = p.childBg;
        c[ImGuiCol_PopupBg]              = p.popupBg;
        c[ImGuiCol_Border]               = p.border;
        c[ImGuiCol_BorderShadow]         = ImVec4(0.00f, 0.00f, 0.00f, 0.35f);
        c[ImGuiCol_FrameBg]              = p.frameBg;
        c[ImGuiCol_FrameBgHovered]       = p.frameBgHovered;
        c[ImGuiCol_FrameBgActive]        = p.frameBgActive;
        c[ImGuiCol_TitleBg]              = p.titleBg;
        c[ImGuiCol_TitleBgActive]        = p.titleBgActive;
        c[ImGuiCol_CheckMark]            = p.checkMark;
        c[ImGuiCol_SliderGrab]           = p.sliderGrab;
        c[ImGuiCol_SliderGrabActive]     = p.sliderGrabActive;
        c[ImGuiCol_Button]               = p.button;
        c[ImGuiCol_ButtonHovered]        = p.buttonHovered;
        c[ImGuiCol_ButtonActive]         = p.buttonActive;
        c[ImGuiCol_Header]               = p.header;
        c[ImGuiCol_HeaderHovered]        = p.headerHovered;
        c[ImGuiCol_HeaderActive]         = p.headerActive;
        c[ImGuiCol_Separator]            = p.separator;
        c[ImGuiCol_TableHeaderBg]        = p.tableHeaderBg;
        c[ImGuiCol_TableBorderStrong]    = p.tableBorderStrong;
        c[ImGuiCol_TableBorderLight]     = ImVec4(1.00f, 1.00f, 1.00f, 0.08f);
        c[ImGuiCol_TableRowBg]           = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        c[ImGuiCol_TableRowBgAlt]        = ImVec4(1.00f, 1.00f, 1.00f, 0.03f);
    }

    void HubUI::FinishKeybindCapture(std::uint32_t a_vk)
    {
        _capturingKeybind.store(false);
        auto& cfg = Config::GetSingleton();
        cfg.toggleKeyVK = a_vk;
        cfg.Save();
        SuiteController::GetSingleton().SetLastStatus(
            std::format("Master Hub Hotkey rebound to [{}] and saved to ResonanceHub.json!", Config::VirtualKeyToLabel(a_vk)));
    }

    bool HubUI::JsonCheckbox(nlohmann::json& a_obj, const char* a_key, const char* a_label, bool a_default, bool& a_dirty)
    {
        bool val = a_obj.contains(a_key) && a_obj[a_key].is_boolean() ? a_obj[a_key].get<bool>() : a_default;
        if (UI::Checkbox(a_label, &val)) {
            a_obj[a_key] = val;
            a_dirty = true;
            return true;
        }
        return false;
    }

    bool HubUI::JsonSliderFloat(nlohmann::json& a_obj, const char* a_key, const char* a_label,
        float a_default, float a_min, float a_max, const char* a_fmt, bool& a_dirty)
    {
        float val = a_obj.contains(a_key) && a_obj[a_key].is_number() ? a_obj[a_key].get<float>() : a_default;
        if (UI::SliderFloat(a_label, &val, a_min, a_max, a_fmt)) {
            a_obj[a_key] = val;
            a_dirty = true;
            return true;
        }
        return false;
    }

    bool HubUI::JsonSliderInt(nlohmann::json& a_obj, const char* a_key, const char* a_label,
        int a_default, int a_min, int a_max, bool& a_dirty)
    {
        int val = a_obj.contains(a_key) && a_obj[a_key].is_number() ? a_obj[a_key].get<int>() : a_default;
        if (UI::SliderInt(a_label, &val, a_min, a_max)) {
            a_obj[a_key] = val;
            a_dirty = true;
            return true;
        }
        return false;
    }

    bool HubUI::JsonComboString(nlohmann::json& a_obj, const char* a_key, const char* a_label,
        const char* const* a_values, const char* const* a_labels, int a_count, const char* a_default, bool& a_dirty)
    {
        std::string cur = a_obj.contains(a_key) && a_obj[a_key].is_string() ? a_obj[a_key].get<std::string>() : std::string(a_default);
        int idx = 0;
        for (int i = 0; i < a_count; ++i) {
            if (cur == a_values[i]) { idx = i; break; }
        }
        if (UI::Combo(a_label, &idx, a_labels, a_count)) {
            a_obj[a_key] = a_values[idx];
            a_dirty = true;
            return true;
        }
        return false;
    }

    void HubUI::DrawAdvancedJsonEditor(SuiteModState& a_mod)
    {
        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        std::size_t totalEditableKeys = 0;
        if (a_mod.configJson.is_object()) {
            for (auto it = a_mod.configJson.begin(); it != a_mod.configJson.end(); ++it) {
                if (it->is_object()) totalEditableKeys += it->size();
                else totalEditableKeys++;
            }
        }

        const std::string hdr = std::format("{} — {}.json ({})##AdvJson_{}",
            Tr("adv.header", "Advanced JSON Tuning — Edit EVERY Setting"),
            a_mod.pluginName, totalEditableKeys, a_mod.pluginName);
        if (!UI::CollapsingHeader(hdr.c_str())) {
            return;
        }

        if (!a_mod.configJson.is_object() || a_mod.configJson.empty()) {
            UI::TextColored(kColMuted, "%s", Tr("adv.no_config", "Config JSON not found on disk yet — launch once or save defaults first.").c_str());
            return;
        }

        UI::TextColored(kColMuted, "%s", Tr("adv.hint", "Drag any number (or Ctrl+Click to type an exact value), then click Save & Live Reload below.").c_str());
        UI::Spacing();

        auto renderObjectFields = [&](nlohmann::json& a_obj, const std::string& a_prefix) {
            std::vector<std::string> keys;
            keys.reserve(a_obj.size());
            for (auto it = a_obj.begin(); it != a_obj.end(); ++it) {
                if (!it->is_object()) {
                    keys.push_back(it.key());
                }
            }
            std::sort(keys.begin(), keys.end());

            for (const auto& k : keys) {
                auto& val = a_obj[k];
                const std::string label = std::format("{}##adv_{}_{}", PrettyJsonKey(k), a_prefix, k);

                if (val.is_boolean()) {
                    bool b = val.get<bool>();
                    if (UI::Checkbox(label.c_str(), &b)) {
                        val = b;
                        a_mod.dirty = true;
                    }
                } else if (val.is_number_integer() || val.is_number_unsigned()) {
                    int iv = val.get<int>();
                    UI::SetNextItemWidth(220.0f);
                    if (UI::DragInt(label.c_str(), &iv, 1.0f)) {
                        val = iv;
                        a_mod.dirty = true;
                    }
                } else if (val.is_number_float()) {
                    float fv = val.get<float>();
                    const float speed = (std::abs(fv) <= 5.0f) ? 0.02f : 1.0f;
                    const char* fmt   = (std::abs(fv) <= 5.0f) ? "%.3f" : "%.1f";
                    UI::SetNextItemWidth(220.0f);
                    if (UI::DragFloat(label.c_str(), &fv, speed, -100000.0f, 100000.0f, fmt)) {
                        val = fv;
                        a_mod.dirty = true;
                    }
                } else if (val.is_string()) {
                    std::string sv = val.get<std::string>();
                    char buf[256]{};
                    std::strncpy(buf, sv.c_str(), sizeof(buf) - 1);
                    UI::SetNextItemWidth(280.0f);
                    if (UI::InputText(label.c_str(), buf, sizeof(buf))) {
                        val = std::string(buf);
                        a_mod.dirty = true;
                    }
                } else if (val.is_array() && !val.empty() && val[0].is_number()) {
                    UI::TextColored(kColGold, "%s:", PrettyJsonKey(k).c_str());
                    UI::Indent(14.0f);
                    for (std::size_t idx = 0; idx < val.size(); ++idx) {
                        if (!val[idx].is_number()) continue;
                        float fv = val[idx].get<float>();
                        const float speed = (std::abs(fv) <= 5.0f) ? 0.01f : 1.0f;
                        const char* fmt   = (std::abs(fv) <= 5.0f) ? "%.2f" : "%.1f";
                        const std::string elemLbl = std::format("[{}]##adv_{}_{}_{}", idx, a_prefix, k, idx);
                        UI::SetNextItemWidth(150.0f);
                        if (UI::DragFloat(elemLbl.c_str(), &fv, speed, 0.0f, 1000000.0f, fmt)) {
                            val[idx] = fv;
                            a_mod.dirty = true;
                        }
                        if ((idx + 1) % 3 != 0 && idx + 1 < val.size()) {
                            UI::SameLine();
                        }
                    }
                    UI::Unindent(14.0f);
                }
            }
        };

        UI::PushID(a_mod.pluginName);
        renderObjectFields(a_mod.configJson, "root");

        // Render nested JSON objects (e.g. CombatFlow.json's "flow", "tiers", "overdrive", "passives")
        std::vector<std::string> subObjKeys;
        for (auto it = a_mod.configJson.begin(); it != a_mod.configJson.end(); ++it) {
            if (it->is_object()) {
                subObjKeys.push_back(it.key());
            }
        }
        std::sort(subObjKeys.begin(), subObjKeys.end());
        for (const auto& sk : subObjKeys) {
            UI::Spacing();
            const std::string subHdr = std::format("Section: {} ({} keys)##sub_{}",
                PrettyJsonKey(sk), a_mod.configJson[sk].size(), sk);
            if (UI::TreeNode(subHdr.c_str())) {
                renderObjectFields(a_mod.configJson[sk], sk);
                UI::TreePop();
            }
        }
        UI::PopID();

        UI::Spacing();
        if (UI::Button(std::format("{} {}.json", Tr("btn.save_reload", "Save & Live Reload"), a_mod.pluginName).c_str())) {
            SuiteController::GetSingleton().SaveAndReloadMod(a_mod.id);
        }
    }

    void HubUI::DrawExternalAdvancedJsonEditor(ExternalModState& a_mod, std::size_t a_index)
    {
        std::size_t totalEditableKeys = 0;
        if (a_mod.configJson.is_object()) {
            for (auto it = a_mod.configJson.begin(); it != a_mod.configJson.end(); ++it) {
                if (it->is_object()) totalEditableKeys += it->size();
                else totalEditableKeys++;
            }
        }

        const std::string hdr = std::format("{} — {}.json ({})##AdvExt_{}",
            Tr("adv.header", "Advanced JSON Tuning — Edit EVERY Setting"),
            a_mod.pluginName, totalEditableKeys, a_mod.pluginName);
        if (!UI::CollapsingHeader(hdr.c_str())) {
            return;
        }

        if (!a_mod.configJson.is_object() || a_mod.configJson.empty()) {
            UI::TextColored(kColMuted, "Config JSON not found on disk yet — launch the mod once to generate defaults.");
            return;
        }

        auto renderObjectFields = [&](nlohmann::json& a_obj, const std::string& a_prefix) {
            std::vector<std::string> keys;
            keys.reserve(a_obj.size());
            for (auto it = a_obj.begin(); it != a_obj.end(); ++it) {
                if (!it->is_object()) keys.push_back(it.key());
            }
            std::sort(keys.begin(), keys.end());

            for (const auto& k : keys) {
                auto& val = a_obj[k];
                const std::string label = std::format("{}##extadv_{}_{}_{}", PrettyJsonKey(k), a_mod.pluginName, a_prefix, k);
                if (val.is_boolean()) {
                    bool b = val.get<bool>();
                    if (UI::Checkbox(label.c_str(), &b)) { val = b; a_mod.dirty = true; }
                } else if (val.is_number_integer() || val.is_number_unsigned()) {
                    int iv = val.get<int>();
                    UI::SetNextItemWidth(220.0f);
                    if (UI::DragInt(label.c_str(), &iv, 1.0f)) { val = iv; a_mod.dirty = true; }
                } else if (val.is_number_float()) {
                    float fv = val.get<float>();
                    const float speed = (std::abs(fv) <= 5.0f) ? 0.02f : 1.0f;
                    const char* fmt   = (std::abs(fv) <= 5.0f) ? "%.3f" : "%.1f";
                    UI::SetNextItemWidth(220.0f);
                    if (UI::DragFloat(label.c_str(), &fv, speed, -100000.0f, 100000.0f, fmt)) { val = fv; a_mod.dirty = true; }
                } else if (val.is_string()) {
                    std::string sv = val.get<std::string>();
                    char buf[256]{};
                    std::strncpy(buf, sv.c_str(), sizeof(buf) - 1);
                    UI::SetNextItemWidth(280.0f);
                    if (UI::InputText(label.c_str(), buf, sizeof(buf))) { val = std::string(buf); a_mod.dirty = true; }
                }
            }
        };

        UI::PushID(a_mod.pluginName.c_str());
        renderObjectFields(a_mod.configJson, "root");
        for (auto it = a_mod.configJson.begin(); it != a_mod.configJson.end(); ++it) {
            if (it->is_object()) {
                const std::string subHdr = std::format("Section: {} ({} keys)##extsub_{}",
                    PrettyJsonKey(it.key()), it->size(), it.key());
                if (UI::TreeNode(subHdr.c_str())) {
                    renderObjectFields(*it, it.key());
                    UI::TreePop();
                }
            }
        }
        UI::PopID();

        UI::Spacing();
        if (UI::Button(std::format("Save & Live Reload {}.json##extsave_{}", a_mod.pluginName, a_index).c_str())) {
            SuiteController::GetSingleton().SaveAndReloadExternalMod(a_index);
        }
    }

    void HubUI::Render()
    {
        auto dataLock = SuiteController::GetSingleton().LockData();
        auto& cfg = Config::GetSingleton();
        const bool inSmf = SMFBridge::IsInSmfRender();
        const float uiScale = std::clamp(cfg.uiScale, 0.80f, 1.80f);
        const float fontScale = std::clamp(cfg.fontScale, 0.50f, 2.20f);
        const float emScale = UI::GetEmScale();
        const float layoutScale = std::max({ uiScale, 1.0f + (fontScale - 1.0f) * 0.60f, emScale });

        if (!inSmf) {
            constexpr float kBaseFontRatio = 18.0f / 32.0f;
            ImGui::GetIO().FontGlobalScale = fontScale * kBaseFontRatio;
        }

        const ImVec2 display = UI::GetDisplaySize();
        const ImVec2 winSize(
            std::min(1200.0f * layoutScale, display.x * 0.94f),
            std::min(760.0f * layoutScale, display.y * 0.92f));

        const bool scaleChanged = std::abs(layoutScale - _lastWindowScale) > 0.01f;
        const ImGuiCond sizeCond = scaleChanged ? ImGuiCond_Always : ImGuiCond_FirstUseEver;
        _lastWindowScale = layoutScale;

        UI::SetNextWindowPos(ImVec2((display.x - winSize.x) * 0.5f, (display.y - winSize.y) * 0.5f), ImGuiCond_FirstUseEver);
        UI::SetNextWindowSize(winSize, sizeCond);

        if (inSmf) {
            const auto pal = GetThemePalette(cfg.uiTheme);
            UI::PushStyleColor(ImGuiCol_WindowBg, pal.windowBg);
            UI::PushStyleColor(ImGuiCol_ChildBg, pal.childBg);
            UI::PushStyleColor(ImGuiCol_Border, pal.border);
            UI::PushStyleColor(ImGuiCol_Button, pal.button);
            UI::PushStyleColor(ImGuiCol_ButtonHovered, pal.buttonHovered);
            UI::PushStyleColor(ImGuiCol_ButtonActive, pal.buttonActive);
            UI::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
            UI::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
            UI::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));
        }

        constexpr ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar;

        if (UI::Begin("##ResonanceHubMain", nullptr, flags)) {
            if (inSmf) {
                UI::SetWindowFontScale(fontScale);
            }

            DrawHeaderBar();
            UI::Spacing();

            const float liveEm = UI::GetEmScale();
            const float footerH = std::max(40.0f, 36.0f * liveEm);
            const float bodyHeight = std::max(180.0f, UI::GetContentRegionAvail().y - footerH);
            const float navW = std::min(display.x * 0.34f, 250.0f * std::max(0.95f, liveEm));
            if (UI::BeginChild("##LeftNav", ImVec2(navW, bodyHeight), ImGuiChildFlags_Borders)) {
                if (inSmf) UI::SetWindowFontScale(fontScale);
                DrawNavRail();
            }
            UI::EndChild();

            UI::SameLine();

            if (UI::BeginChild("##RightContent", ImVec2(0.0f, bodyHeight), ImGuiChildFlags_Borders)) {
                if (inSmf) UI::SetWindowFontScale(fontScale);
                switch (_activeTab) {
                case 0:  DrawOverviewTab(); break;
                case 13: DrawTamrielWorldTab(); break;
                case 1:  DrawWeaponResonanceTab(); break;
                case 2:  DrawTrialsOfSkyrimTab(); break;
                case 3:  DrawCombatFlowTab(); break;
                case 4:  DrawArcaneResonanceTab(); break;
                case 5:  DrawEchoesOfTheThuumTab(); break;
                case 6:  DrawRelicResonanceTab(); break;
                case 7:  DrawAegisResonanceTab(); break;
                case 8:  DrawVanguardResonanceTab(); break;
                case 9:  DrawForgeResonanceTab(); break;
                case 14: DrawShadowMaskTab(); break;
                case 15: DrawArtisanServicesTab(); break;
                case 10: DrawChroniclesTab(); break;
                case 11: DrawCodexTab(); break;
                case 12: DrawSettingsTab(); break;
                default: DrawOverviewTab(); break;
                }
            }
            UI::EndChild();

            DrawFooterBar();
        }
        UI::End();

        if (inSmf) {
            UI::PopStyleVar(3);
            UI::PopStyleColor(6);
        }
    }

    void HubUI::RenderTabForSMF(int a_tab)
    {
        auto dataLock = SuiteController::GetSingleton().LockData();
        auto& ctrl = SuiteController::GetSingleton();
        auto& cfg  = Config::GetSingleton();
        const float fontScale = std::clamp(cfg.fontScale, 0.50f, 2.20f);

        UI::SetWindowFontScale(fontScale);
        const float liveEm = UI::GetEmScale();

        const std::string saveAllLbl = Tr("btn.save_reload_all", "Save & Reload All");
        const std::string refreshLbl = Tr("btn.refresh_live", "Refresh Live Data");
        if (UI::Button(saveAllLbl.c_str())) {
            ctrl.SaveAndReloadAll();
        }
        UI::SameLine();
        if (UI::Button(refreshLbl.c_str())) {
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([]() {
                    SuiteController::GetSingleton().RefreshAll();
                });
            }
            ctrl.SetLastStatus(Tr("status.refreshed", "Refreshed live suite data & equipped gear."));
        }
        UI::SameLine();
        DrawQuickFontButtons(cfg, "smf");
        DrawLanguageCombo(cfg, "smf", std::max(145.0f, 145.0f * liveEm));

        UI::TextColored(kColMuted, "Resonance Hub v2.6.1  |  %d / %d %s",
            ctrl.LoadedCount(), ctrl.TotalTrackedCount(), Tr("header.mods_active", "Mods Active").c_str());
        UI::Separator();
        UI::Spacing();

        switch (a_tab) {
        case 0:  DrawOverviewTab(); break;
        case 13: DrawTamrielWorldTab(); break;
        case 14: DrawShadowMaskTab(); break;
        case 15: DrawArtisanServicesTab(); break;
        case 1:  DrawWeaponResonanceTab(); break;
        case 2:  DrawTrialsOfSkyrimTab(); break;
        case 3:  DrawCombatFlowTab(); break;
        case 4:  DrawArcaneResonanceTab(); break;
        case 5:  DrawEchoesOfTheThuumTab(); break;
        case 6:  DrawRelicResonanceTab(); break;
        case 7:  DrawAegisResonanceTab(); break;
        case 8:  DrawVanguardResonanceTab(); break;
        case 9:  DrawForgeResonanceTab(); break;
        case 10: DrawChroniclesTab(); break;
        case 11: DrawCodexTab(); break;
        case 12: DrawSettingsTab(); break;
        default: DrawOverviewTab(); break;
        }

        UI::Spacing();
        DrawFooterBar();

        // Always restore default scale so other mods inside SMF Control Panel are unaffected!
        UI::SetWindowFontScale(1.0f);
    }

    void HubUI::DrawHeaderBar()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& cfg  = Config::GetSingleton();
        const float liveEm = UI::GetEmScale();
        const auto keyLabel = Config::VirtualKeyToLabel(cfg.toggleKeyVK);

        UI::PushFont(_fontHeader);
        UI::TextColored(kColGoldBright, "RESONANCE HUB v2.6.1");
        UI::PopFont();

        UI::SameLine();
        UI::AlignTextToFramePadding();
        UI::TextColored(kColMuted, "  |  %s  (%d / %d %s)",
            Tr("header.subtitle", "Unified All-Mods Launcher").c_str(),
            ctrl.LoadedCount(), ctrl.TotalTrackedCount(),
            Tr("header.mods_active", "Mods Active").c_str());

        // Second compact utility row: quick font scale (0.7x..2x), 8-language selector, Save All, Close
        // Auto-height buttons (0.0f) guarantee ZERO text clipping at 1080p, 1440p, 4K, or SKSE Menu Framework!
        DrawQuickFontButtons(cfg, "hdr");
        DrawLanguageCombo(cfg, "hdr", std::max(145.0f, 145.0f * liveEm));
        UI::SameLine();

        const std::string saveAllLbl = Tr("btn.save_reload_all", "Save & Reload All");
        if (UI::Button(saveAllLbl.c_str(), ImVec2(0.0f, 0.0f))) {
            ctrl.SaveAndReloadAll();
        }
        UI::SameLine();
        const std::string closeLbl = std::format("{} [{}]", Tr("btn.close", "Close"), keyLabel);
        if (UI::Button(closeLbl.c_str(), ImVec2(0.0f, 0.0f))) {
            OverlayRenderer::GetSingleton().SetOpen(false);
        }
        UI::Separator();
    }

    void HubUI::DrawNavRail()
    {
        auto& ctrl = SuiteController::GetSingleton();
        const float btnH = 0.0f;  // Auto-fit font height + FramePadding so 1440p/4K SMF fonts NEVER clip!

        struct NavItem { const char* trKey; const char* fallback; int tab; std::optional<SuiteModId> mod; ImVec4 accent; };
        const std::array<NavItem, 16> items = { {
            { "nav.overview",    "Overview Dashboard",   0,  std::nullopt,                     kColGold },
            { "nav.tamriel",     "Tamriel World & Apps", 13, std::nullopt,                     kColGreen },
            { "nav.artisan",     "Artisan Services NG",  15, SuiteModId::kArtisanServices,     kColGoldBright },
            { "nav.shadowmask",  "ShadowMask",           14, SuiteModId::kShadowMask,          kColViolet },
            { "nav.weapon",      "Weapon Resonance",     1,  SuiteModId::kWeaponResonance,     kColAmber },
            { "nav.trials",      "Trials of Skyrim",     2,  SuiteModId::kTrialsOfSkyrim,      kColCrimson },
            { "nav.combatflow",  "Combat Flow",          3,  SuiteModId::kCombatFlow,          kColCyan },
            { "nav.arcane",      "Arcane Resonance",     4,  SuiteModId::kArcaneResonance,     kColViolet },
            { "nav.thuum",       "Echoes of the Thu'um", 5,  SuiteModId::kEchoesOfTheThuum,    kColSky },
            { "nav.relic",       "Relic Resonance",      6,  SuiteModId::kRelicResonance,      kColGoldBright },
            { "nav.aegis",       "Aegis Resonance",      7,  SuiteModId::kAegisResonance,      kColGreen },
            { "nav.vanguard",    "Vanguard Resonance",   8,  SuiteModId::kVanguardResonance,   kColGoldBright },
            { "nav.forge",       "Forge Resonance",      9,  SuiteModId::kForgeResonance,      kColAmber },
            { "nav.chronicles",  "Chronicles & Ledgers", 10, std::nullopt,                     kColGreen },
            { "nav.codex",       "Codex & Trait Lore",   11, std::nullopt,                     kColGoldBright },
            { "nav.settings",    "Settings & Display",   12, std::nullopt,                     kColGold }
        } };

        for (const auto& item : items) {
            if (item.tab == 1 || item.tab == 10) {
                UI::Spacing();
                UI::Separator();
                UI::Spacing();
            }
            const bool selected = (_activeTab == item.tab);
            if (selected) {
                UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.26f, 0.22f, 0.13f, 0.98f));
                UI::PushStyleColor(ImGuiCol_Border, item.accent);
            } else {
                UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.08f, 0.10f, 0.15f, 0.72f));
                UI::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 1.0f, 1.0f, 0.08f));
            }

            std::string btnTxt = Tr(item.trKey, item.fallback);
            if (item.tab == 13) {
                btnTxt = std::format("{} ({}/{})",
                    Tr("nav.tamriel_short", "Tamriel World"),
                    ctrl.LoadedExternalCount(), static_cast<int>(ctrl.GetExternalMods().size()));
            } else if (item.mod.has_value()) {
                const auto& m = ctrl.GetMod(*item.mod);
                btnTxt += m.dllLoaded ? (m.dirty ? " *" : "") : ("  " + Tr("status.off_tag", "(Off)"));
            }
            btnTxt += std::format("##nav_{}", item.tab);

            if (UI::Button(btnTxt.c_str(), ImVec2(-1.0f, btnH))) {
                _activeTab = item.tab;
                if (_activeTab == 10 || _activeTab == 14) ctrl.RefreshLedgers();
                if (_activeTab == 15) {
                    ctrl.DispatchAction(SuiteModId::kArtisanServices, "refresh");
                    ctrl.RefreshArtisanStateFromDisk();
                }
                if (_activeTab == 12) ctrl.RefreshPresets();
            }
            UI::PopStyleColor(2);
        }
    }

    void HubUI::DrawOverviewTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& cfg  = Config::GetSingleton();
        const bool inSmfPanel = SMFBridge::IsInSmfRender() && !SMFBridge::IsPopupOpen();
        DrawSectionHeader(Tr("overview.header", "UNIFIED ALL-MODS LAUNCHER — ONE KEYBIND FOR EVERY MOD").c_str(), kColGoldBright);
        UI::TextWrapped("%s [%s] — %s",
            Tr("overview.intro", "Launch and configure every installed Tamriel World & Combat Resonance plugin from ONE customizable hotkey").c_str(),
            Config::VirtualKeyToLabel(cfg.toggleKeyVK).c_str(),
            cfg.muteIndividualHotkeys
                ? Tr("overview.single_key_on", "Single-Key Mode: ON (individual mod hotkeys muted)").c_str()
                : Tr("overview.single_key_off", "Single-Key Mode: OFF (individual hotkeys active)").c_str());
        UI::Spacing();

        if (UI::Checkbox(Tr("overview.only_installed", "Show Only Installed Mods").c_str(), &cfg.hideUninstalledOnOverview)) {
            cfg.Save();
        }
        UI::SameLine();
        if (UI::Button(Tr("btn.mute_all_notif", "Mute All Notifications").c_str())) {
            ctrl.SetAllNotificationsEnabled(false);
        }
        UI::SameLine();
        if (UI::Button(Tr("btn.restore_notif", "Restore Notifications").c_str())) {
            ctrl.SetAllNotificationsEnabled(true);
        }
        if (ctrl.HasPreset("Full_Suite_Balanced")) {
            UI::SameLine();
            UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.30f, 0.23f, 0.11f, 0.96f));
            if (UI::Button(Tr("btn.balanced_preset", "Balanced Preset").c_str())) {
                ctrl.LoadSuitePreset("Full_Suite_Balanced");
            }
            UI::PopStyleColor();
        }

        // ---- SECTION A: TAMRIEL WORLD & ECONOMY + DYNAMICALLY REGISTERED OVERLAY MODS ----
        const auto& extMods = ctrl.GetExternalMods();
        std::vector<std::size_t> extOrder;
        extOrder.reserve(extMods.size());
        for (std::size_t i = 0; i < extMods.size(); ++i) {
            if (extMods[i].dllLoaded) extOrder.push_back(i);
        }
        if (!cfg.hideUninstalledOnOverview) {
            for (std::size_t i = 0; i < extMods.size(); ++i) {
                if (!extMods[i].dllLoaded) extOrder.push_back(i);
            }
        }

        if (!extOrder.empty()) {
            DrawSectionHeader(Tr("overview.tamriel_section", "TAMRIEL WORLD & ECONOMY — ONE-CLICK OVERLAY LAUNCHER").c_str(), kColGreen);
            for (std::size_t idx : extOrder) {
                const auto& em = extMods[idx];
                UI::PushID(static_cast<int>(1000 + idx));
                UI::PushStyleColor(ImGuiCol_Border, em.dllLoaded ? em.accent : ImVec4(0.35f, 0.35f, 0.40f, 0.45f));
                if (UI::BeginChild("##ExtCard", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
                    UI::TextColored(em.accent, "%s", em.displayName.c_str());
                    UI::SameLine();
                    DrawStatusBadge(em.dllLoaded);
                    if (!em.defaultHotkey.empty()) {
                        UI::SameLine();
                        if (cfg.muteIndividualHotkeys && em.dllLoaded) {
                            UI::TextColored(kColMuted, "  (%s %s)", em.defaultHotkey.c_str(), Tr("status.muted_by_hub", "muted by Hub").c_str());
                        } else {
                            UI::TextColored(kColMuted, "  (%s: %s)", Tr("status.native_key", "Native").c_str(), em.defaultHotkey.c_str());
                        }
                    }

                    UI::PushStyleColor(ImGuiCol_Text, kColMuted);
                    UI::TextWrapped("%s", em.subtitle.c_str());
                    UI::PopStyleColor();

                    UI::BeginDisabled(!em.dllLoaded);
                    UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.25f, 0.11f, 0.96f));
                    const std::string launchLbl = em.primaryLabel.empty() ? Tr("btn.open_overlay", "Open Overlay") : em.primaryLabel;
                    if (UI::Button(launchLbl.c_str())) {
                        ctrl.LaunchExternalOverlay(idx);
                    }
                    UI::PopStyleColor();
                    if (!inSmfPanel) {
                        UI::SameLine();
                        if (UI::Button(Tr("btn.configure", "Configure").c_str())) {
                            _activeTab = 13;
                        }
                    }
                    UI::EndDisabled();
                }
                UI::EndChild();
                UI::PopStyleColor();
                UI::PopID();
                UI::Spacing();
            }
        }

        // ---- SECTION B: COMBAT & RESONANCE SUITE + INTEGRATED MODULES (11 MODS) ----
        const std::array<ImVec4, 11> accents = { kColAmber, kColCrimson, kColCyan, kColViolet, kColSky, kColGoldBright, kColGreen, kColGoldBright, kColAmber, kColViolet, kColGoldBright };
        const std::array<int, 11> suiteTabIds = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 14, 15 };
        const std::array<std::pair<const char*, const char*>, 11> primaryBtn = {{
            { "act.inspect_blade",  "Inspect Blade" },
            { "act.trial_status",   "Trial Status" },
            { "act.flow_status",    "Flow Status" },
            { "act.inspect_spell",  "Inspect Spell" },
            { "act.inspect_voice",  "Inspect Voice" },
            { "act.inspect_relics", "Inspect Relics" },
            { "act.inspect_aegis",  "Inspect Aegis" },
            { "act.inspect_party",  "Inspect Party" },
            { "act.inspect_craft",  "Inspect Craft" },
            { "act.scan_identity",  "Scan Identity" },
            { "act.scan_artisans",  "Scan Artisans" }
        }};
        const std::array<const char*, 11> primaryAct   = { "inspect", "status", "status", "inspect", "inspect", "inspect", "inspect", "inspect", "inspect", "refresh", "refresh" };
        const std::array<std::pair<const char*, const char*>, 11> secondaryBtn = {{
            { "act.cycle_seal",     "Cycle Seal" },
            { "act.cycle_pact",     "Cycle Pact Tier" },
            { "act.overdrive",      "Overdrive!" },
            { "act.overchannel",    "Overchannel!" },
            { "act.infuse_soul",    "Infuse Soul" },
            { "act.relic_vault",    "Relic Vault" },
            { "act.cycle_seal",     "Cycle Seal" },
            { "act.vanguard_rally", "Vanguard Rally!" },
            { "act.artisan_trance", "Artisan Trance!" },
            { "act.clear_masked",   "Clear Masked Bounties" },
            { "act.collect_orders", "Collect Ready Orders" }
        }};
        const std::array<const char*, 11> secondaryAct = { "cycle_seal", "cycle_pact", "overdrive", "overchannel", "infuse", "vault", "cycle_seal", "rally", "trance", "clear_masked_bounties", "collect_all" };

        std::vector<std::size_t> suiteOrder;
        suiteOrder.reserve(11);
        for (std::size_t i = 0; i < 11; ++i) {
            if (ctrl.GetMod(static_cast<SuiteModId>(i)).dllLoaded) suiteOrder.push_back(i);
        }
        if (!cfg.hideUninstalledOnOverview) {
            for (std::size_t i = 0; i < 11; ++i) {
                if (!ctrl.GetMod(static_cast<SuiteModId>(i)).dllLoaded) suiteOrder.push_back(i);
            }
        }

        if (!suiteOrder.empty()) {
            DrawSectionHeader(Tr("overview.combat_section", "COMBAT & RESONANCE SUITE — ONE-CLICK COMMAND DECK").c_str(), kColGoldBright);
            for (std::size_t i : suiteOrder) {
                const auto id = static_cast<SuiteModId>(i);
                auto& m = ctrl.GetMod(id);
                UI::PushID(static_cast<int>(i));
                UI::PushStyleColor(ImGuiCol_Border, m.dllLoaded ? accents[i] : ImVec4(0.35f, 0.35f, 0.40f, 0.45f));
                if (UI::BeginChild("##ModCard", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
                    UI::TextColored(accents[i], "%s", m.displayName);
                    UI::SameLine();
                    DrawStatusBadge(m.dllLoaded);
                    UI::SameLine();
                    if (id == SuiteModId::kShadowMask || id == SuiteModId::kArtisanServices) {
                        UI::TextColored(kColCyan, "  (Resonance Hub Integrated)");
                    } else if (cfg.muteIndividualHotkeys && m.dllLoaded) {
                        UI::TextColored(kColMuted, "  (%s %s)", m.defaultHotkey, Tr("status.muted_by_hub", "muted by Hub").c_str());
                    } else {
                        UI::TextColored(kColMuted, "  (%s: %s)", Tr("status.native_key", "Native").c_str(), m.defaultHotkey);
                    }

                    UI::PushStyleColor(ImGuiCol_Text, kColMuted);
                    UI::TextWrapped("%s", m.subtitle);
                    UI::PopStyleColor();

                    UI::BeginDisabled(!m.dllLoaded);
                    if (UI::Button(Tr(primaryBtn[i].first, primaryBtn[i].second).c_str())) {
                        ctrl.DispatchAction(id, primaryAct[i]);
                    }
                    UI::SameLine();
                    if (UI::Button(Tr(secondaryBtn[i].first, secondaryBtn[i].second).c_str())) {
                        ctrl.DispatchAction(id, secondaryAct[i]);
                    }
                    if (!inSmfPanel) {
                        UI::SameLine();
                        if (UI::Button(Tr("btn.configure", "Configure").c_str())) {
                            _activeTab = suiteTabIds[i];
                            if (_activeTab == 14) ctrl.RefreshLedgers();
                            if (_activeTab == 15) {
                                ctrl.DispatchAction(SuiteModId::kArtisanServices, "refresh");
                                ctrl.RefreshArtisanStateFromDisk();
                            }
                        }
                    }
                    UI::EndDisabled();
                }
                UI::EndChild();
                UI::PopStyleColor();
                UI::PopID();
                UI::Spacing();
            }
        }

        if (extOrder.empty() && suiteOrder.empty()) {
            UI::Spacing();
            UI::TextColored(kColMuted, "%s", Tr("overview.none_found", "No installed companion mods detected yet. Uncheck 'Show Only Installed Mods' above to see the full ecosystem.").c_str());
        }
    }

    void HubUI::DrawTamrielWorldTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& cfg  = Config::GetSingleton();
        DrawSectionHeader(Tr("tamriel.header", "TAMRIEL WORLD & ECONOMY — LAUNCHER & LIVE CONFIGURATION").c_str(), kColGreen);
        UI::TextWrapped("%s", Tr("tamriel.desc", "All standalone Tamriel World overlays (Bestiary, Renown, Estates, Exchange, Wildland Trials) plus any dynamically registered mods live here. Launch any mod cleanly with one click — and press 'Back to Hub' inside it to return here!").c_str());
        UI::Spacing();

        auto& extMods = ctrl.GetExternalMods();
        for (std::size_t i = 0; i < extMods.size(); ++i) {
            auto& em = extMods[i];
            UI::PushID(static_cast<int>(2000 + i));
            UI::PushStyleColor(ImGuiCol_Border, em.dllLoaded ? em.accent : ImVec4(0.35f, 0.35f, 0.40f, 0.45f));
            if (UI::BeginChild("##WorldModPanel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
                UI::TextColored(em.accent, "%s", em.displayName.c_str());
                UI::SameLine();
                DrawStatusBadge(em.dllLoaded);
                if (em.bridgeRegistered) {
                    UI::SameLine();
                    UI::TextColored(kColCyan, "  [LIVE BRIDGE]");
                }
                if (!em.defaultHotkey.empty()) {
                    UI::SameLine();
                    UI::TextColored(kColMuted, cfg.muteIndividualHotkeys && em.dllLoaded
                        ? "  |  %s: %s (%s)"
                        : "  |  %s: %s",
                        Tr("status.native_key", "Native").c_str(),
                        em.defaultHotkey.c_str(),
                        Tr("status.muted_by_hub", "muted by Hub").c_str());
                }
                UI::TextColored(kColMuted, "%s  |  Config: Data\\SKSE\\Plugins\\%s.json", em.subtitle.c_str(), em.pluginName.c_str());
                UI::Spacing();

                UI::BeginDisabled(!em.dllLoaded);
                UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.34f, 0.26f, 0.11f, 0.98f));
                const std::string openLbl = em.primaryLabel.empty() ? Tr("btn.open_overlay", "Open Overlay") : em.primaryLabel;
                if (UI::Button(openLbl.c_str())) {
                    ctrl.LaunchExternalOverlay(i);
                }
                UI::PopStyleColor();
                UI::SameLine();
                if (UI::Button(Tr("btn.save_reload", "Save & Live Reload").c_str())) {
                    ctrl.SaveAndReloadExternalMod(i);
                }
                if (!em.secondaryAction.empty() && !em.secondaryLabel.empty()) {
                    UI::SameLine();
                    if (UI::Button(em.secondaryLabel.c_str())) {
                        ctrl.DispatchExternalAction(i, em.secondaryAction);
                    }
                }
                UI::EndDisabled();

                if (em.configJson.is_object() && !em.configJson.empty()) {
                    UI::Spacing();
                    if (em.configJson.contains("enabled")) {
                        JsonCheckbox(em.configJson, "enabled", Tr("opt.mod_enabled", "Mod Enabled").c_str(), true, em.dirty);
                        UI::SameLine();
                    }
                    if (em.configJson.contains("pauseGameWhenOpen")) {
                        JsonCheckbox(em.configJson, "pauseGameWhenOpen", Tr("opt.pause_when_open", "Pause Game When Open").c_str(), true, em.dirty);
                    }
                    if (em.configJson.contains("showTargetHudCard")) {
                        UI::SameLine();
                        JsonCheckbox(em.configJson, "showTargetHudCard", Tr("opt.target_hud_card", "Live Combat Target Card").c_str(), true, em.dirty);
                    }
                    if (em.configJson.contains("enablePassiveAuras")) {
                        UI::SameLine();
                        JsonCheckbox(em.configJson, "enablePassiveAuras", Tr("opt.passive_auras", "Hold Passive Auras").c_str(), true, em.dirty);
                    }
                    if (em.configJson.contains("showBarterBanner")) {
                        UI::SameLine();
                        JsonCheckbox(em.configJson, "showBarterBanner", Tr("opt.barter_banner", "Merchant Barter Banner").c_str(), true, em.dirty);
                    }
                    if (em.configJson.contains("fontScale")) {
                        UI::SetNextItemWidth(240.0f);
                        JsonSliderFloat(em.configJson, "fontScale", Tr("settings.font_scale", "Font Size Scale (0.5x - 2.2x)").c_str(), 1.0f, 0.50f, 2.20f, "%.2fx", em.dirty);
                    }
                    if (em.configJson.contains("uiScale")) {
                        UI::SetNextItemWidth(240.0f);
                        JsonSliderFloat(em.configJson, "uiScale", Tr("settings.ui_scale", "Window / Layout Scale").c_str(), 1.0f, 0.80f, 1.80f, "%.2fx", em.dirty);
                    }
                    DrawExternalAdvancedJsonEditor(em, i);
                }
            }
            UI::EndChild();
            UI::PopStyleColor();
            UI::PopID();
            UI::Spacing();
        }
    }

    void HubUI::DrawWeaponResonanceTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kWeaponResonance);
        DrawSectionHeader("WEAPON RESONANCE — LIVING BLADES, BANES, KARMA & SPIRIT", kColAmber);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\WeaponResonance.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Blade (HUD)", ImVec2(160.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Cycle Seal", ImVec2(130.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_seal");
        UI::SameLine();
        if (UI::Button("Rank VI Mythic Ascension", ImVec2(210.0f, 34.0f))) ctrl.DispatchAction(m.id, "ascend");
        UI::SameLine();
        if (UI::Button("Refresh Equipped", ImVec2(150.0f, 34.0f))) ctrl.RequestRefreshEquippedGearAsync();
        UI::SameLine();
        if (UI::Button("Save & Reload", ImVec2(140.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        // v1.8.0 Permanent Live Equipped Weapon Breakdown Card (stays on screen — no vanishing HUD messages!)
        UI::Spacing();
        const auto& gear = ctrl.GetEquippedGear();
        UI::PushStyleColor(ImGuiCol_Border, kColAmber);
        if (UI::BeginChild("##EquippedWeaponLiveCard", ImVec2(0.0f, 175.0f), true)) {
            UI::TextColored(kColGoldBright, "CURRENTLY EQUIPPED WEAPON — LIVE RESONANCE BREAKDOWN");
            UI::Separator();
            auto drawHand = [&](const EquippedWeaponInspect& w) {
                if (!w.equipped) return;
                UI::TextColored(kColAmber, "[%s] %s%s", w.slotLabel.c_str(), w.itemName.c_str(), w.mythic ? "  [RANK VI MYTHIC SPIRIT]" : "");
                if (!w.foundInLedger) {
                    UI::TextColored(kColMuted, "  Not yet awakened in weapon_ledger.json — land hits or kills in combat, then click Refresh Equipped (or reopen Hub).");
                    return;
                }
                UI::Text("  Rank %d  |  XP: %.0f / %.0f  |  Kills: %d  |  Karma: %+.0f",
                    w.rank, w.xp, w.nextRankXp, w.kills, w.karma);
                UI::TextColored(kColGreen, "  Active Rank Bonuses:  +%.1f%% Damage   |   +%.1f%% Crit Chance   |   +%.1f%% Attack Speed",
                    w.rankDamagePct, w.rankCritPct, w.rankSpeedPct);
                if (!w.dominantBane.empty() && w.dominantBaneKills > 0) {
                    UI::TextColored(kColGoldBright, "  Active Enemy Bane:  +%0.1f%% Bonus Damage vs %s  (%d slain)",
                        w.dominantBanePct, w.dominantBane.c_str(), w.dominantBaneKills);
                } else {
                    UI::TextColored(kColMuted, "  Active Enemy Bane:  None yet — slay Undead, Dragons, Bandits, Daedra, Animals, or Dwemer to build Bane.");
                }
                if (!w.seals.empty()) {
                    for (const auto& sl : w.seals) {
                        UI::TextColored(kColCyan, "  Active Seal [%s]: %s", sl.c_str(), Codex::DescribeWeaponSeal(sl));
                    }
                } else {
                    UI::TextColored(kColMuted, "  Active Seals: None yet (unlocks organically at Ranks II, IV, and VI).");
                }
            };
            if (!gear.valid || (!gear.rightWeapon.equipped && !gear.leftWeapon.equipped)) {
                UI::TextColored(kColMuted, "Equip a weapon in-game (Right or Left Hand) to see its exact live Rank, Damage %, Enemy Bane %, and Seal effects here.");
            } else {
                drawHand(gear.rightWeapon);
                if (gear.leftWeapon.equipped) {
                    UI::Spacing();
                    drawHand(gear.leftWeapon);
                }
            }
        }
        UI::EndChild();
        UI::PopStyleColor();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kPersistVals[]   = { "hybrid", "global_json", "cosave" };
        static const char* kPersistLabels[] = { "Hybrid (Cosave + Cross-Save JSON)", "Global JSON (Pure Cross-Save)", "Classic Per-Save Cosave Only" };

        if (!m.configJson.contains("persistence") || !m.configJson["persistence"].is_object()) m.configJson["persistence"] = nlohmann::json::object();
        if (!m.configJson.contains("xp") || !m.configJson["xp"].is_object()) m.configJson["xp"] = nlohmann::json::object();
        if (!m.configJson.contains("raceCounters") || !m.configJson["raceCounters"].is_object()) m.configJson["raceCounters"] = nlohmann::json::object();
        if (!m.configJson.contains("karma") || !m.configJson["karma"].is_object()) m.configJson["karma"] = nlohmann::json::object();

        JsonCheckbox(m.configJson, "enabled", "Enable Weapon Resonance", true, m.dirty);
        JsonComboString(m.configJson["persistence"], "mode", "Persistence Mode", kPersistVals, kPersistLabels, 3, "hybrid", m.dirty);
        JsonSliderFloat(m.configJson["xp"], "multiplier", "Global XP Multiplier", 1.0f, 0.25f, 5.0f, "%.2fx", m.dirty);
        JsonSliderFloat(m.configJson, "maxTotalDamageMultiplier", "Max Total Damage Multiplier Cap", 2.50f, 1.05f, 4.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson["raceCounters"], "enabled", "Enable Race & Enemy Counter-Effects", true, m.dirty);
        JsonCheckbox(m.configJson, "autoAwakenSeals", "Enable Auto-Awakening Organic Combat Seals", true, m.dirty);
        JsonCheckbox(m.configJson["karma"], "enabled", "Enable Purifier vs. Bloodreaver Karma Axis", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications", true, m.dirty);
        JsonCheckbox(m.configJson, "enableVisualShaders", "Show Visual Effect Shaders", true, m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawTrialsOfSkyrimTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kTrialsOfSkyrim);
        DrawSectionHeader("TRIALS OF SKYRIM — AFFIXES, CHAMPIONS, DELVE DEPTH & NEMESIS", kColCrimson);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\TrialsOfSkyrim.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Show Trial & Nemesis Status", ImVec2(225.0f, 34.0f))) ctrl.DispatchAction(m.id, "status");
        UI::SameLine();
        if (UI::Button("Cycle Pact Tier (I-III)", ImVec2(195.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_pact");
        UI::SameLine();
        if (UI::Button("Save & Live Reload", ImVec2(175.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kScopeVals[]   = { "per_character", "global" };
        static const char* kScopeLabels[] = { "Per-Character Isolated (Recommended)", "Global Shared Across Saves" };

        JsonCheckbox(m.configJson, "enabled", "Enable Trials of Skyrim", true, m.dirty);
        JsonCheckbox(m.configJson, "enableTrueHudBossBars", "Native TrueHUD Boss Health Bars (Champions & Nemeses)", true, m.dirty);
        JsonSliderFloat(m.configJson, "dungeonTrialChance", "Dungeon Trial Trigger Chance (0.50 = 50% of dungeons)", 1.0f, 0.0f, 1.0f, "%.2f", m.dirty);
        JsonSliderFloat(m.configJson, "lootRewardMultiplier", "Bounty & Gold Loot Economy Multiplier (0 = None)", 0.65f, 0.0f, 3.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "combatModSafeMode", "Modern Combat Safe Mode (BFCO / MCO / EldenRim anti-oneshot clamps)", false, m.dirty);
        JsonCheckbox(m.configJson, "enableDynamicLevelScaling", "Dynamic Level Scaling (1x Std / 2x Elite / 3x Nemesis 120->200)", false, m.dirty);
        JsonCheckbox(m.configJson, "enableNemesisMimicry", "Nemesis Technique Mimicry (Learns Shouts, Spells & Weapon Arts)", true, m.dirty);
        JsonSliderInt(m.configJson, "defaultPactTier", "Default Trial Pact Tier (1-3 Affixes)", 1, 1, 3, m.dirty);
        JsonComboString(m.configJson, "nemesisLedgerScope", "Nemesis Ledger Scope", kScopeVals, kScopeLabels, 2, "per_character", m.dirty);
        JsonCheckbox(m.configJson, "enableDeathAlternativeCompat", "Death Alternative Compat (Shades of Mortality / Acheron / Shadow of Skyrim)", true, m.dirty);
        JsonCheckbox(m.configJson, "namedBossesAlwaysChampion", "Named / Unique Dungeon Bosses Always Become Champions", false, m.dirty);
        JsonCheckbox(m.configJson, "namedBossGuaranteedNemesis", "Named / Unique Dungeon Bosses Always Manifest as Nemeses (Boss Loot Hunting!)", false, m.dirty);
        JsonCheckbox(m.configJson, "enableDungeonEscalation", "Enable Dungeon Revisit Escalation (Delve Depth I-V)", true, m.dirty);
        JsonSliderFloat(m.configJson, "baseChampionChance", "Base Champion Spawn Chance", 0.22f, 0.0f, 0.85f, "%.2f", m.dirty);
        JsonCheckbox(m.configJson, "enableBossChestScaling", "Enable Scaled Boss Chest Rewards", true, m.dirty);
        JsonCheckbox(m.configJson, "enableBonusSoulGemRewards", "Enable Level-Gated Bonus Soul Gem Rewards (Petty -> Black by Player Level)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications", true, m.dirty);
        JsonCheckbox(m.configJson, "quietNotifications", "Quiet Mode (Hide routine Trial / Champion / Chest banners; keep Nemesis alerts)", false, m.dirty);

        UI::Spacing();
        DrawSectionHeader("OPTIONAL DUNGEON REINFORCEMENTS (MOD-AWARE SPAWNER · ZERO BLOAT)", kColAmber);
        JsonCheckbox(m.configJson, "enableDungeonReinforcements", "Enable Extra Dungeon Reinforcements (Family-Matched Vanilla & Modded Pool)", false, m.dirty);
        JsonSliderInt(m.configJson, "reinforcementBaseExtraCount", "Base Extra Enemies Per Dungeon Cell", 2, 0, 12, m.dirty);
        JsonSliderFloat(m.configJson, "reinforcementPerFollowerCount", "Extra Enemies Per Active Follower (Vanguard Synergy)", 1.0f, 0.0f, 4.0f, "%.1f", m.dirty);
        JsonSliderInt(m.configJson, "reinforcementMaxPerCell", "Max Extra Reinforcements Per Cell (FPS Safety Cap)", 8, 1, 20, m.dirty);
        JsonCheckbox(m.configJson, "reinforcementIncludeModdedEnemies", "Pull Family-Matched Enemies From Modded Plugins (Lawless, 4thUnknown, Mihail, etc.)", true, m.dirty);
        JsonCheckbox(m.configJson, "reinforcementPreventReverseLoot", "Prevent Storing Items in Spawned Corpses (Zero Save Baking)", true, m.dirty);

        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawCombatFlowTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kCombatFlow);
        DrawSectionHeader("COMBAT FLOW — KINETIC MOMENTUM, PARRY & OVERDRIVE", kColCyan);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\CombatFlow.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Show Flow Meter Status", ImVec2(200.0f, 34.0f))) ctrl.DispatchAction(m.id, "status");
        UI::SameLine();
        if (UI::Button("Activate Overdrive!", ImVec2(180.0f, 34.0f))) ctrl.DispatchAction(m.id, "overdrive");
        UI::SameLine();
        if (UI::Button("Save & Live Reload", ImVec2(175.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        auto& hubCfg = Config::GetSingleton();
        JsonCheckbox(m.configJson, "enabled", "Enable Combat Flow", true, m.dirty);
        JsonCheckbox(m.configJson, "autoTriggerOverdrive", "Smart Auto-Overdrive at 100 Flow (Only With Living Foes)", false, m.dirty);
        JsonCheckbox(m.configJson, "enableWeaponPassives", "Enable 6 Weapon-Class Flow Passives", true, m.dirty);

        // Native Controller / Gamepad Overdrive Button selector (exact XInput masks from BSWin32GamepadDevice::Key)
        static constexpr int kPadCodes[] = { 0, 64, 128, 256, 512, 1, 2, 4, 8, 32 };
        static const char* kPadLabels[] = {
            "Disabled (Keyboard / Auto)",
            "Left Stick Click (L3)",
            "Right Stick Click (R3)",
            "Left Bumper (LB / L1)",
            "Right Bumper (RB / R1)",
            "D-Pad Up",
            "D-Pad Down",
            "D-Pad Left",
            "D-Pad Right",
            "Back / Select"
        };
        int curPad = (m.configJson.contains("overdriveGamepadButton") && m.configJson["overdriveGamepadButton"].is_number())
            ? m.configJson["overdriveGamepadButton"].get<int>() : 0;
        int padIdx = 0;
        for (int i = 0; i < 10; ++i) {
            if (curPad == kPadCodes[i]) { padIdx = i; break; }
        }
        if (UI::Combo("Controller / Gamepad Overdrive Button", &padIdx, kPadLabels, 10)) {
            m.configJson["overdriveGamepadButton"] = kPadCodes[padIdx];
            m.dirty = true;
        }

        // Dedicated single-key Keyboard Overdrive selector (DirectInput scan codes)
        static constexpr int kOdKeyCodes[] = { 0, 47, 45, 34, 46, 48, 33, 20, 19, 56, 58 };
        static const char* kOdKeyLabels[] = {
            "Default (Shift + F9)",
            "V Key",
            "X Key",
            "G Key",
            "C Key",
            "B Key",
            "F Key",
            "T Key",
            "R Key",
            "Left Alt",
            "Caps Lock"
        };
        int curOdKey = (m.configJson.contains("overdriveHotkey") && m.configJson["overdriveHotkey"].is_number())
            ? m.configJson["overdriveHotkey"].get<int>() : 0;
        int odKeyIdx = 0;
        for (int i = 0; i < 11; ++i) {
            if (curOdKey == kOdKeyCodes[i]) { odKeyIdx = i; break; }
        }
        if (UI::Combo("Dedicated Keyboard Overdrive Hotkey", &odKeyIdx, kOdKeyLabels, 11)) {
            m.configJson["overdriveHotkey"] = kOdKeyCodes[odKeyIdx];
            m.dirty = true;
        }

        // Nested flow & overdrive curated sliders (bound to exact CombatFlow.json sub-objects!)
        if (!m.configJson.contains("flow") || !m.configJson["flow"].is_object()) {
            m.configJson["flow"] = nlohmann::json::object();
        }
        if (!m.configJson.contains("overdrive") || !m.configJson["overdrive"].is_object()) {
            m.configJson["overdrive"] = nlohmann::json::object();
        }
        JsonSliderFloat(m.configJson["flow"], "perfectParryWindow", "Perfect Parry Window (sec)", 0.45f, 0.15f, 1.0f, "%.2fs", m.dirty);
        JsonSliderFloat(m.configJson["overdrive"], "minFlow", "Overdrive Minimum Flow Threshold", 85.0f, 50.0f, 100.0f, "%.0f Flow", m.dirty);
        JsonSliderFloat(m.configJson["overdrive"], "duration", "Overdrive Duration (sec)", 8.0f, 4.0f, 25.0f, "%.1fs", m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Text Notifications", true, m.dirty);
        JsonCheckbox(m.configJson, "enableVisualShaders", "Show Visual Effect Shaders", true, m.dirty);

        UI::Spacing();
        UI::TextColored(kColGoldBright, "On-Screen Visual Flow Meter Bar (Resonance Hub HUD):");
        if (UI::Checkbox("Show Live Visual Flow Meter Bar on Screen", &hubCfg.enableFlowBar)) {
            hubCfg.Save();
        }
        static const char* kBarPositions[] = { "Bottom-Center (Above Health/Stamina)", "Bottom-Left", "Top-Left", "Top-Center" };
        if (UI::Combo("Visual Flow Bar Position", &hubCfg.flowBarPosition, kBarPositions, 4)) {
            hubCfg.Save();
        }

        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawArcaneResonanceTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kArcaneResonance);
        DrawSectionHeader("ARCANE RESONANCE — SPELL MASTERY, 5 REACTIONS & OVERCHANNEL", kColViolet);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\ArcaneResonance.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Spell", ImVec2(140.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Overchannel!", ImVec2(140.0f, 34.0f))) ctrl.DispatchAction(m.id, "overchannel");
        UI::SameLine();
        if (UI::Button("Cycle Seal", ImVec2(125.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_seal");
        UI::SameLine();
        if (UI::Button("Ascend VI", ImVec2(125.0f, 34.0f))) ctrl.DispatchAction(m.id, "ascend");
        UI::SameLine();
        if (UI::Button("Save & Reload", ImVec2(145.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kPersistVals[]   = { "hybrid", "global_json", "cosave" };
        static const char* kPersistLabels[] = { "Hybrid (Cosave + Cross-Save JSON)", "Global JSON (Pure Cross-Save)", "Classic Per-Save Cosave Only" };

        JsonCheckbox(m.configJson, "enabled", "Enable Arcane Resonance", true, m.dirty);
        JsonComboString(m.configJson, "persistenceMode", "Persistence Mode", kPersistVals, kPersistLabels, 3, "hybrid", m.dirty);
        JsonSliderFloat(m.configJson, "globalXpMultiplier", "Global Spell XP Multiplier", 1.0f, 0.25f, 5.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "enableElementalReactions", "Enable 5 Live Elemental Reactions", true, m.dirty);
        JsonCheckbox(m.configJson, "enableSpellMastery", "Enable Per-Spell Mastery (Ranks I-VI)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableOverchannel", "Enable Active Arcane Overchannel", true, m.dirty);
        JsonCheckbox(m.configJson, "enableSpellweavingBonus", "Enable +12% Spellweaving Alternating Bonus", true, m.dirty);
        JsonSliderFloat(m.configJson, "reactionCooldownSeconds", "Per-Target Reaction Cooldown (sec)", 3.5f, 0.5f, 10.0f, "%.1fs", m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawEchoesOfTheThuumTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kEchoesOfTheThuum);
        DrawSectionHeader("ECHOES OF THE THU'UM — SHOUT MASTERY & DRAGON SOUL INFUSIONS", kColSky);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\EchoesOfTheThuum.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Voice", ImVec2(145.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Infuse Dragon Soul / VI", ImVec2(205.0f, 34.0f))) ctrl.DispatchAction(m.id, "infuse");
        UI::SameLine();
        if (UI::Button("Cycle Aspect", ImVec2(140.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_aspect");
        UI::SameLine();
        if (UI::Button("Save & Reload", ImVec2(150.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kPersistVals[]   = { "hybrid", "global_json", "cosave" };
        static const char* kPersistLabels[] = { "Hybrid (Cosave + Cross-Save JSON)", "Global JSON (Pure Cross-Save)", "Classic Per-Save Cosave Only" };

        JsonCheckbox(m.configJson, "enabled", "Enable Echoes of the Thu'um", true, m.dirty);
        JsonComboString(m.configJson, "persistenceMode", "Persistence Mode", kPersistVals, kPersistLabels, 3, "hybrid", m.dirty);
        JsonSliderFloat(m.configJson, "globalXpMultiplier", "Global Shout XP Multiplier", 1.0f, 0.25f, 5.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "enableDragonSoulInfusions", "Enable Dragon Soul Infusions (Tiers I-III + VI)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableThuumResonanceCombo", "Enable 6s Thu'um Resonance Finisher Window", true, m.dirty);
        JsonCheckbox(m.configJson, "enableCombatCooldownRefund", "Enable Combat Cooldown Refund (Kills & Heavy Hits)", true, m.dirty);
        JsonSliderFloat(m.configJson, "cooldownRefundPerKillSec", "Cooldown Shaved Per Kill (sec)", 3.5f, 0.0f, 12.0f, "-%.1fs", m.dirty);
        JsonCheckbox(m.configJson, "enableDraconicAspects", "Enable 6 Organic Draconic Aspects", true, m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawRelicResonanceTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kRelicResonance);
        DrawSectionHeader("RELIC RESONANCE — MYTHIC DUNGEON LOOT, PURE & AWAKENED RELICS", kColGoldBright);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\RelicResonance.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Equipped (HUD)", ImVec2(175.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Relic Vault", ImVec2(125.0f, 34.0f))) ctrl.DispatchAction(m.id, "vault");
        UI::SameLine();
        if (UI::Button("Attune / Scan Bag", ImVec2(155.0f, 34.0f))) ctrl.DispatchAction(m.id, "attune");
        UI::SameLine();
        if (UI::Button("Refresh Equipped", ImVec2(145.0f, 34.0f))) ctrl.RequestRefreshEquippedGearAsync();
        UI::SameLine();
        if (UI::Button("Save & Reload", ImVec2(135.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        // v1.8.0 Permanent Live Equipped Relics Breakdown Card
        UI::Spacing();
        const auto& gear = ctrl.GetEquippedGear();
        UI::PushStyleColor(ImGuiCol_Border, kColGoldBright);
        if (UI::BeginChild("##EquippedRelicsLiveCard", ImVec2(0.0f, 155.0f), true)) {
            UI::TextColored(kColGoldBright, "CURRENTLY EQUIPPED RELICS — LIVE TRAIT & AWAKENING BREAKDOWN");
            UI::Separator();
            if (!gear.valid || gear.relics.empty()) {
                UI::TextColored(kColMuted, "No Relics currently equipped (or relic_ledger.json not yet synced). Loot dungeon chests/bosses and equip a Relic to inspect it permanently here.");
            } else {
                for (const auto& r : gear.relics) {
                    const ImVec4 col = (r.rarityLevel >= 4) ? kColGoldBright
                                     : (r.rarityLevel == 3) ? kColViolet
                                     : (r.rarityLevel == 2) ? kColCyan
                                                            : kColGreen;
                    UI::TextColored(col, "[%s] %s  (%s %s · Found in %s)",
                        r.slotLabel.c_str(), r.name.c_str(), r.rarity.c_str(), r.kind.c_str(), r.origin.c_str());
                    if (!r.primaryTrait.empty()) {
                        UI::TextWrapped("  Trait: %s%s — %s", r.primaryTrait.c_str(),
                            r.pureSuppressed ? " [SUPPRESSED: ENCHANTED]" : "", Codex::DescribeRelicTrait(r.primaryTrait));
                    }
                    if (!r.secondaryTrait.empty()) {
                        UI::TextWrapped("  2nd Trait: %s — %s", r.secondaryTrait.c_str(), Codex::DescribeRelicTrait(r.secondaryTrait));
                    }
                    if (!r.awakening.empty()) {
                        if (r.awakened) {
                            UI::TextColored(kColGoldBright, "  Awakening [ACTIVE]: %s — %s", r.awakening.c_str(), Codex::DescribeRelicAwakening(r.awakening));
                        } else {
                            UI::TextColored(kColMuted, "  Awakening (%d / %d kills): %s — %s",
                                r.kills, r.threshold, r.awakening.c_str(), Codex::DescribeRelicAwakening(r.awakening));
                        }
                    }
                }
            }
        }
        UI::EndChild();
        UI::PopStyleColor();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        JsonCheckbox(m.configJson, "enabled", "Enable Relic Resonance", true, m.dirty);
        JsonCheckbox(m.configJson, "combatModSafeMode", "Modern Combat Safe Mode (BFCO / MCO / EldenRim damage clamps)", false, m.dirty);
        JsonSliderFloat(m.configJson, "dungeonChestChance", "Dungeon Chest Drop Chance", 0.55f, 0.0f, 1.0f, "%.2f", m.dirty);
        JsonSliderFloat(m.configJson, "bossChestChance", "Boss / Locked Chest Drop Chance", 0.95f, 0.0f, 1.0f, "%.2f", m.dirty);
        JsonSliderFloat(m.configJson, "enemyDropChance", "Strong Enemy / Boss Corpse Drop Chance", 0.35f, 0.0f, 1.0f, "%.2f", m.dirty);
        JsonSliderFloat(m.configJson, "mythicWeightMultiplier", "Mythic / Relic Rarity Weight Multiplier", 1.0f, 0.2f, 4.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "enablePureUnenchantableTraits", "Enable Pure Unenchantable Relics (Quicksilver / Adamant Shell)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableEnchantmentAmplifiers", "Enable Enchantment Amplifiers (Arcane Conduit / Runic Vessel)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableUnarmedScalingRelics", "Enable Unarmed-Scaling Weapons & Bows (Fistbound / Iron-Draw)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableKillAwakeningPowers", "Enable Kill-Unlocked Awakening Powers (Relic & Mythic)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableTrialsSynergy", "Enable Trials of Skyrim Synergy (Champions, Nemeses & Delve Depth)", true, m.dirty);
        JsonCheckbox(m.configJson, "locationAppropriateDrops", "Location-Aware & Strict Level-Tier Loot Filtering", true, m.dirty);
        JsonCheckbox(m.configJson, "upgradeExistingLootOnly", "Leveled-List Purist Mode (ONLY upgrade existing chest/enemy gear)", false, m.dirty);
        JsonCheckbox(m.configJson, "enableJewelryRelics", "Enable Jewelry Relics (Rings, Necklaces/Amulets & Circlets)", true, m.dirty);
        JsonCheckbox(m.configJson, "prioritizeUniqueBossGear", "Prioritize Unique & Pre-Enchanted Signature Gear on Boss/Nemesis Drops", true, m.dirty);
        JsonCheckbox(m.configJson, "enableDropSounds", "Play 4-Tier Rarity Discovery Sounds", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show Discovery & Awakening HUD Notifications", true, m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawAegisResonanceTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kAegisResonance);
        DrawSectionHeader("AEGIS RESONANCE — LIVING ARMOR, DAMAGE ADAPTATION & SHIELDS", kColGreen);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\AegisResonance.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Suit (HUD)", ImVec2(155.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Cycle Aegis Seal", ImVec2(145.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_seal");
        UI::SameLine();
        if (UI::Button("Rank VI Eternal Aegis", ImVec2(180.0f, 34.0f))) ctrl.DispatchAction(m.id, "ascend");
        UI::SameLine();
        if (UI::Button("Refresh Worn", ImVec2(130.0f, 34.0f))) ctrl.RequestRefreshEquippedGearAsync();
        UI::SameLine();
        if (UI::Button("Save & Reload", ImVec2(135.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        // v1.8.0 Permanent Live Worn Aegis Armor & Shield Breakdown Card
        UI::Spacing();
        const auto& gear = ctrl.GetEquippedGear();
        UI::PushStyleColor(ImGuiCol_Border, kColGreen);
        if (UI::BeginChild("##EquippedAegisLiveCard", ImVec2(0.0f, 150.0f), true)) {
            UI::TextColored(kColGreen, "CURRENTLY WORN LIVING ARMOR & SHIELD — LIVE ADAPTATION BREAKDOWN");
            UI::Separator();
            if (!gear.valid || gear.armors.empty()) {
                UI::TextColored(kColMuted, "No Living Armor pieces awakened in aegis_ledger.json yet — take or block hits in combat, then click Refresh Worn.");
            } else {
                for (const auto& a : gear.armors) {
                    UI::TextColored(a.eternal ? kColGoldBright : kColGreen, "%s (%s · Rank %d · %.0f XP · %d Hits / %d Blocks)%s",
                        a.name.c_str(), a.armorClass.c_str(), a.rank, a.xp, a.hits, a.blocks, a.eternal ? "  [ETERNAL AEGIS VI]" : "");
                    UI::TextWrapped("  Dominant Adaptation [%s]: %s", a.dominantMemory.c_str(), Codex::DescribeAegisMemory(a.dominantMemory));
                    for (const auto& sl : a.seals) {
                        UI::TextColored(kColCyan, "  Seal [%s]: %s", sl.c_str(), Codex::DescribeAegisSeal(sl));
                    }
                }
            }
        }
        UI::EndChild();
        UI::PopStyleColor();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kPersistVals[]   = { "hybrid", "global_json", "cosave" };
        static const char* kPersistLabels[] = { "Hybrid (Cosave + Cross-Save JSON)", "Global JSON (Pure Cross-Save)", "Classic Per-Save Cosave Only" };

        JsonCheckbox(m.configJson, "enabled", "Enable Aegis Resonance", true, m.dirty);
        JsonComboString(m.configJson, "persistenceMode", "Persistence Mode", kPersistVals, kPersistLabels, 3, "hybrid", m.dirty);
        JsonCheckbox(m.configJson, "combatModSafeMode", "Modern Combat Safe Mode (BFCO / MCO / EldenRim clamps)", false, m.dirty);
        JsonSliderFloat(m.configJson, "globalXpMultiplier", "Global Armor & Shield XP Multiplier", 1.0f, 0.25f, 5.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "enableDamageAdaptation", "Enable Permanent 6-Type Damage Scar Adaptation", true, m.dirty);
        JsonCheckbox(m.configJson, "enableLiveAdaptiveStacks", "Enable Mid-Battle Dynamic Adaptation Stacks (up to 5x)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableArmorClassEvolution", "Enable Heavy / Light / Mage Robe Class Evolution Trees", true, m.dirty);
        JsonCheckbox(m.configJson, "enableShieldMastery", "Enable Living Shield Mastery, Reflect & Shockwave Bash", true, m.dirty);
        JsonCheckbox(m.configJson, "enableAegisSeals", "Enable 6 Organic Aegis Seals (Ranks I, III, V)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableEternalAscension", "Enable Rank VI Eternal Aegis & Last Stand Bastion", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications", true, m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawVanguardResonanceTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kVanguardResonance);
        DrawSectionHeader("VANGUARD RESONANCE — LIVING FOLLOWERS, ROLES & TAG-TEAM COMBOS", kColGoldBright);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\VanguardResonance.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Party", ImVec2(140.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Vanguard Rally!", ImVec2(150.0f, 34.0f))) ctrl.DispatchAction(m.id, "rally");
        UI::SameLine();
        if (UI::Button("Cycle Oath Seal", ImVec2(150.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_seal");
        UI::SameLine();
        if (UI::Button("Eternal Oath VI", ImVec2(150.0f, 34.0f))) ctrl.DispatchAction(m.id, "ascend");
        UI::SameLine();
        if (UI::Button("Save & Reload", ImVec2(145.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kPersistVals[]   = { "hybrid", "global_json", "cosave" };
        static const char* kPersistLabels[] = { "Hybrid (Cosave + Cross-Save JSON)", "Global JSON (Pure Cross-Save)", "Classic Per-Save Cosave Only" };

        JsonCheckbox(m.configJson, "enabled", "Enable Vanguard Resonance", true, m.dirty);
        JsonComboString(m.configJson, "persistenceMode", "Persistence Mode", kPersistVals, kPersistLabels, 3, "hybrid", m.dirty);
        JsonCheckbox(m.configJson, "combatModSafeMode", "Modern Combat Safe Mode (BFCO / MCO / Multi-Follower NFF Clamps)", false, m.dirty);
        JsonSliderFloat(m.configJson, "globalXpMultiplier", "Global Companion Bond XP Multiplier", 1.0f, 0.25f, 5.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "includeAnimalCompanions", "Include Animal Companions (Meeko, Vigilance, Modded Hounds)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableRoleEvolution", "Enable 4 Organic Combat Roles (Warden / Striker / Ranger / Arcanist)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableCrossStrikes", "Enable Tag-Team Cross-Strike Combos & Follow-Up Finishers", true, m.dirty);
        JsonCheckbox(m.configJson, "enableSaviorInstinct", "Enable Savior Instinct & Avenger's Bleedout Rescue", true, m.dirty);
        JsonCheckbox(m.configJson, "enableOathSeals", "Enable 6 Shared Party Oath Seals (Ranks II & IV)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableVanguardRally", "Enable Active Vanguard Rally Ultimate", true, m.dirty);
        JsonCheckbox(m.configJson, "autoTriggerRallyAt100", "Smart Auto-Trigger Vanguard Rally at 100% Synergy (In Combat Only)", false, m.dirty);
        JsonCheckbox(m.configJson, "enableEternalOath", "Enable Rank VI Eternal Oath & Undying Devotion Save", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications", true, m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawForgeResonanceTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        auto& m = ctrl.GetMod(SuiteModId::kForgeResonance);
        DrawSectionHeader("FORGE RESONANCE — LIVING CRAFTSMANSHIP, MASTERWORK & ARTIFICING", kColAmber);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColMuted, "  Config: Data\\SKSE\\Plugins\\ForgeResonance.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Inspect Mastery", ImVec2(150.0f, 34.0f))) ctrl.DispatchAction(m.id, "inspect");
        UI::SameLine();
        if (UI::Button("Artisan Trance / VI", ImVec2(175.0f, 34.0f))) ctrl.DispatchAction(m.id, "trance");
        UI::SameLine();
        if (UI::Button("Cycle Artisan Seal", ImVec2(165.0f, 34.0f))) ctrl.DispatchAction(m.id, "cycle_seal");
        UI::SameLine();
        if (UI::Button("Save & Live Reload", ImVec2(165.0f, 34.0f))) ctrl.SaveAndReloadMod(m.id);
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::Spacing();

        static const char* kPersistVals[]   = { "hybrid", "global_json", "cosave" };
        static const char* kPersistLabels[] = { "Hybrid (Cosave + Cross-Save JSON)", "Global JSON (Pure Cross-Save)", "Classic Per-Save Cosave Only" };

        JsonCheckbox(m.configJson, "enabled", "Enable Forge Resonance", true, m.dirty);
        JsonComboString(m.configJson, "persistenceMode", "Persistence Mode", kPersistVals, kPersistLabels, 3, "hybrid", m.dirty);
        JsonCheckbox(m.configJson, "combatModSafeMode", "Modern Combat Safe Mode (Lower Combat/Poison Clamps for BFCO / MCO)", false, m.dirty);
        JsonSliderFloat(m.configJson, "globalXpMultiplier", "Global Craft Mastery XP Multiplier", 1.0f, 0.25f, 5.0f, "%.2fx", m.dirty);
        JsonCheckbox(m.configJson, "enableSmithingMasterwork", "Enable Forgemaster Masterwork Forging & Tempering", true, m.dirty);
        JsonCheckbox(m.configJson, "enableEnchantingArtificer", "Enable Runesmith Soul Gem Preservation & Dynamic Enchant Amplification", true, m.dirty);
        JsonCheckbox(m.configJson, "enableCombatSoulSiphon", "Enable Combat Soul Siphon (Refill Weapon Charge on Kills)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableAlchemyBrewmaster", "Enable Critical Double-Brew & Alchemical Clarity Regen (Ignores Cooking Foods)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableVenomPersistence", "Enable Venom Persistence (+1 to +3 Extra Poison Charges, CACO Safe)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableMaterialRefund", "Enable Rare Ingot & Ingredient Conservation (Anti-Exploit Guarded)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableArtisanSeals", "Enable 6 Organic Artisan Seals (Ranks II & IV)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableGrandArtificerTrance", "Enable Rank VI Grand Artificer Ascension & 60s Trance", true, m.dirty);
        JsonCheckbox(m.configJson, "tagMasterworkNames", "Tag Un-Named Masterwork Gear (Never Overwrites Relic or Custom Names)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications", true, m.dirty);
        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawShadowMaskTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        ctrl.PollShadowMaskStatusIfUpdated();
        auto& m = ctrl.GetMod(SuiteModId::kShadowMask);
        DrawSectionHeader("SHADOWMASK - MASKED CRIMES, 8 FACTION DISGUISES & GUILD SECRECY", kColViolet);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColCyan, "  [Resonance Hub Integrated - No Standalone Hotkey]");
        UI::SameLine();
        UI::TextColored(kColMuted, "  |  Data\\SKSE\\Plugins\\ShadowMask.json");
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Refresh Live Scan", ImVec2(170.0f, 34.0f))) {
            ctrl.DispatchAction(m.id, "refresh");
            ctrl.RefreshLedgers();
        }
        UI::SameLine();
        if (UI::Button("Clear Masked Bounties", ImVec2(205.0f, 34.0f))) {
            ctrl.DispatchAction(m.id, "clear_masked_bounties");
            ctrl.RefreshLedgers();
        }
        UI::SameLine();
        if (UI::Button("Save & Live Reload", ImVec2(175.0f, 34.0f))) {
            ctrl.SaveAndReloadMod(m.id);
        }
        UI::EndDisabled();

        UI::Spacing();

        // Live Identity & Disguise Telemetry Card (merges instant IPC packet + 10-Hold status.json)
        const auto& snap = ctrl.GetShadowMaskStatus();
        ShadowMaskHudPacket livePkt{};
        const bool hasPkt = ShadowMaskHudOverlay::GetSingleton().CopyLatestPacket(livePkt);

        const bool isMasked = hasPkt ? (livePkt.isMasked != 0) : snap.isMasked;
        const std::string maskName = (hasPkt && livePkt.maskItemName[0] != '\0') ? std::string(livePkt.maskItemName) : snap.maskItemName;
        const bool coverBlown = hasPkt ? (livePkt.coverBlown != 0) : snap.coverBlown;
        const float suspPct = hasPkt ? livePkt.suspicionPct : snap.suspicionPct;
        const std::string curHold = (hasPkt && livePkt.currentHoldName[0] != '\0') ? std::string(livePkt.currentHoldName) : snap.currentHold;

        auto factionNameFromId = [](std::uint8_t id) -> const char* {
            switch (id) {
            case 1: return "Bandit";
            case 2: return "Forsworn";
            case 3: return "Thalmor";
            case 4: return "Imperial Legion";
            case 5: return "Stormcloak";
            case 6: return "Necromancer";
            case 7: return "Vampire";
            case 8: return "Silver Hand";
            default: return "None";
            }
        };
        auto guildNameFromId = [](std::uint8_t id) -> const char* {
            switch (id) {
            case 1: return "Thieves Guild";
            case 2: return "Dark Brotherhood";
            default: return "None";
            }
        };

        const std::string disFac = hasPkt ? std::string(factionNameFromId(livePkt.disguiseFaction)) : snap.disguiseFaction;
        const int disPcs = hasPkt ? static_cast<int>(livePkt.disguisePieces) : snap.disguisePieces;
        const std::string secGuild = hasPkt ? std::string(guildNameFromId(livePkt.secretGuildExposed)) : snap.secretGuild;

        UI::PushStyleColor(ImGuiCol_Border, coverBlown ? kColCrimson : (isMasked ? kColViolet : kColGold));
        if (UI::BeginChild("##ShadowMaskLiveCard", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
            UI::TextColored(kColGoldBright, "LIVE IDENTITY & COVER STATUS");
            UI::Separator();

            if (!m.dllLoaded) {
                UI::TextColored(kColOff, "ShadowMask.dll is not loaded in this Skyrim session.");
            } else if (!hasPkt && !snap.valid) {
                UI::TextColored(kColMuted, "Load a save game (or click Refresh Live Scan) to inspect your live identity, disguise, and 10-Hold bounty ledger.");
            } else {
                UI::Text("Active Identity: ");
                UI::SameLine();
                if (isMasked) {
                    UI::TextColored(kColViolet, "[MASKED OUTLAW]  (%s)", maskName.empty() ? "Face Concealed" : maskName.c_str());
                    if (!maskName.empty() && m.dllLoaded) {
                        UI::SameLine();
                        UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.45f, 0.16f, 0.16f, 0.95f));
                        if (UI::SmallButton("Blacklist This Item##SMBlAct")) {
                            ctrl.DispatchAction(m.id, "blacklist_active");
                        }
                        UI::PopStyleColor();
                    }
                } else {
                    UI::TextColored(kColGreen, "[REAL IDENTITY]  (Face Uncovered)");
                }

                UI::Text("Active Disguise: ");
                UI::SameLine();
                if (disFac != "None" && !disFac.empty()) {
                    if (coverBlown) {
                        UI::TextColored(kColCrimson, "%s (%d piece(s))  [COVER BLOWN!]", disFac.c_str(), disPcs);
                    } else {
                        UI::TextColored(kColCyan, "%s (%d piece(s))  |  Suspicion: %.0f%%", disFac.c_str(), disPcs, suspPct);
                    }
                } else {
                    UI::TextColored(kColMuted, "None (Wear Bandit, Forsworn, Thalmor, Imperial, Stormcloak, Necromancer, Vampire, or Silver Hand gear)");
                }

                UI::Text("Secret Guild Exposure: ");
                UI::SameLine();
                if (secGuild != "None" && !secGuild.empty()) {
                    UI::TextColored(kColAmber, "%s Gear Exposed (Hold Guards will grow suspicious if you linger!)", secGuild.c_str());
                } else {
                    UI::TextColored(kColGreen, "None (Clear of Thieves Guild / Dark Brotherhood scrutiny)");
                }

                UI::Text("Current Hold: %s   |   Total Real Bounty: %d g   |   Total Masked Bounty: %d g",
                    curHold.empty() ? "Wilderness" : curHold.c_str(),
                    snap.valid ? snap.totalRealBounty : livePkt.currentHoldRealBounty,
                    snap.valid ? snap.totalMaskedBounty : livePkt.totalMaskedBountyAllHolds);
            }
        }
        UI::EndChild();
        UI::PopStyleColor();

        // 10-Hold Dual Identity Bounty Ledger Table
        UI::Spacing();
        if (UI::CollapsingHeader("10-Hold Dual Identity Bounty Ledger (Real vs Masked Outlaw)##SMHoldLedger", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (!snap.valid || snap.holds.empty()) {
                UI::TextColored(kColMuted, "Click 'Refresh Live Scan' while in-game to populate the 10-Hold bounty ledger.");
            } else if (UI::BeginTable("##SMHoldTbl", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                UI::TableSetupColumn("Hold", ImGuiTableColumnFlags_WidthStretch);
                UI::TableSetupColumn("Real Identity", ImGuiTableColumnFlags_WidthFixed, 130.0f);
                UI::TableSetupColumn("Masked Outlaw", ImGuiTableColumnFlags_WidthFixed, 140.0f);
                UI::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                UI::TableHeadersRow();

                for (const auto& hr : snap.holds) {
                    UI::TableNextRow();
                    UI::TableNextColumn();
                    UI::Text("%s", hr.hold.c_str());
                    UI::TableNextColumn();
                    UI::TextColored(hr.realBounty > 0 ? kColCrimson : kColGreen, "%d g", hr.realBounty);
                    UI::TableNextColumn();
                    UI::TextColored(hr.maskedBounty > 0 ? kColViolet : kColMuted, "%d g", hr.maskedBounty);
                    UI::TableNextColumn();
                    if (hr.maskedBounty > 0 && hr.realBounty == 0) {
                        UI::TextColored(kColViolet, "Masked Wanted");
                    } else if (hr.realBounty > 0 && hr.maskedBounty > 0) {
                        UI::TextColored(kColCrimson, "Both Wanted");
                    } else if (hr.realBounty > 0) {
                        UI::TextColored(kColAmber, "Real Wanted");
                    } else {
                        UI::TextColored(kColGreen, "Clean");
                    }
                }
                UI::EndTable();
            }
        }

        // v1.1.0 Worn Accessory Inspector & Custom Mask Blacklist / Whitelist
        UI::Spacing();
        if (UI::CollapsingHeader("Mask Blacklist, Whitelist & Worn Accessory Inspector (v1.1)##SMFilterSec", ImGuiTreeNodeFlags_DefaultOpen)) {
            UI::TextColored(kColMuted, "Slot 55 accessories (Wearable Lanterns, bags, cloaks, jewelry) are automatically excluded in v1.1. Use the controls below to blacklist any false-positive modded item or whitelist any custom mask!");
            UI::Spacing();

            if (!snap.wornHeadItems.empty()) {
                UI::TextColored(kColCyan, "Currently Worn Head / Face / Accessory Items:");
                if (UI::BeginTable("##SMWornAccTbl", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                    UI::TableSetupColumn("Worn Item", ImGuiTableColumnFlags_WidthStretch);
                    UI::TableSetupColumn("Biped Slot", ImGuiTableColumnFlags_WidthFixed, 135.0f);
                    UI::TableSetupColumn("Detection", ImGuiTableColumnFlags_WidthFixed, 115.0f);
                    UI::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 195.0f);
                    UI::TableHeadersRow();

                    for (std::size_t wi = 0; wi < snap.wornHeadItems.size(); ++wi) {
                        const auto& item = snap.wornHeadItems[wi];
                        UI::TableNextRow();
                        UI::PushID(static_cast<int>(wi + 19000));
                        UI::TableNextColumn();
                        UI::Text("%s", item.name.c_str());
                        UI::TableNextColumn();
                        UI::TextColored(kColMuted, "%s", item.slotLabel.c_str());
                        UI::TableNextColumn();
                        if (item.blacklisted) {
                            UI::TextColored(kColCrimson, "Blacklisted");
                        } else if (item.whitelisted) {
                            UI::TextColored(kColViolet, "Whitelisted");
                        } else if (item.countedAsMask) {
                            UI::TextColored(kColGoldBright, "MASK");
                        } else {
                            UI::TextColored(kColGreen, "Ignored");
                        }
                        UI::TableNextColumn();
                        UI::BeginDisabled(!m.dllLoaded);
                        if (item.blacklisted) {
                            if (UI::SmallButton("Remove Blacklist")) {
                                ctrl.DispatchAction(m.id, std::format("blacklist_remove|{}", item.name));
                            }
                        } else if (item.whitelisted) {
                            if (UI::SmallButton("Remove Whitelist")) {
                                ctrl.DispatchAction(m.id, std::format("whitelist_remove|{}", item.name));
                            }
                        } else {
                            if (UI::SmallButton("Blacklist")) {
                                ctrl.DispatchAction(m.id, std::format("blacklist_add|{}", item.name));
                            }
                            UI::SameLine();
                            if (UI::SmallButton("Whitelist")) {
                                ctrl.DispatchAction(m.id, std::format("whitelist_add|{}", item.name));
                            }
                        }
                        UI::EndDisabled();
                        UI::PopID();
                    }
                    UI::EndTable();
                }
                UI::Spacing();
            }

            // Custom Keyword / Item Name / FormID Entry Bar
            UI::SetNextItemWidth(270.0f);
            UI::InputText("Keyword / Name##SMCustomFilter", _smFilterInput, sizeof(_smFilterInput));
            UI::SameLine();
            UI::BeginDisabled(!m.dllLoaded || _smFilterInput[0] == '\0');
            if (UI::Button("Add to Blacklist##SMAddBL")) {
                ctrl.DispatchAction(m.id, std::format("blacklist_add|{}", _smFilterInput));
                _smFilterInput[0] = '\0';
            }
            UI::SameLine();
            if (UI::Button("Add to Whitelist##SMAddWL")) {
                ctrl.DispatchAction(m.id, std::format("whitelist_add|{}", _smFilterInput));
                _smFilterInput[0] = '\0';
            }
            UI::EndDisabled();

            if (!snap.maskBlacklist.empty()) {
                UI::Spacing();
                UI::TextColored(kColCrimson, "Active Blacklist (%zu):", snap.maskBlacklist.size());
                for (std::size_t bi = 0; bi < snap.maskBlacklist.size(); ++bi) {
                    const auto& entry = snap.maskBlacklist[bi];
                    UI::PushID(static_cast<int>(bi + 21000));
                    UI::Text("  - %s", entry.c_str());
                    UI::SameLine();
                    if (UI::SmallButton("Remove")) {
                        ctrl.DispatchAction(m.id, std::format("blacklist_remove|{}", entry));
                    }
                    UI::PopID();
                }
            }
            if (!snap.maskWhitelist.empty()) {
                UI::Spacing();
                UI::TextColored(kColViolet, "Active Whitelist (%zu):", snap.maskWhitelist.size());
                for (std::size_t wi = 0; wi < snap.maskWhitelist.size(); ++wi) {
                    const auto& entry = snap.maskWhitelist[wi];
                    UI::PushID(static_cast<int>(wi + 22000));
                    UI::Text("  - %s", entry.c_str());
                    UI::SameLine();
                    if (UI::SmallButton("Remove")) {
                        ctrl.DispatchAction(m.id, std::format("whitelist_remove|{}", entry));
                    }
                    UI::PopID();
                }
            }
        }

        UI::Spacing();
        DrawSectionHeader("CORE SYSTEMS & MASK DETECTION", kColViolet);
        JsonCheckbox(m.configJson, "enabled", "Enable ShadowMask", true, m.dirty);
        JsonCheckbox(m.configJson, "enableMaskedBounty", "Enable Masked Outlaw Dual-Identity Bounty System", true, m.dirty);
        JsonCheckbox(m.configJson, "enableFactionDisguises", "Enable 8 Dynamic Faction Disguises (Vanilla + Modded Gear)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableGuildSecrecy", "Enable Secret Guild Guard Scrutiny (Thieves Guild & Dark Brotherhood)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableSuspicionHud", "Show On-Screen Suspicion & Masked Identity HUD Bar", true, m.dirty);
        {
            auto& hubCfg = Config::GetSingleton();
            const float emSm = UI::GetEmScale();
            static constexpr const char* kSmHudPositions[] = {
                "Top-Center (Default - Below Compass)",
                "Top-Left",
                "Top-Right",
                "Bottom-Left",
                "Bottom-Center",
                "Bottom-Right"
            };
            UI::Indent(18.0f * emSm);
            UI::SetNextItemWidth(300.0f * emSm);
            if (UI::Combo("ShadowMask HUD Position##SmTabHudPos", &hubCfg.shadowMaskHudPosition, kSmHudPositions, 6)) {
                hubCfg.Save();
            }
            UI::SetNextItemWidth(220.0f * emSm);
            if (UI::SliderFloat("HUD Horizontal Offset (X px)##SmTabHudOffX", &hubCfg.shadowMaskHudOffsetX, -1000.0f, 1000.0f, "%.0f px")) {
                hubCfg.Save();
            }
            UI::SameLine();
            UI::SetNextItemWidth(220.0f * emSm);
            if (UI::SliderFloat("HUD Vertical Offset (Y px)##SmTabHudOffY", &hubCfg.shadowMaskHudOffsetY, -600.0f, 600.0f, "%.0f px")) {
                hubCfg.Save();
            }
            UI::SameLine();
            if (UI::SmallButton("Reset Pos##SmTabHudReset")) {
                hubCfg.shadowMaskHudPosition = 0;
                hubCfg.shadowMaskHudOffsetX = 0.0f;
                hubCfg.shadowMaskHudOffsetY = 0.0f;
                hubCfg.Save();
            }
            UI::Unindent(18.0f * emSm);
        }
        JsonCheckbox(m.configJson, "enableFaceSculptorWipe", "Face Sculptor (RaceSexMenu) Wipes Active Suspicion & Witness Memory", true, m.dirty);
        JsonCheckbox(m.configJson, "treatHoodsAsMask", "Treat Hoods & Cowls as Identity-Concealing Masks", true, m.dirty);
        JsonCheckbox(m.configJson, "treatClosedHelmsAsMask", "Treat Closed / Full-Face Helmets as Identity-Concealing Masks", true, m.dirty);
        JsonCheckbox(m.configJson, "witnessUnmaskMergesBounty", "Swapping Mask While Witnessed by Guards Links Hold Bounty to Real Identity", true, m.dirty);
        JsonCheckbox(m.configJson, "enableRaceDisguiseBonus", "Lore Race Disguise Bonus (e.g. High Elf in Thalmor, Breton in Forsworn)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNightDisguiseBonus", "Night & Low-Light Cover Bonus (20:00 - 05:00 slows suspicion)", true, m.dirty);
        JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications", true, m.dirty);

        UI::Spacing();
        DrawSectionHeader("SUSPICION & GUILD TUNING", kColAmber);
        JsonSliderFloat(m.configJson, "suspicionBuildRate", "Disguise Suspicion Build Rate", 1.0f, 0.25f, 3.0f, "%.2fx", m.dirty);
        JsonSliderFloat(m.configJson, "suspicionDecayRate", "Suspicion Decay Rate (When Safe)", 1.0f, 0.25f, 3.0f, "%.2fx", m.dirty);
        JsonSliderFloat(m.configJson, "baseDetectionDistance", "Observer Scrutiny Range (Game Units)", 950.0f, 350.0f, 1800.0f, "%.0f", m.dirty);
        JsonSliderFloat(m.configJson, "speechSneakMitigation", "Speech & Sneak Skill Disguise Believability", 1.0f, 0.0f, 2.5f, "%.2fx", m.dirty);
        JsonSliderFloat(m.configJson, "coverBlownCooldownSec", "Cover Blown Cooldown (Seconds)", 45.0f, 10.0f, 180.0f, "%.0f s", m.dirty);
        JsonSliderFloat(m.configJson, "guildScrutinyBuildRate", "Guard Secret Guild Scrutiny Speed", 1.0f, 0.25f, 3.0f, "%.2fx", m.dirty);
        JsonSliderInt(m.configJson, "thievesGuildFine", "Thieves Guild Affiliation Fine (Gold)", 150, 0, 2000, m.dirty);
        JsonSliderInt(m.configJson, "darkBrotherhoodFine", "Dark Brotherhood Affiliation Fine (Gold)", 500, 0, 5000, m.dirty);
        JsonSliderFloat(m.configJson, "maskedBountyDecayDays", "Optional Masked Bounty Decay (In-Game Days, 0 = Never)", 0.0f, 0.0f, 30.0f, "%.1f d", m.dirty);

        DrawAdvancedJsonEditor(m);
    }

    void HubUI::DrawArtisanServicesTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        ctrl.PollArtisanStateIfUpdated();

        auto& m = ctrl.GetMod(SuiteModId::kArtisanServices);
        const auto& st = ctrl.GetArtisanState();

        const float em = UI::GetEmScale();
        const float curFontScale = std::clamp(Config::GetSingleton().fontScale, 0.50f, 2.20f);
        const bool  inSmf = SMFBridge::IsInSmfRender();

        DrawSectionHeader("ARTISAN SERVICES NG - CUSTOM FORGING, TEMPERING, ENCHANTING & COURIER ORDERS", kColGoldBright);
        DrawStatusBadge(m.dllLoaded);
        UI::SameLine();
        UI::TextColored(kColCyan, "  [v1.1.1 Zero-ESP Honed Metal Replacement]");
        if (st.inDialogueWithArtisan && !st.dialogueArtisanName.empty()) {
            UI::SameLine();
            UI::TextColored(kColGreen, "  |  [Speaking to %s]", st.dialogueArtisanName.c_str());
        }
        UI::Spacing();

        UI::BeginDisabled(!m.dllLoaded);
        if (UI::Button("Refresh Nearby Scan")) {
            ctrl.DispatchAction(m.id, "refresh");
            ctrl.RefreshArtisanStateFromDisk();
        }
        UI::SameLine();
        if (UI::Button("Collect Ready Orders")) {
            ctrl.DispatchAction(m.id, "collect_all");
        }
        UI::SameLine();
        if (UI::Button("Save & Live Reload")) {
            ctrl.SaveAndReloadMod(m.id);
        }
        UI::EndDisabled();

        if (!m.dllLoaded) {
            UI::Spacing();
            UI::TextColored(kColOff, "ArtisanServicesNG.dll is not loaded in this Skyrim session.");
            return;
        }

        // Top Player Purse & Soul Gems Summary Bar
        UI::Spacing();
        UI::PushStyleColor(ImGuiCol_Border, kColGold);
        if (UI::BeginChild("##ArtisanPurseBar", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
            if (inSmf) UI::SetWindowFontScale(curFontScale);
            if (!st.valid) {
                UI::TextWrapped("Load a save game and click 'Refresh Nearby Scan' to detect nearby Blacksmiths, Enchanters, and inventory gear.");
            } else {
                UI::TextColored(kColGoldBright, "Gold: %d g", st.playerGold);
                UI::SameLine();
                UI::TextColored(kColMuted, "   |   Speech: %d   |   Filled Soul Gems: Petty(%d) Lesser(%d) Common(%d) Greater(%d) Grand(%d)   |   Orders: %zu",
                    st.playerSpeech,
                    st.soulGems[1], st.soulGems[2], st.soulGems[3], st.soulGems[4], st.soulGems[5],
                    st.orders.size());

                UI::Separator();
                if (st.artisans.empty()) {
                    UI::TextColored(kColAmber, "No Blacksmith or Enchanter detected nearby. Walk near any vanilla or modded smith/court wizard and click Refresh (or enable Remote Service in Settings).");
                } else {
                    if (_artisanSelectedNpc < 0 || _artisanSelectedNpc >= static_cast<int>(st.artisans.size())) {
                        _artisanSelectedNpc = 0;
                    }
                    UI::TextColored(kColCyan, "Nearby Artisans (click to select):");
                    for (int i = 0; i < static_cast<int>(st.artisans.size()); ++i) {
                        const auto& a = st.artisans[static_cast<std::size_t>(i)];
                        const bool sel = (i == _artisanSelectedNpc);
                        if (sel) {
                            UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.36f, 0.28f, 0.12f, 0.98f));
                            UI::PushStyleColor(ImGuiCol_Border, kColGoldBright);
                        }
                        std::string lbl = std::format("{} [{}]", a.name, a.roleLabel);
                        if (a.smithingSkill > 0)   lbl += std::format(" | Smith {} ({})", a.smithingSkill, a.maxTemperLabel);
                        if (a.enchantingSkill > 0) lbl += std::format(" | Ench {}", a.enchantingSkill);
                        if (a.distanceMeters > 0.05f) lbl += std::format(" ({:.1f}m)", a.distanceMeters);
                        lbl += std::format("##artnpc_{}", i);
                        if (UI::Button(lbl.c_str())) {
                            _artisanSelectedNpc = i;
                        }
                        if (sel) UI::PopStyleColor(2);
                        if (i + 1 < static_cast<int>(st.artisans.size())) UI::SameLine();
                    }
                }
            }
        }
        UI::EndChild();
        UI::PopStyleColor();

        UI::Spacing();

        // Pick best active Blacksmith & active Enchanter (prefer selected artisan if matching role!)
        int activeSmithIdx = -1;
        int activeEnchIdx  = -1;
        if (!st.artisans.empty()) {
            const int sel = std::clamp(_artisanSelectedNpc, 0, static_cast<int>(st.artisans.size()) - 1);
            const auto& sa = st.artisans[static_cast<std::size_t>(sel)];
            if (sa.role == 1 || sa.role == 3) activeSmithIdx = sel;
            if (sa.role == 2 || sa.role == 3) activeEnchIdx  = sel;
            for (int i = 0; i < static_cast<int>(st.artisans.size()); ++i) {
                const auto& a = st.artisans[static_cast<std::size_t>(i)];
                if (activeSmithIdx < 0 && (a.role == 1 || a.role == 3)) activeSmithIdx = i;
                if (activeEnchIdx < 0 && (a.role == 2 || a.role == 3))  activeEnchIdx  = i;
            }
        }

        const bool timedOrders = m.configJson.value("enableTimedOrders", true);
        const bool matsIncluded = m.configJson.value("materialsIncludedInPrice", true);

        if (UI::BeginTabBar("##ArtisanServiceTabs")) {
            // ---- SUB-TAB 1: BLACKSMITH TEMPERING ----
            if (UI::BeginTabItem("Blacksmith Tempering")) {
                if (activeSmithIdx < 0) {
                    UI::TextColored(kColAmber, "No Blacksmith nearby. Approach any vanilla or modded blacksmith (Alvor, Adrianne, Eorlund, Balimund, etc.) to commission tempering.");
                } else {
                    const auto& smith = st.artisans[static_cast<std::size_t>(activeSmithIdx)];
                    UI::TextColored(kColGoldBright, "Active Blacksmith: %s   |   Smithing: %d   |   Max Quality: %s   |   Arcane Blacksmith: %s   |   Materials: %s",
                        smith.name.c_str(), smith.smithingSkill, smith.maxTemperLabel.c_str(),
                        smith.canTemperEnchanted ? "YES" : "NO",
                        matsIncluded ? "Supplied by Smith" : "Bring Your Own");
                    UI::Spacing();

                    if (st.gear.empty()) {
                        UI::TextColored(kColMuted, "No temperable weapons or armor found in your inventory.");
                    } else if (UI::BeginTable("##ArtisanTemperTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                        UI::TableSetupColumn("Equipment", ImGuiTableColumnFlags_WidthStretch);
                        UI::TableSetupColumn("Quality", ImGuiTableColumnFlags_WidthFixed, 175.0f * em);
                        UI::TableSetupColumn("Material", ImGuiTableColumnFlags_WidthFixed, 155.0f * em);
                        UI::TableSetupColumn("Cost", ImGuiTableColumnFlags_WidthFixed, 85.0f * em);
                        UI::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 145.0f * em);
                        UI::TableHeadersRow();

                        for (const auto& g : st.gear) {
                            UI::TableNextRow();
                            UI::PushID(g.scanIdx + 4000);

                            UI::TableNextColumn();
                            std::string nm = g.displayName;
                            if (g.isEquipped)  nm = "[EQ] " + nm;
                            if (g.isEnchanted) nm += " [Ench]";
                            UI::TextColored(g.isEquipped ? kColGoldBright : ImVec4(0.92f, 0.92f, 0.94f, 1.0f), "%s", nm.c_str());

                            UI::TableNextColumn();
                            if (g.canTemper) {
                                UI::TextColored(kColGreen, "%s -> %s", g.currentTemperLabel.c_str(), g.targetTemperLabel.c_str());
                            } else {
                                UI::TextColored(kColMuted, "%s (Maxed/Locked)", g.currentTemperLabel.c_str());
                            }

                            UI::TableNextColumn();
                            UI::TextColored(kColMuted, "%s", g.materialSummary.empty() ? "-" : g.materialSummary.c_str());

                            UI::TableNextColumn();
                            if (g.canTemper) {
                                UI::TextColored(st.playerGold >= g.temperGoldCost ? kColGold : kColCrimson, "%d g", g.temperGoldCost);
                            } else {
                                UI::TextColored(kColMuted, "-");
                            }

                            UI::TableNextColumn();
                            const bool affordable = g.canTemper && st.playerGold >= g.temperGoldCost;
                            UI::BeginDisabled(!affordable);
                            const char* actLbl = timedOrders ? "Commission" : "Temper Now";
                            if (UI::Button(actLbl, ImVec2(-1.0f, 0.0f))) {
                                ctrl.DispatchAction(m.id, std::format("temper|{}|{}", g.scanIdx, smith.index));
                            }
                            UI::EndDisabled();
                            UI::PopID();
                        }
                        UI::EndTable();
                    }
                }
                UI::EndTabItem();
            }

            // ---- SUB-TAB 2: CUSTOM ITEM FORGING (v1.1.0 — All Vanilla, CC & Modded Forge Recipes!) ----
            const auto& forgeCatalog = ctrl.GetArtisanForgeCatalog();
            const std::string forgeTabLbl = std::format("Custom Item Forging ({})##ArtForgeTab", forgeCatalog.size());
            if (UI::BeginTabItem(forgeTabLbl.c_str())) {
                const bool forgingOn = m.configJson.value("enableForgingService", true);
                const bool skillGates = m.configJson.value("smithingSkillGatesForging", true);
                const float forgeMult = m.configJson.value("forgeCostMultiplier", 1.0f);
                const float speechDisc = m.configJson.value("speechPriceDiscount", 1.0f);

                if (!forgingOn) {
                    UI::TextColored(kColAmber, "Custom Item Forging is currently disabled in Settings & Tuning.");
                } else if (activeSmithIdx < 0) {
                    UI::TextColored(kColAmber, "No Blacksmith nearby. Walk near or speak to any vanilla or modded Blacksmith to commission custom weapons, armor, or jewelry.");
                } else {
                    const auto& smith = st.artisans[static_cast<std::size_t>(activeSmithIdx)];
                    UI::TextColored(kColGoldBright, "Active Blacksmith: %s   |   Smithing: %d   |   Recipes Loaded: %zu (Vanilla + CC + Mods)",
                        smith.name.c_str(), smith.smithingSkill, forgeCatalog.size());
                    UI::Spacing();

                    static const char* kCatLabels[5] = {
                        "All Categories",
                        "Weapons",
                        "Heavy Armor",
                        "Light Armor & Clothing",
                        "Jewelry"
                    };
                    UI::SetNextItemWidth(175.0f);
                    UI::Combo("Category##ArtForgeCat", &_artisanForgeCategory, kCatLabels, 5);
                    UI::SameLine();
                    UI::SetNextItemWidth(250.0f);
                    UI::InputText("Search##ArtForgeSrch", _artisanForgeSearch, sizeof(_artisanForgeSearch));
                    UI::SameLine();
                    UI::Checkbox("Bring Own Materials (Labor Only)##ArtOwnMats", &_artisanForgeOwnMats);
                    if (skillGates) {
                        UI::SameLine();
                        UI::Checkbox("Only Craftable by Smith##ArtCraftable", &_artisanForgeOnlyCraftable);
                    }
                    UI::Spacing();

                    std::string searchLow(_artisanForgeSearch);
                    for (char& ch : searchLow) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    std::string smithLow = smith.name;
                    for (char& ch : smithLow) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    const bool isEorlundOrMaster = (smithLow.find("eorlund") != std::string::npos || smith.smithingSkill >= 95);
                    const float speechMult = std::clamp(1.0f - (std::clamp(static_cast<float>(st.playerSpeech), 0.0f, 100.0f) * 0.0025f * speechDisc), 0.65f, 1.0f);

                    if (forgeCatalog.empty()) {
                        UI::TextColored(kColMuted, "Forge catalog not yet loaded. Click 'Refresh Nearby Scan' once in-game.");
                    } else {
                        int totalMatched = 0;
                        int shownRows    = 0;
                        constexpr int kMaxDisplayRows = 120;

                        if (UI::BeginTable("##ArtForgeTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY, ImVec2(0.0f, 340.0f))) {
                            UI::TableSetupColumn("Craftable Item", ImGuiTableColumnFlags_WidthStretch, 1.45f);
                            UI::TableSetupColumn("Tier / Req", ImGuiTableColumnFlags_WidthFixed, 115.0f);
                            UI::TableSetupColumn("Ingredients", ImGuiTableColumnFlags_WidthStretch, 1.25f);
                            UI::TableSetupColumn("Cost", ImGuiTableColumnFlags_WidthFixed, 85.0f);
                            UI::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 145.0f);
                            UI::TableHeadersRow();

                            for (std::size_t ri = 0; ri < forgeCatalog.size(); ++ri) {
                                const auto& rec = forgeCatalog[ri];
                                if (_artisanForgeCategory > 0 && rec.category != (_artisanForgeCategory - 1)) continue;

                                const bool meetsSkill = !skillGates || (smith.smithingSkill >= rec.requiredSmithing && (!rec.isSkyforgeOnly || isEorlundOrMaster));
                                if (skillGates && _artisanForgeOnlyCraftable && !meetsSkill) continue;

                                if (!searchLow.empty()) {
                                    std::string hay = rec.itemName + " " + rec.pluginName + " " + rec.materialSummary;
                                    for (char& ch : hay) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                                    if (hay.find(searchLow) == std::string::npos) continue;
                                }

                                ++totalMatched;
                                if (shownRows >= kMaxDisplayRows) continue;
                                ++shownRows;

                                const float baseVal = static_cast<float>(std::max(30, rec.baseGoldValue));
                                const float labor   = 45.0f + std::sqrt(baseVal) * 5.2f + static_cast<float>(rec.requiredSmithing) * 1.4f + static_cast<float>(smith.smithingSkill) * 0.35f;
                                const float matFee  = _artisanForgeOwnMats ? 0.0f : static_cast<float>(std::max(20, rec.materialGoldValue)) * 1.35f;
                                const int estGold   = std::max(30, static_cast<int>(std::lround((labor + matFee) * forgeMult * speechMult)));

                                UI::TableNextRow();
                                UI::PushID(static_cast<int>(ri + 31000));

                                UI::TableNextColumn();
                                std::string disp = rec.itemName;
                                if (rec.outputCount > 1) disp += std::format(" (x{})", rec.outputCount);
                                if (rec.isSkyforgeOnly)  disp += " [Skyforge]";
                                else if (!rec.isVanilla) disp += std::format(" [{}]", rec.pluginName);
                                UI::TextColored(rec.isSkyforgeOnly ? kColSky : (rec.isVanilla ? ImVec4(0.94f, 0.92f, 0.88f, 1.0f) : kColViolet),
                                    "%s", disp.c_str());

                                UI::TableNextColumn();
                                const char* catShort = (rec.category == 0) ? "Weapon" : (rec.category == 1 ? "Heavy" : (rec.category == 2 ? "Light" : "Jewelry"));
                                UI::TextColored(meetsSkill ? kColGreen : kColCrimson, "%s | S%d", catShort, rec.requiredSmithing);

                                UI::TableNextColumn();
                                UI::TextColored(kColMuted, "%s", rec.materialSummary.c_str());

                                UI::TableNextColumn();
                                UI::TextColored(st.playerGold >= estGold ? kColGold : kColCrimson, "%d g", estGold);

                                UI::TableNextColumn();
                                const bool canForge = meetsSkill && (st.playerGold >= estGold) && !rec.recipeFormIdHex.empty();
                                UI::BeginDisabled(!canForge);
                                const char* btnLbl = timedOrders ? "Commission" : "Forge Now";
                                if (UI::Button(btnLbl, ImVec2(130.0f, 0.0f))) {
                                    ctrl.DispatchAction(m.id, std::format("forge|{}|{}|{}",
                                        rec.recipeFormIdHex, smith.index, _artisanForgeOwnMats ? 1 : 0));
                                }
                                UI::EndDisabled();
                                UI::PopID();
                            }
                            UI::EndTable();
                        }

                        if (totalMatched > kMaxDisplayRows) {
                            UI::TextColored(kColMuted, "Showing first %d of %d matching recipes. Type in Search above to narrow down instantly!",
                                kMaxDisplayRows, totalMatched);
                        } else if (totalMatched == 0) {
                            UI::TextColored(kColMuted, "No forge recipes match your current filter.");
                        }
                    }
                }
                UI::EndTabItem();
            }

            // ---- SUB-TAB 3: ARCANE ENCHANTING ----
            if (UI::BeginTabItem("Arcane Enchanting")) {
                if (activeEnchIdx < 0) {
                    UI::TextColored(kColAmber, "No Enchanter or Court Wizard nearby. Approach any Court Wizard, College Mage, or modded Spell/Soul Gem vendor to commission enchantments.");
                } else {
                    const auto& enchNpc = st.artisans[static_cast<std::size_t>(activeEnchIdx)];
                    int activeFamilyCnt = 0;
                    for (const auto& f : st.enchantCatalog) {
                        if (!f.variants.empty()) ++activeFamilyCnt;
                    }
                    UI::TextColored(kColCyan, "Active Enchanter: %s   |   Enchanting: %d   |   Active Enchantments: %d (%zu Detected Mods)",
                        enchNpc.name.c_str(), enchNpc.enchantingSkill, activeFamilyCnt, st.enchantPlugins.size());

                    // Per-Mod Source Plugin Toggle & Enchantment Blacklist Panel (v1.1.1)
                    const std::string plugHdr = std::format("Enchantment Mod Filter & Blacklist ({} Plugins, {} Hidden)##ArtEnchPlugFilter",
                        st.enchantPlugins.size(), st.enchantmentBlacklist.size());
                    if (UI::CollapsingHeader(plugHdr.c_str())) {
                        bool moddedOn = m.configJson.value("includeModdedEnchantments", true);
                        bool vanillaOnly = !moddedOn;
                        if (UI::Checkbox("Base Game / Vanilla Enchantments Only (Disable All Modded Enchantments)##ArtVanillaOnly", &vanillaOnly)) {
                            m.configJson["includeModdedEnchantments"] = !vanillaOnly;
                            m.dirty = true;
                            ctrl.SaveAndReloadMod(m.id);
                        }
                        bool strictOnly = m.configJson.value("strictPlayableEnchantmentsOnly", true);
                        if (UI::Checkbox("Strict Playable Enchantments Only (Hide Unexplained / Internal Script Enchantments)##ArtStrictEnch", &strictOnly)) {
                            m.configJson["strictPlayableEnchantmentsOnly"] = strictOnly;
                            m.dirty = true;
                            ctrl.SaveAndReloadMod(m.id);
                        }
                        bool exclDisallowed = m.configJson.value("excludeDisallowedItemEnchantments", true);
                        if (UI::Checkbox("Exclude Non-Disenchantable Unique Item Enchantments (Thieves Guild, Nightingale, Dragon Priest Masks)##ArtExclDisallowed", &exclDisallowed)) {
                            m.configJson["excludeDisallowedItemEnchantments"] = exclDisallowed;
                            m.dirty = true;
                            ctrl.SaveAndReloadMod(m.id);
                        }
                        bool reqKnownUnique = m.configJson.value("requireKnownForUniqueEnchantments", true);
                        if (UI::Checkbox("Require Disenchanting for Special Unique Item Enchantments (Fiery Soul Trap, Named Boss Gear)##ArtReqKnownUnique", &reqKnownUnique)) {
                            m.configJson["requireKnownForUniqueEnchantments"] = reqKnownUnique;
                            m.dirty = true;
                            ctrl.SaveAndReloadMod(m.id);
                        }
                        bool playerKnownOnly = m.configJson.value("onlyPlayerKnownEnchantments", false);
                        if (UI::Checkbox("Player-Known Enchantments Only (Only Offer Enchantments Unlocked via Disenchanting)##ArtKnownOnly", &playerKnownOnly)) {
                            m.configJson["onlyPlayerKnownEnchantments"] = playerKnownOnly;
                            m.dirty = true;
                            ctrl.SaveAndReloadMod(m.id);
                        }
                        bool dedupInferior = m.configJson.value("deduplicateInferiorEnchantments", true);
                        if (UI::Checkbox("Smart Hide Inferior & Duplicate Enchantments (Hide Weaker Subsets on Same Item)##ArtDedupInf", &dedupInferior)) {
                            m.configJson["deduplicateInferiorEnchantments"] = dedupInferior;
                            m.dirty = true;
                            ctrl.SaveAndReloadMod(m.id);
                        }

                        if (!st.enchantPlugins.empty()) {
                            UI::Spacing();
                            UI::TextColored(kColGoldBright, "Toggle Individual Detected Plugins (instant live filter):");
                            UI::SameLine();
                            if (UI::SmallButton("Enable All Plugins##ArtEnAllPlug")) {
                                ctrl.DispatchAction(m.id, "enable_all_ench_plugins");
                            }
                            for (std::size_t pi = 0; pi < st.enchantPlugins.size(); ++pi) {
                                const auto& pr = st.enchantPlugins[pi];
                                bool enabledNow = !pr.disabled && (moddedOn || pr.isVanilla);
                                UI::BeginDisabled(!moddedOn && !pr.isVanilla);
                                const std::string pLbl = std::format("{} ({} families){}##artplug_{}",
                                    pr.plugin, pr.familyCount, pr.isVanilla ? " [Base]" : " [Mod]", pi);
                                if (UI::Checkbox(pLbl.c_str(), &enabledNow)) {
                                    ctrl.DispatchAction(m.id, std::format("toggle_ench_plugin|{}", pr.plugin));
                                }
                                UI::EndDisabled();
                            }
                        }

                        if (!st.enchantmentBlacklistEntries.empty()) {
                            UI::Spacing();
                            UI::TextColored(kColAmber, "Blacklisted / Hidden Enchantments (%zu):", st.enchantmentBlacklistEntries.size());
                            UI::SameLine();
                            if (UI::SmallButton("Clear All##ArtClrEnchBl")) {
                                ctrl.DispatchAction(m.id, "clear_ench_blacklist");
                            }
                            for (std::size_t bi = 0; bi < st.enchantmentBlacklistEntries.size(); ++bi) {
                                const auto& entry = st.enchantmentBlacklistEntries[bi];
                                UI::Text("  - %s", entry.label.c_str());
                                UI::SameLine();
                                if (UI::SmallButton(std::format("Restore##artunbl_{}", bi).c_str())) {
                                    ctrl.DispatchAction(m.id, std::format("unblacklist_ench|{}", entry.key));
                                }
                            }
                        }
                        UI::Separator();
                    }
                    UI::Spacing();

                    // Build list of eligible unenchanted gear
                    std::vector<int> eligibleGearIndices;
                    for (int gi = 0; gi < static_cast<int>(st.gear.size()); ++gi) {
                        const auto& g = st.gear[static_cast<std::size_t>(gi)];
                        if (!g.isEnchanted && !g.disallowEnchanting) {
                            eligibleGearIndices.push_back(gi);
                        }
                    }

                    if (eligibleGearIndices.empty()) {
                        UI::TextColored(kColMuted, "No unenchanted weapons, armor, or jewelry found in your inventory.");
                    } else {
                        if (_artisanSelectedGear < 0 || _artisanSelectedGear >= static_cast<int>(eligibleGearIndices.size())) {
                            _artisanSelectedGear = 0;
                        }
                        std::vector<std::string> gearLabels;
                        std::vector<const char*> gearLabelPtrs;
                        gearLabels.reserve(eligibleGearIndices.size());
                        gearLabelPtrs.reserve(eligibleGearIndices.size());
                        for (int gi : eligibleGearIndices) {
                            const auto& g = st.gear[static_cast<std::size_t>(gi)];
                            gearLabels.push_back(std::format("{}{} ({})",
                                g.isEquipped ? "[EQ] " : "", g.displayName, g.isWeapon ? "Weapon" : "Armor"));
                            gearLabelPtrs.push_back(gearLabels.back().c_str());
                        }
                        UI::SetNextItemWidth(320.0f * em);
                        UI::Combo("Item to Enchant##ArtEnchItem", &_artisanSelectedGear, gearLabelPtrs.data(), static_cast<int>(gearLabelPtrs.size()));

                        static const char* kSoulLabels[5] = {
                            "Petty Soul (Tier 1)",
                            "Lesser Soul (Tier 2)",
                            "Common Soul (Tier 3)",
                            "Greater Soul (Tier 4)",
                            "Grand / Black Soul (Tier 5 - Max Power)"
                        };
                        int soulIdx = std::clamp(_artisanSelectedSoulTier - 1, 0, 4);
                        UI::SameLine();
                        UI::SetNextItemWidth(250.0f * em);
                        if (UI::Combo("Soul Power##ArtSoulTier", &soulIdx, kSoulLabels, 5)) {
                            _artisanSelectedSoulTier = soulIdx + 1;
                        }

                        const int carriedAtTier = st.soulGems[static_cast<std::size_t>(_artisanSelectedSoulTier)];
                        const std::string gemChkLbl = std::format("Supply My Own Filled Soul Gem (Discount - You Carry: {})##ArtUseGem", carriedAtTier);
                        UI::Checkbox(gemChkLbl.c_str(), &_artisanUsePlayerGem);
                        UI::SameLine();
                        UI::SetNextItemWidth(220.0f * em);
                        UI::InputText("Filter Enchantment##ArtEnchFilter", _artisanEnchFilter, sizeof(_artisanEnchFilter));

                        UI::SetNextItemWidth(320.0f * em);
                        UI::InputText("Custom Item Name (Optional Rename)##ArtEnchRename", _artisanCustomItemName, sizeof(_artisanCustomItemName));
                        if (_artisanCustomItemName[0] != '\0') {
                            UI::SameLine();
                            if (UI::SmallButton("Clear##ArtClrRename")) {
                                _artisanCustomItemName[0] = '\0';
                            }
                        }

                        const auto& selGear = st.gear[static_cast<std::size_t>(eligibleGearIndices[static_cast<std::size_t>(_artisanSelectedGear)])];
                        const int exactCost = _artisanUsePlayerGem
                            ? selGear.enchantGoldByTierGem[static_cast<std::size_t>(soulIdx)]
                            : selGear.enchantGoldByTierFull[static_cast<std::size_t>(soulIdx)];
                        UI::TextColored(st.playerGold >= exactCost ? kColGoldBright : kColCrimson,
                            "Exact Upfront Cost (%s): %d g  (charged immediately on commission - zero pickup surprise!)",
                            kSoulLabels[soulIdx], exactCost);
                        UI::Spacing();

                        std::string filterLow(_artisanEnchFilter);
                        for (char& ch : filterLow) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));

                        const int maxTierAllowed = std::clamp(std::min(
                            (enchNpc.enchantingSkill >= 90 ? 6 : enchNpc.enchantingSkill >= 75 ? 5 : enchNpc.enchantingSkill >= 55 ? 4 : enchNpc.enchantingSkill >= 40 ? 3 : enchNpc.enchantingSkill >= 25 ? 2 : 1),
                            _artisanSelectedSoulTier + 1), 1, 6);

                        if (selGear.compatEnchantFamilies.empty()) {
                            UI::TextColored(kColMuted, "No compatible enchantments available for this item slot (or all matching plugins are filtered off).");
                        } else if (UI::BeginTable("##ArtEnchCatTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                            UI::TableSetupColumn("Enchantment", ImGuiTableColumnFlags_WidthFixed, 195.0f * em);
                            UI::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthFixed, 130.0f * em);
                            UI::TableSetupColumn("Description / Effect", ImGuiTableColumnFlags_WidthStretch);
                            UI::TableSetupColumn("Tier", ImGuiTableColumnFlags_WidthFixed, 56.0f * em);
                            UI::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 185.0f * em);
                            UI::TableHeadersRow();

                            for (int fi : selGear.compatEnchantFamilies) {
                                if (fi < 0 || fi >= static_cast<int>(st.enchantCatalog.size())) continue;
                                const auto& fam = st.enchantCatalog[static_cast<std::size_t>(fi)];
                                if (fam.variants.empty()) continue;

                                // Pick strongest variant <= maxTierAllowed
                                const ArtisanEnchVariantRow* chosen = &fam.variants.front();
                                for (const auto& v : fam.variants) {
                                    if (v.tier <= maxTierAllowed) chosen = &v;
                                }

                                const std::string& descOrSummary = !chosen->description.empty()
                                    ? chosen->description
                                    : (!chosen->effectSummary.empty() ? chosen->effectSummary : chosen->displayName);

                                const std::string& rowSourceItem = !chosen->sourceItem.empty() ? chosen->sourceItem : fam.sourceItem;

                                if (!filterLow.empty()) {
                                    std::string hay = fam.name + " " + fam.pluginName + " " + rowSourceItem + " " + descOrSummary + " " + chosen->effectSummary;
                                    for (char& ch : hay) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                                    if (hay.find(filterLow) == std::string::npos) continue;
                                }

                                UI::TableNextRow();
                                UI::PushID(fi + 8000);
                                UI::TableNextColumn();
                                UI::TextColored(fam.playerKnown ? kColGreen : kColSky, "%s", fam.name.c_str());

                                UI::TableNextColumn();
                                UI::TextColored(fam.isVanilla ? kColMuted : kColAmber, "%s", fam.pluginName.c_str());

                                UI::TableNextColumn();
                                UI::TextWrapped("%s", descOrSummary.c_str());
                                if (UI::IsItemHovered()) {
                                    UI::BeginTooltip();
                                    UI::PushTextWrapPos(440.0f * em);
                                    UI::TextColored(kColGoldBright, "%s  [%s]", chosen->displayName.c_str(), fam.pluginName.c_str());
                                    if (!rowSourceItem.empty()) {
                                        UI::TextColored(kColCyan, "Source Item: %s", rowSourceItem.c_str());
                                    }
                                    if (fam.isDisallowedUnique) {
                                        UI::TextColored(kColAmber, "Origin: Unique Non-Disenchantable Item");
                                    } else if (fam.isUniqueSpecial) {
                                        UI::TextColored(kColAmber, "Origin: Special Unique Item");
                                    }
                                    UI::TextColored(fam.playerKnown ? kColGreen : kColMuted, "%s",
                                        fam.playerKnown ? "Status: Learned by Player (Disenchanted)" : "Status: Offered by Enchanter");
                                    if (!chosen->description.empty()) {
                                        UI::TextWrapped("%s", chosen->description.c_str());
                                    }
                                    if (!chosen->effectSummary.empty()) {
                                        UI::TextColored(kColMuted, "Effects: %s", chosen->effectSummary.c_str());
                                    }
                                    UI::PopTextWrapPos();
                                    UI::EndTooltip();
                                }

                                UI::TableNextColumn();
                                UI::TextColored(kColGold, "T%d", chosen->tier);

                                UI::TableNextColumn();
                                const bool gemOk = !_artisanUsePlayerGem || carriedAtTier > 0;
                                const bool goldOk = st.playerGold >= exactCost;
                                UI::BeginDisabled(!gemOk || !goldOk || chosen->formIdHex.empty());
                                const char* enchBtnLbl = timedOrders ? "Commission" : "Enchant Now";
                                if (UI::Button(enchBtnLbl)) {
                                    std::string customName(_artisanCustomItemName);
                                    std::erase(customName, '|');
                                    std::erase(customName, '\r');
                                    std::erase(customName, '\n');
                                    if (!customName.empty()) {
                                        ctrl.DispatchAction(m.id, std::format("enchant|{}|{}|{}|{}|{}|{}",
                                            selGear.scanIdx, enchNpc.index, chosen->formIdHex, _artisanSelectedSoulTier, _artisanUsePlayerGem ? 1 : 0, customName));
                                        _artisanCustomItemName[0] = '\0';
                                    } else {
                                        ctrl.DispatchAction(m.id, std::format("enchant|{}|{}|{}|{}|{}",
                                            selGear.scanIdx, enchNpc.index, chosen->formIdHex, _artisanSelectedSoulTier, _artisanUsePlayerGem ? 1 : 0));
                                    }
                                }
                                UI::EndDisabled();
                                UI::SameLine();
                                if (UI::SmallButton("Hide")) {
                                    const std::string& hideKey = !fam.familyKey.empty() ? fam.familyKey : fam.name;
                                    ctrl.DispatchAction(m.id, std::format("blacklist_ench|{}", hideKey));
                                }
                                UI::PopID();
                            }
                            UI::EndTable();
                        }
                    }
                }
                UI::EndTabItem();
            }

            // ---- SUB-TAB 3: ACTIVE WORK ORDERS & COURIER ----
            const std::string ordTabLbl = std::format("Active Orders & Courier ({})##ArtOrdTab", st.orders.size());
            if (UI::BeginTabItem(ordTabLbl.c_str())) {
                if (st.orders.empty()) {
                    UI::TextColored(kColMuted, "No active craft orders right now. Commission a Blacksmith or Enchanter above (with Timed Orders enabled) to see live countdowns and Courier Delivery status here.");
                } else if (UI::BeginTable("##ArtOrdersTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                    UI::TableSetupColumn("Item", ImGuiTableColumnFlags_WidthStretch);
                    UI::TableSetupColumn("Artisan", ImGuiTableColumnFlags_WidthFixed, 155.0f * em);
                    UI::TableSetupColumn("Order", ImGuiTableColumnFlags_WidthFixed, 175.0f * em);
                    UI::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 110.0f * em);
                    UI::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 155.0f * em);
                    UI::TableHeadersRow();

                    for (const auto& o : st.orders) {
                        UI::TableNextRow();
                        UI::PushID(static_cast<int>(o.orderId + 12000));
                        UI::TableNextColumn(); UI::TextColored(kColGoldBright, "%s", o.itemName.c_str());
                        UI::TableNextColumn(); UI::Text("%s", o.artisanName.c_str());
                        UI::TableNextColumn(); UI::Text("%s -> %s", o.serviceKind.c_str(), o.resultSummary.c_str());
                        UI::TableNextColumn();
                        if (o.isReady) {
                            UI::TextColored(kColGreen, "READY NOW");
                        } else {
                            UI::TextColored(kColAmber, "%.1f h left", o.hoursRemaining);
                        }
                        UI::TableNextColumn();
                        if (o.isReady) {
                            if (UI::Button("Collect Item", ImVec2(-1.0f, 0.0f))) {
                                ctrl.DispatchAction(m.id, std::format("collect|{}", o.orderId));
                            }
                        } else {
                            if (UI::Button("Cancel & Refund", ImVec2(-1.0f, 0.0f))) {
                                ctrl.DispatchAction(m.id, std::format("cancel|{}", o.orderId));
                            }
                        }
                        UI::PopID();
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }

            // ---- SUB-TAB 4: SETTINGS & TUNING ----
            if (UI::BeginTabItem("Settings & Tuning")) {
                DrawSectionHeader("CORE SERVICE RULES", kColGoldBright);
                JsonCheckbox(m.configJson, "enabled", "Enable Artisan Services NG", true, m.dirty);
                JsonCheckbox(m.configJson, "enableTemperingService", "Enable Blacksmith Tempering Service", true, m.dirty);
                JsonCheckbox(m.configJson, "enableForgingService", "Enable Custom Item Forging Service (Vanilla + CC + Modded Recipes)", true, m.dirty);
                JsonCheckbox(m.configJson, "smithingSkillGatesForging", "Gate Custom Forging Materials by Blacksmith's Real Smithing Skill", true, m.dirty);
                JsonCheckbox(m.configJson, "includeModdedForgeRecipes", "Include Modded Weapon & Armor Forge Recipes", true, m.dirty);
                JsonCheckbox(m.configJson, "enableEnchantingService", "Enable Arcane Enchanter Service", true, m.dirty);
                JsonCheckbox(m.configJson, "enableTimedOrders", "Enable Real-Time Work Orders (OFF = Instant Forging, Tempering & Enchanting)", true, m.dirty);
                JsonCheckbox(m.configJson, "autoCourierDelivery", "Automatic Courier Delivery When Timed Orders Finish", true, m.dirty);
                JsonCheckbox(m.configJson, "materialsIncludedInPrice", "Artisan Supplies Tempering Materials for Gold Surcharge (OFF = Bring Your Own Ingots)", true, m.dirty);
                JsonCheckbox(m.configJson, "includeModdedEnchantments", "Include Modded Enchantment Packs (OFF = Base Game Vanilla Enchantments Only)", true, m.dirty);
                JsonCheckbox(m.configJson, "strictPlayableEnchantmentsOnly", "Strict Playable Enchantments Only (Hide Internal / Script / Undescribed Effects)", true, m.dirty);
                JsonCheckbox(m.configJson, "excludeDisallowedItemEnchantments", "Exclude Non-Disenchantable Unique Item Enchantments (Thieves Guild, Nightingale, Dragon Priest Masks)", true, m.dirty);
                JsonCheckbox(m.configJson, "requireKnownForUniqueEnchantments", "Require Disenchanting for Special Unique Item Enchantments (Fiery Soul Trap, Named Boss Gear)", true, m.dirty);
                JsonCheckbox(m.configJson, "onlyPlayerKnownEnchantments", "Only Offer Enchantments Learned by Player (Strict Disenchanting Progression)", false, m.dirty);
                JsonCheckbox(m.configJson, "deduplicateInferiorEnchantments", "Smart Hide Inferior & Duplicate Enchantments (Hide Weaker Subsets on Same Item)", true, m.dirty);
                JsonCheckbox(m.configJson, "allowEnchantingEquipped", "Allow Enchanting Currently Equipped Items (Auto Unequips/Re-equips)", true, m.dirty);
                JsonCheckbox(m.configJson, "allowRemoteService", "Allow Remote Guild Envoy When No Artisan Is Nearby (Convenience Mode)", false, m.dirty);
                JsonCheckbox(m.configJson, "enableDialoguePrompt", "Dialogue Quick-Action Banner & Auto-Jump to Artisan Tab When Talking to Smiths/Enchanters", true, m.dirty);
                JsonCheckbox(m.configJson, "enableArtisanHud", "Show Top-Center Artisan Nearby / Order Ready HUD Pill", true, m.dirty);
                JsonCheckbox(m.configJson, "enableNotifications", "Show HUD Notifications & Courier Receipts", true, m.dirty);

                UI::Spacing();
                DrawSectionHeader("PRICING, SKILL & DELIVERY TIMING", kColAmber);
                JsonSliderFloat(m.configJson, "artisanScanRadius", "Artisan Detection Radius (Game Units)", 950.0f, 300.0f, 2500.0f, "%.0f", m.dirty);
                JsonSliderInt(m.configJson, "minArtisanSkill", "Minimum Floor Skill for Town Artisans", 40, 15, 100, m.dirty);
                JsonSliderInt(m.configJson, "requireSkillForEnchantedTemper", "Smithing Skill Needed to Temper Enchanted Gear (Arcane Blacksmith)", 60, 0, 100, m.dirty);
                JsonSliderFloat(m.configJson, "temperCostMultiplier", "Tempering Gold Cost Multiplier", 1.0f, 0.25f, 3.0f, "%.2fx", m.dirty);
                JsonSliderFloat(m.configJson, "forgeCostMultiplier", "Custom Forging Gold Cost Multiplier", 1.0f, 0.25f, 3.0f, "%.2fx", m.dirty);
                JsonSliderFloat(m.configJson, "enchantCostMultiplier", "Enchanting Gold Cost Multiplier", 1.0f, 0.25f, 3.0f, "%.2fx", m.dirty);
                JsonSliderFloat(m.configJson, "temperPowerMultiplier", "Tempering Quality Power Scale", 1.0f, 0.50f, 1.75f, "%.2fx", m.dirty);
                JsonSliderFloat(m.configJson, "maxTemperHealth", "Max Temper Quality Cap (1.6 = Legendary, 2.2 = Masterwork Legendary)", 2.20f, 1.30f, 3.20f, "%.2f", m.dirty);
                JsonSliderFloat(m.configJson, "baseTemperHours", "Base Tempering Lead Time (In-Game Hours)", 6.0f, 1.0f, 48.0f, "%.1f h", m.dirty);
                JsonSliderFloat(m.configJson, "baseForgeHours", "Base Custom Forging Lead Time (In-Game Hours)", 8.0f, 1.0f, 72.0f, "%.1f h", m.dirty);
                JsonSliderFloat(m.configJson, "baseEnchantHours", "Base Enchanting Lead Time (In-Game Hours)", 10.0f, 1.0f, 72.0f, "%.1f h", m.dirty);
                JsonSliderFloat(m.configJson, "orderTimeScale", "Global Order Duration Multiplier", 1.0f, 0.10f, 3.0f, "%.2fx", m.dirty);
                JsonSliderFloat(m.configJson, "speechPriceDiscount", "Speech Skill Discount Weight", 1.0f, 0.0f, 2.0f, "%.2fx", m.dirty);

                DrawAdvancedJsonEditor(m);
                UI::EndTabItem();
            }

            UI::EndTabBar();
        }
    }

    void HubUI::DrawChroniclesTab()
    {
        auto& ctrl = SuiteController::GetSingleton();
        DrawSectionHeader(Tr("chronicles.header", "LIVE CHRONICLES & CROSS-SAVE LEDGERS").c_str(), kColGreen);
        if (UI::Button(Tr("btn.refresh_ledgers", "Refresh All Ledgers from Disk").c_str())) {
            ctrl.RefreshLedgers();
            ctrl.SetLastStatus(Tr("status.ledgers_refreshed", "Refreshed all 8 cross-save JSON ledgers."));
        }
        UI::Spacing();

        if (UI::BeginTabBar("##LedgerTabs")) {
            if (UI::BeginTabItem(Tr("ledger.weapon", "Weapon Ledger").c_str())) {
                const auto& rows = ctrl.GetWeapons();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No weapons recorded in weapon_ledger.json yet.");
                } else if (UI::BeginTable("##WepTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Weapon"); UI::TableSetupColumn("Rank"); UI::TableSetupColumn("XP");
                    UI::TableSetupColumn("Kills"); UI::TableSetupColumn("Karma"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        UI::TableNextColumn(); UI::Text("%s%s", r.name.c_str(), r.mythic ? " [MYTHIC]" : "");
                        if (UI::IsItemHovered()) {
                            UI::BeginTooltip();
                            UI::PushTextWrapPos(420.0f);
                            UI::TextColored(kColAmber, "%s — Rank %d (%.0f XP | %d Kills)", r.name.c_str(), r.rank, r.xp, r.kills);
                            UI::Separator();
                            if (!r.dominantBane.empty()) {
                                UI::TextColored(kColGoldBright, "Dominant Bane: %s (%d slain)", r.dominantBane.c_str(), r.dominantBaneKills);
                                UI::TextWrapped("%s", Codex::DescribeWeaponBane(r.dominantBane));
                            }
                            for (const auto& sl : r.seals) {
                                UI::TextColored(kColGold, "Seal: %s — %s", sl.c_str(), Codex::DescribeWeaponSeal(sl));
                            }
                            UI::PopTextWrapPos();
                            UI::EndTooltip();
                        }
                        UI::TableNextColumn(); UI::Text("Rank %d", r.rank);
                        UI::TableNextColumn(); UI::Text("%.0f", r.xp);
                        UI::TableNextColumn(); UI::Text("%d", r.kills);
                        UI::TableNextColumn(); UI::Text("%+.0f", r.karma);
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.nemesis", "Nemesis Roster").c_str())) {
                const auto& rows = ctrl.GetNemeses();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No active Nemeses in nemesis_ledger.json.");
                } else if (UI::BeginTable("##NemTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Nemesis"); UI::TableSetupColumn("Rank"); UI::TableSetupColumn("Archetype");
                    UI::TableSetupColumn("Location"); UI::TableSetupColumn("Character"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        UI::TableNextColumn(); UI::TextColored(kColCrimson, "%s", r.name.c_str());
                        UI::TableNextColumn(); UI::Text("Rank %d", r.rank);
                        UI::TableNextColumn(); UI::Text("%s", r.archetype.c_str());
                        UI::TableNextColumn(); UI::Text("%s", r.location.c_str());
                        UI::TableNextColumn(); UI::Text("%s", r.profile.c_str());
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.arcane", "Arcane Grimoire").c_str())) {
                const auto& rows = ctrl.GetSpells();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No spells recorded in grimoire_ledger.json yet.");
                } else if (UI::BeginTable("##SpTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Spell"); UI::TableSetupColumn("Rank"); UI::TableSetupColumn("XP");
                    UI::TableSetupColumn("Casts"); UI::TableSetupColumn("Reactions"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        UI::TableNextColumn(); UI::Text("%s%s", r.name.c_str(), r.ascended ? " [VI]" : "");
                        UI::TableNextColumn(); UI::Text("Rank %d", r.rank);
                        UI::TableNextColumn(); UI::Text("%.0f", r.xp);
                        UI::TableNextColumn(); UI::Text("%d", r.casts);
                        UI::TableNextColumn(); UI::Text("%d", r.reactions);
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.thuum", "Thu'um Chronicles").c_str())) {
                const auto& rows = ctrl.GetShouts();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No shouts recorded in thuum_ledger.json yet.");
                } else if (UI::BeginTable("##ShTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Dragon Shout"); UI::TableSetupColumn("Rank"); UI::TableSetupColumn("Infusion");
                    UI::TableSetupColumn("XP"); UI::TableSetupColumn("Casts"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        UI::TableNextColumn(); UI::Text("%s%s", r.name.c_str(), r.sovereign ? " [SOVEREIGN]" : "");
                        UI::TableNextColumn(); UI::Text("Rank %d", r.rank);
                        UI::TableNextColumn(); UI::Text("Tier %d", r.infusionTier);
                        UI::TableNextColumn(); UI::Text("%.0f", r.xp);
                        UI::TableNextColumn(); UI::Text("%d", r.casts);
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.relic", "Relic Vault").c_str())) {
                const auto& rows = ctrl.GetRelics();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No relics discovered in relic_ledger.json yet. Loot dungeon chests or Trials bosses!");
                } else if (UI::BeginTable("##RelicTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Relic"); UI::TableSetupColumn("Rarity"); UI::TableSetupColumn("Traits");
                    UI::TableSetupColumn("Awakening"); UI::TableSetupColumn("Origin"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        const ImVec4 col = (r.rarityLevel >= 4) ? kColGoldBright
                                         : (r.rarityLevel == 3) ? kColViolet
                                         : (r.rarityLevel == 2) ? kColCyan
                                                                : kColGreen;
                        UI::TableNextColumn(); UI::TextColored(col, "%s", r.name.c_str());
                        if (UI::IsItemHovered()) {
                            UI::BeginTooltip();
                            UI::PushTextWrapPos(420.0f);
                            UI::TextColored(col, "%s (%s %s)", r.name.c_str(), r.rarity.c_str(), r.kind.c_str());
                            UI::Separator();
                            if (!r.primaryTrait.empty()) {
                                UI::TextColored(col, "%s:", r.primaryTrait.c_str());
                                UI::TextWrapped("%s", Codex::DescribeRelicTrait(r.primaryTrait));
                            }
                            if (!r.secondaryTrait.empty()) {
                                UI::TextColored(kColGoldBright, "%s:", r.secondaryTrait.c_str());
                                UI::TextWrapped("%s", Codex::DescribeRelicTrait(r.secondaryTrait));
                            }
                            if (!r.awakening.empty()) {
                                UI::TextColored(kColGold, "Awakening — %s:", r.awakening.c_str());
                                UI::TextWrapped("%s", Codex::DescribeRelicAwakening(r.awakening));
                            }
                            UI::PopTextWrapPos();
                            UI::EndTooltip();
                        }
                        UI::TableNextColumn(); UI::TextColored(col, "%s (%s)", r.rarity.c_str(), r.kind.c_str());
                        UI::TableNextColumn(); UI::Text("%s", r.traits.c_str());
                        UI::TableNextColumn();
                        if (r.awakening.empty()) {
                            UI::TextColored(kColMuted, "-");
                        } else if (r.awakened) {
                            UI::TextColored(kColGoldBright, "%s [AWAKENED]", r.awakening.c_str());
                        } else {
                            UI::Text("%s (%d/%d)", r.awakening.c_str(), r.kills, r.threshold);
                        }
                        UI::TableNextColumn(); UI::Text("%s", r.origin.c_str());
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.aegis", "Aegis Armory").c_str())) {
                const auto& rows = ctrl.GetArmors();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No living armor or shields recorded in aegis_ledger.json yet.");
                } else if (UI::BeginTable("##AegisTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Armor / Shield"); UI::TableSetupColumn("Class"); UI::TableSetupColumn("Rank / XP");
                    UI::TableSetupColumn("Adaptation"); UI::TableSetupColumn("Hits / Blocks"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        UI::TableNextColumn(); UI::TextColored(r.eternal ? kColGoldBright : kColGreen, "%s%s", r.name.c_str(), r.eternal ? " [ETERNAL]" : "");
                        if (UI::IsItemHovered()) {
                            UI::BeginTooltip();
                            UI::PushTextWrapPos(420.0f);
                            UI::TextColored(kColGreen, "%s (%s — Rank %d)", r.name.c_str(), r.armorClass.c_str(), r.rank);
                            UI::Separator();
                            UI::TextWrapped("%s", Codex::DescribeAegisClass(r.armorClass));
                            UI::TextColored(kColCyan, "Dominant Scar — %s:", r.dominantMemory.c_str());
                            UI::TextWrapped("%s", Codex::DescribeAegisMemory(r.dominantMemory));
                            for (const auto& sl : r.seals) {
                                UI::TextColored(kColGoldBright, "Seal: %s — %s", sl.c_str(), Codex::DescribeAegisSeal(sl));
                            }
                            UI::PopTextWrapPos();
                            UI::EndTooltip();
                        }
                        UI::TableNextColumn(); UI::Text("%s", r.armorClass.c_str());
                        UI::TableNextColumn(); UI::Text("Rank %d (%.0f)", r.rank, r.xp);
                        UI::TableNextColumn(); UI::Text("%s", r.dominantMemory.c_str());
                        UI::TableNextColumn(); UI::Text("%d / %d", r.hits, r.blocks);
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.vanguard", "Vanguard Bonds").c_str())) {
                const auto& rows = ctrl.GetVanguard();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No bonded followers recorded in vanguard_ledger.json yet. Fight alongside any companion!");
                } else if (UI::BeginTable("##VanguardTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    UI::TableSetupColumn("Companion"); UI::TableSetupColumn("Organic Role"); UI::TableSetupColumn("Bond Rank / XP");
                    UI::TableSetupColumn("Kills / Cross-Strikes"); UI::TableSetupColumn("Oath Seals"); UI::TableHeadersRow();
                    for (const auto& r : rows) {
                        UI::TableNextRow();
                        UI::TableNextColumn();
                        UI::TextColored(r.eternalOath ? kColGoldBright : kColCyan, "%s%s", r.name.c_str(), r.eternalOath ? " [ETERNAL OATH]" : "");
                        if (UI::IsItemHovered()) {
                            UI::BeginTooltip();
                            UI::PushTextWrapPos(420.0f);
                            UI::TextColored(kColGoldBright, "%s — Bond Rank %d (%.0f XP | %d Savior Intercepts)",
                                r.name.c_str(), r.rank, r.xp, r.saviorIntercepts);
                            UI::Separator();
                            UI::TextColored(kColCyan, "Role — %s:", r.role.c_str());
                            UI::TextWrapped("%s", Codex::DescribeVanguardRole(r.role));
                            for (const auto& sl : r.seals) {
                                UI::TextColored(kColGold, "Oath Seal: %s — %s", sl.c_str(), Codex::DescribeVanguardSeal(sl));
                            }
                            UI::PopTextWrapPos();
                            UI::EndTooltip();
                        }
                        UI::TableNextColumn(); UI::Text("%s", r.role.c_str());
                        UI::TableNextColumn(); UI::Text("Rank %d (%.0f XP)", r.rank, r.xp);
                        UI::TableNextColumn(); UI::Text("%d / %d", r.kills, r.crossStrikes);
                        std::string sealStr;
                        for (std::size_t si = 0; si < r.seals.size(); ++si) {
                            if (si > 0) sealStr += ", ";
                            sealStr += r.seals[si];
                        }
                        UI::TableNextColumn(); UI::Text("%s", sealStr.empty() ? "-" : sealStr.c_str());
                    }
                    UI::EndTable();
                }
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(Tr("ledger.forge", "Artisan Forge").c_str())) {
                const auto& rows = ctrl.GetForgeRows();
                const auto& sum  = ctrl.GetForgeSummary();
                if (rows.empty()) {
                    UI::TextColored(kColMuted, "No artisan crafts recorded in forge_ledger.json yet. Forge, temper, enchant, or brew alchemy!");
                } else {
                    if (UI::BeginTable("##ForgeTbl", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                        UI::TableSetupColumn("Craft Discipline"); UI::TableSetupColumn("Mastery Rank"); UI::TableSetupColumn("Craft XP");
                        UI::TableSetupColumn("Total Crafts"); UI::TableSetupColumn("Masterworks / Crits"); UI::TableHeadersRow();
                        for (const auto& r : rows) {
                            UI::TableNextRow();
                            UI::TableNextColumn();
                            UI::TextColored(r.grandArtificer ? kColGoldBright : kColAmber, "%s%s",
                                r.discipline.c_str(), r.grandArtificer ? " [GRAND ARTIFICER]" : "");
                            UI::TableNextColumn(); UI::Text("Rank %d", r.rank);
                            UI::TableNextColumn(); UI::Text("%.0f XP", r.xp);
                            UI::TableNextColumn(); UI::Text("%d", r.crafts);
                            UI::TableNextColumn(); UI::TextColored(kColGreen, "%d", r.masterworks);
                        }
                        UI::EndTable();
                    }
                    UI::Spacing();
                    std::string sealStr;
                    for (std::size_t si = 0; si < sum.seals.size(); ++si) {
                        if (si > 0) sealStr += ", ";
                        sealStr += sum.seals[si];
                    }
                    UI::TextColored(kColGoldBright, "Active Artisan Seals: %s", sealStr.empty() ? "None yet (unlocks at Rank II & IV)" : sealStr.c_str());
                    for (const auto& sl : sum.seals) {
                        UI::TextColored(kColMuted, "  - %s: %s", sl.c_str(), Codex::DescribeForgeSeal(sl));
                    }
                    UI::Spacing();
                    UI::TextColored(kColCyan, "Lifetime Milestones:  %d Masterworks  |  %d Soul Gems Saved  |  %d Double-Brews  |  %d Ingots/Reagents Saved  |  +%d Venom Charges  |  %d Soul Siphons",
                        sum.totalMasterworks, sum.totalSoulGemsSaved, sum.totalDoubleBrews,
                        sum.totalMaterialsRefunded, sum.totalVenomChargesAdded, sum.totalSoulSiphons);
                }
                UI::EndTabItem();
            }
            UI::EndTabBar();
        }
    }

    void HubUI::DrawCodexTab()
    {
        DrawSectionHeader(Tr("codex.header", "IN-GAME CODEX — ALL TRAITS, SEALS, REACTIONS, ASPECTS & AFFIXES").c_str(), kColGoldBright);
        UI::TextWrapped("%s", Tr("codex.desc", "Every mechanic across all 9 Suite mods explained right inside Skyrim — no Alt-Tabbing needed! Tip: Hovering over any Relic, Weapon, or Armor in Skyrim's Inventory, Chest, or Merchant menu also displays its live floating card automatically.").c_str());
        UI::Spacing();

        auto renderTable = [](const char* a_id, const std::vector<CodexEntry>& a_rows, const ImVec4& a_accent) {
            if (UI::BeginTable(a_id, 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                UI::TableSetupColumn(Tr("col.trait_feature", "Trait / Feature").c_str(), ImGuiTableColumnFlags_WidthFixed, 210.0f);
                UI::TableSetupColumn(Tr("col.category", "Category").c_str(), ImGuiTableColumnFlags_WidthFixed, 155.0f);
                UI::TableSetupColumn(Tr("col.effect", "In-Game Effect").c_str(), ImGuiTableColumnFlags_WidthStretch);
                UI::TableHeadersRow();
                for (const auto& e : a_rows) {
                    UI::TableNextRow();
                    UI::TableNextColumn(); UI::TextColored(a_accent, "%s", e.name);
                    UI::TableNextColumn(); UI::TextColored(kColMuted, "%s", e.category);
                    UI::TableNextColumn(); UI::TextWrapped("%s", e.effect);
                }
                UI::EndTable();
            }
        };

        if (UI::BeginTabBar("##CodexModTabs")) {
            if (UI::BeginTabItem("Relic Resonance")) {
                renderTable("##CodexRelic", Codex::GetRelicCodex(), kColGoldBright);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Aegis Resonance")) {
                renderTable("##CodexAegis", Codex::GetAegisCodex(), kColGreen);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Vanguard Resonance")) {
                renderTable("##CodexVanguard", Codex::GetVanguardCodex(), kColGoldBright);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Forge Resonance")) {
                renderTable("##CodexForge", Codex::GetForgeCodex(), kColAmber);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Weapon Resonance")) {
                renderTable("##CodexWeapon", Codex::GetWeaponCodex(), kColAmber);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Arcane Resonance")) {
                renderTable("##CodexArcane", Codex::GetArcaneCodex(), kColViolet);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Echoes of the Thu'um")) {
                renderTable("##CodexThuum", Codex::GetThuumCodex(), kColSky);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Combat Flow")) {
                renderTable("##CodexFlow", Codex::GetCombatFlowCodex(), kColCyan);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem("Trials of Skyrim")) {
                renderTable("##CodexTrials", Codex::GetTrialsCodex(), kColCrimson);
                UI::EndTabItem();
            }
            UI::EndTabBar();
        }
    }

    void HubUI::DrawSettingsTab()
    {
        auto& cfg = Config::GetSingleton();
        auto& ctrl = SuiteController::GetSingleton();
        DrawSectionHeader(Tr("settings.lang_font_header", "LANGUAGE (8 LANGUAGES) & CRISP FONT SCALING (UP TO 2X)").c_str(), kColGoldBright);

        UI::Text("%s", Tr("settings.language_label", "Hub Display Language:").c_str());
        UI::SameLine();
        DrawLanguageCombo(cfg, "settings", 210.0f);
        UI::SameLine();
        if (UI::Button(Tr("settings.sync_lang_btn", "Sync Language to All Suite Mods").c_str())) {
            ctrl.SyncLanguageToSuite(cfg.language);
        }
        UI::TextColored(kColMuted, "%s", Tr("settings.lang_hint", "Switches Resonance Hub immediately (English, Türkçe, Русский, Deutsch, Français, Español, Polski, 简体中文).").c_str());

        const float emSet = UI::GetEmScale();
        UI::Spacing();
        UI::SetNextItemWidth(280.0f * emSet);
        if (UI::SliderFloat(Tr("settings.font_scale", "Font Size Scale (0.5x - 2.2x)").c_str(), &cfg.fontScale, 0.50f, 2.20f, "%.2fx")) {
            cfg.Save();
        }
        UI::SameLine();
        if (UI::Button("0.7x##fs07")) { cfg.fontScale = 0.70f; cfg.Save(); }
        UI::SameLine();
        if (UI::Button("0.85x##fs085")) { cfg.fontScale = 0.85f; cfg.Save(); }
        UI::SameLine();
        if (UI::Button("1.0x##fs10")) { cfg.fontScale = 1.0f; cfg.Save(); }
        UI::SameLine();
        if (UI::Button("1.5x##fs15")) { cfg.fontScale = 1.5f; cfg.Save(); }
        UI::SameLine();
        if (UI::Button("2.0x##fs20")) { cfg.fontScale = 2.0f; cfg.Save(); }
        UI::TextWrapped("%s", Tr("settings.font_hint", "Dynamic resolution-aware font scaling (shrink to 0.5x-0.85x on 1440p/4K SKSE Menu Framework if SMF fonts are oversized, or enlarge up to 2.2x).").c_str());

        UI::SetNextItemWidth(280.0f * emSet);
        if (UI::SliderFloat(Tr("settings.ui_scale", "Window / Layout Scale").c_str(), &cfg.uiScale, 0.80f, 1.80f, "%.2fx")) {
            cfg.Save();
        }

        // v2.5.1 Live UI Visual Theme Switcher (DragonbornUI / Nordic / Minimal / Obsidian Gold / Daedric)
        static constexpr std::array<const char*, 4> kThemeIds = {
            "obsidian_gold", "dragonborn_nordic", "minimal_slate", "daedric_crimson"
        };
        static constexpr const char* kThemeLabels[] = {
            "Obsidian & Gold (Default)",
            "Dragonborn Nordic (DragonbornUI / Dear Diary Match)",
            "Minimal Dark Slate (Clean SkyUI Match)",
            "Daedric Crimson"
        };
        int curThemeIdx = 0;
        for (int i = 0; i < 4; ++i) {
            if (cfg.uiTheme == kThemeIds[static_cast<std::size_t>(i)]) { curThemeIdx = i; break; }
        }
        UI::SetNextItemWidth(340.0f * emSet);
        if (UI::Combo("UI Visual Theme##HubTheme", &curThemeIdx, kThemeLabels, 4)) {
            cfg.uiTheme = kThemeIds[static_cast<std::size_t>(curThemeIdx)];
            ApplyThemePalette(cfg.uiTheme);
            cfg.Save();
            ctrl.SetLastStatus(std::format("Switched Resonance Hub theme to '{}'.", kThemeLabels[curThemeIdx]));
        }

        UI::Spacing();
        DrawSectionHeader(Tr("settings.keybind_header", "RESONANCE HUB — SINGLE KEYBIND & DISPLAY SETTINGS").c_str(), kColGoldBright);

        const auto curKey = Config::VirtualKeyToLabel(cfg.toggleKeyVK);
        const bool inSmfControlPanel = SMFBridge::IsInSmfRender() && !SMFBridge::IsPopupOpen();
        if (inSmfControlPanel) {
            static constexpr std::array<std::uint32_t, 16> kSmfKeyVks = {
                VK_F1, VK_F2, VK_F3, VK_F4, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12,
                VK_HOME, VK_END, VK_INSERT, VK_PRIOR, VK_NEXT
            };
            static constexpr const char* kSmfKeyLabels[] = {
                "F1", "F2", "F3", "F4", "F6 (Default)", "F7", "F8", "F9", "F10", "F11", "F12",
                "Home", "End", "Insert", "Page Up", "Page Down"
            };
            int curIdx = 4;
            for (int i = 0; i < static_cast<int>(kSmfKeyVks.size()); ++i) {
                if (kSmfKeyVks[static_cast<std::size_t>(i)] == cfg.toggleKeyVK) {
                    curIdx = i;
                    break;
                }
            }
            UI::SetNextItemWidth(220.0f);
            if (UI::Combo(Tr("settings.hub_hotkey_combo", "Master Hub Toggle Hotkey").c_str(), &curIdx, kSmfKeyLabels, static_cast<int>(kSmfKeyVks.size()))) {
                cfg.toggleKeyVK = kSmfKeyVks[static_cast<std::size_t>(curIdx)];
                cfg.Save();
                ctrl.SetLastStatus(std::format("Hub Hotkey set to [{}] and saved.", Config::VirtualKeyToLabel(cfg.toggleKeyVK)));
            }
        } else {
            UI::Text("%s ", Tr("settings.master_hotkey", "Master Hub Toggle Keybind:").c_str());
            UI::SameLine();
            UI::TextColored(kColGoldBright, "[ %s ]", curKey.c_str());
            UI::SameLine();
            if (_capturingKeybind.load()) {
                UI::Button(Tr("settings.press_any_key", "Press any key (ESC to cancel)...").c_str());
            } else if (UI::Button(Tr("settings.rebind_key", "Rebind Master Key").c_str())) {
                _capturingKeybind.store(true);
                ctrl.SetLastStatus(Tr("status.waiting_key", "Waiting for new Master Keybind — press any keyboard key (ESC cancels)..."));
            }
        }

        UI::Spacing();
        if (UI::Checkbox(Tr("settings.single_key_mode", "Unified Single-Key Mode (Mute ALL individual mod hotkeys)").c_str(), &cfg.muteIndividualHotkeys)) {
            cfg.Save();
            ctrl.ApplyMuteHotkeys(cfg.muteIndividualHotkeys);
        }
        UI::TextColored(kColMuted, "%s", Tr("settings.single_key_hint", "ON by default — frees every individual Combat Suite & Tamriel World hotkey so only your single Hub key is ever needed!").c_str());

        UI::Spacing();
        DrawSectionHeader(Tr("settings.smf_header", "SKSE MENU FRAMEWORK & RENDER PIPELINE (v2.6.1)").c_str(), kColCyan);
        if (SMFBridge::IsConnected()) {
            UI::TextColored(kColGreen, "SKSE Menu Framework v%.2f: CONNECTED - Control Panel (16 sections) + Native Popup (%s) + Native HUD (%s)",
                SMFBridge::GetVersion(),
                SMFBridge::IsPopupAvailable() ? "ACTIVE" : "Fallback",
                SMFBridge::IsHudRegistered() ? "ACTIVE" : "Fallback");
            UI::TextColored(kColMuted, "%s", Tr("settings.smf_safe_hint", "Zero D3D11 SwapChain hook installed — 100% PureDark DLSS + FrameGen + ENB + ReShade + HDR + TRP + VR native safe!").c_str());
        } else {
            UI::TextColored(kColMuted, "%s", Tr("settings.smf_not_installed", "SKSE Menu Framework: Not Installed (Using Built-in Standalone DX11 Overlay — install SMF for PureDark DLSS + FrameGen!).").c_str());
            const auto diag = OverlayRenderer::GetSingleton().GetRenderDiagnostics();
            UI::TextColored(kColGreen, "Active Render Path: %s", diag.pathLabel.c_str());
            UI::TextColored(kColMuted, "Target: %ux%u (%s)  |  SwapChain: %s  |  TRP (SolFG) Bridge: %s",
                diag.width, diag.height, diag.formatLabel.c_str(),
                diag.hdrSwapChainDetected ? "HDR10 / FP16 Active" : "SDR",
                diag.trpBridgeActive ? "ACTIVE (Native)" : (diag.trpModulePresent ? "Detected (Idle)" : "Not Installed"));

            static const char* kRenderModes[] = {
                "Auto — TRP Native Bridge + Open Shaders/CS HDR & FrameGen Safe (Recommended)",
                "Skyrim UI Buffer (kFRAMEBUFFER.RTV — Open Shaders / CS HDR Safe)",
                "Legacy SwapChain Backbuffer (GetBuffer 0)"
            };
            int curMode = static_cast<int>(OverlayRenderBridge::ParseTargetMode(cfg.renderTargetMode));
            if (UI::Combo(Tr("settings.render_mode", "Overlay Render Target Mode").c_str(), &curMode, kRenderModes, 3)) {
                cfg.renderTargetMode = OverlayRenderBridge::TargetModeToString(static_cast<OverlayRenderBridge::TargetMode>(curMode));
                cfg.Save();
                ctrl.SetLastStatus(std::format("Updated Overlay Render Target Mode to '{}'.", cfg.renderTargetMode));
            }
        }

        UI::Spacing();
        if (UI::Checkbox(Tr("settings.pause_game", "Pause Game World While Hub Overlay Is Open").c_str(), &cfg.pauseGameWhenOpen)) {
            cfg.Save();
        }
        if (UI::Checkbox(Tr("settings.item_tooltips", "Live Floating Item Tooltip Cards (Inventory / Chest / Barter Menus)").c_str(), &cfg.enableItemTooltips)) {
            cfg.Save();
        }
        UI::TextColored(kColMuted, "%s", Tr("settings.item_tooltips_hint", "Automatically displays a persistent card showing Relic traits, Weapon Banes/Seals, and Aegis adaptations whenever you highlight an item.").c_str());

        const std::string c0 = Tr("pos.top_right", "Top-Right (Recommended)");
        const std::string c1 = Tr("pos.bottom_right", "Bottom-Right");
        const std::string c2 = Tr("pos.top_left", "Top-Left");
        const char* corners[3] = { c0.c_str(), c1.c_str(), c2.c_str() };
        if (UI::Combo(Tr("settings.tooltip_pos", "Floating Item Card Position").c_str(), &cfg.tooltipCorner, corners, 3)) {
            cfg.Save();
        }

        UI::Spacing();
        if (UI::Checkbox(Tr("settings.flow_bar", "Live Visual Combat Flow Meter Bar (On-Screen HUD)").c_str(), &cfg.enableFlowBar)) {
            cfg.Save();
        }
        UI::TextColored(kColMuted, "%s", Tr("settings.flow_bar_hint", "Renders a sleek Combat Flow & Overdrive bar directly on screen during combat (auto-hides when Flow reaches 0).").c_str());
        const std::string b0 = Tr("pos.bottom_center", "Bottom-Center (Recommended)");
        const std::string b1 = Tr("pos.bottom_left", "Bottom-Left");
        const std::string b2 = Tr("pos.top_left_short", "Top-Left");
        const std::string b3 = Tr("pos.top_center", "Top-Center");
        const char* barPositions[4] = { b0.c_str(), b1.c_str(), b2.c_str(), b3.c_str() };
        if (UI::Combo(Tr("settings.flow_bar_pos", "Visual Flow Meter Bar Position").c_str(), &cfg.flowBarPosition, barPositions, 4)) {
            cfg.Save();
        }

        UI::Spacing();
        UI::TextColored(kColViolet, "ShadowMask On-Screen Suspicion & Masked Identity HUD Position:");
        static constexpr const char* kSmHudPositionsSet[] = {
            "Top-Center (Default - Below Compass)",
            "Top-Left",
            "Top-Right",
            "Bottom-Left",
            "Bottom-Center",
            "Bottom-Right"
        };
        UI::SetNextItemWidth(320.0f * emSet);
        if (UI::Combo("ShadowMask HUD Anchor##SetSmHudPos", &cfg.shadowMaskHudPosition, kSmHudPositionsSet, 6)) {
            cfg.Save();
        }
        UI::SetNextItemWidth(220.0f * emSet);
        if (UI::SliderFloat("ShadowMask HUD Offset X##SetSmHudX", &cfg.shadowMaskHudOffsetX, -1000.0f, 1000.0f, "%.0f px")) {
            cfg.Save();
        }
        UI::SameLine();
        UI::SetNextItemWidth(220.0f * emSet);
        if (UI::SliderFloat("ShadowMask HUD Offset Y##SetSmHudY", &cfg.shadowMaskHudOffsetY, -600.0f, 600.0f, "%.0f px")) {
            cfg.Save();
        }
        UI::SameLine();
        if (UI::SmallButton("Reset##SetSmHudReset")) {
            cfg.shadowMaskHudPosition = 0;
            cfg.shadowMaskHudOffsetX = 0.0f;
            cfg.shadowMaskHudOffsetY = 0.0f;
            cfg.Save();
        }

        UI::Spacing();
        if (UI::Button(Tr("btn.save_hub_settings", "Save Hub Settings").c_str())) {
            cfg.Save();
            ctrl.SaveSuitePreset("_AutoBackup_LastSaved", true);
            ctrl.SetLastStatus(Tr("status.saved_hub", "Saved ResonanceHub.json & updated Suite Auto-Backup!"));
        }
        UI::SameLine();
        if (UI::Button(Tr("btn.mute_all_notif", "Mute All Notifications").c_str())) {
            ctrl.SetAllNotificationsEnabled(false);
        }
        UI::SameLine();
        if (UI::Button(Tr("btn.restore_notif", "Restore Notifications").c_str())) {
            ctrl.SetAllNotificationsEnabled(true);
        }

        // v1.5.1 Update-Proof Suite Preset Backup & Smart-Merge Restore
        UI::Spacing();
        DrawSectionHeader(Tr("settings.presets_header", "SUITE PRESET BACKUP & UPDATE-PROOF RESTORE").c_str(), kColGoldBright);
        UI::TextWrapped("%s", Tr("settings.presets_desc", "Save all 9 Suite mod configs + Hub settings into Data\\SKSE\\Plugins\\ResonanceHub\\Profiles\\ (never overwritten on mod updates!). Restoring performs a smart deep-merge.").c_str());
        UI::Spacing();

        UI::SetNextItemWidth(260.0f);
        UI::InputText(std::format("{}##SuitePresetName", Tr("settings.preset_name", "Preset Name")).c_str(), _presetNameBuf, sizeof(_presetNameBuf));
        UI::SameLine();
        if (UI::Button(Tr("btn.save_preset", "Save Current Suite Preset").c_str())) {
            ctrl.SaveSuitePreset(_presetNameBuf, false);
        }
        if (ctrl.HasAutoBackup()) {
            UI::SameLine();
            UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.25f, 0.11f, 0.96f));
            if (UI::Button(Tr("btn.restore_autobackup", "Restore Last Auto-Backup").c_str())) {
                ctrl.LoadSuitePreset("_AutoBackup_LastSaved");
            }
            UI::PopStyleColor();
        }

        UI::Spacing();
        const auto presetsCopy = ctrl.GetPresets();
        if (presetsCopy.empty()) {
            UI::TextColored(kColMuted, "%s", Tr("settings.no_presets", "No saved presets yet. Save a preset above (or click Save & Live Reload on any mod to create an automatic backup).").c_str());
        } else if (UI::BeginTable("##PresetTbl", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
            UI::TableSetupColumn(Tr("col.preset", "Preset").c_str(), ImGuiTableColumnFlags_WidthStretch);
            UI::TableSetupColumn(Tr("col.saved_at", "Saved At").c_str(), ImGuiTableColumnFlags_WidthFixed, 155.0f);
            UI::TableSetupColumn(Tr("col.configs", "Configs").c_str(), ImGuiTableColumnFlags_WidthFixed, 75.0f);
            UI::TableSetupColumn(Tr("col.actions", "Actions").c_str(), ImGuiTableColumnFlags_WidthFixed, 255.0f);
            UI::TableHeadersRow();

            for (const auto& p : presetsCopy) {
                UI::TableNextRow();
                UI::PushID(p.name.c_str());
                UI::TableNextColumn();
                if (p.isAutoBackup) {
                    UI::TextColored(kColGoldBright, "%s", Tr("settings.auto_backup", "Auto-Backup (Last Saved)").c_str());
                } else {
                    UI::TextColored(kColGreen, "%s", p.name.c_str());
                }
                UI::TableNextColumn(); UI::TextColored(kColMuted, "%s", p.savedAt.c_str());
                UI::TableNextColumn(); UI::Text("%d %s", p.modCount, Tr("unit.mods", "mods").c_str());
                UI::TableNextColumn();
                if (UI::Button(Tr("btn.apply_reload_all", "Apply & Reload All").c_str())) {
                    ctrl.LoadSuitePreset(p.name);
                }
                if (!p.isAutoBackup) {
                    UI::SameLine();
                    if (UI::Button(Tr("btn.delete", "Delete").c_str())) {
                        ctrl.DeleteSuitePreset(p.name);
                    }
                }
                UI::PopID();
            }
            UI::EndTable();
        }
    }

    void HubUI::DrawFooterBar()
    {
        auto& ctrl = SuiteController::GetSingleton();
        const auto status = ctrl.GetLastStatus();
        UI::Separator();
        UI::TextColored(kColGold, "%s", Tr("footer.status", "Status:").c_str());
        UI::SameLine();
        UI::TextColored(kColMuted, "%s", status.c_str());
    }
}

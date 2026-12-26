// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#include "ShadowMaskHudOverlay.h"
#include "Config.h"
#include "OverlayRenderer.h"
#include "SMFBridge.h"

namespace ResonanceHub
{
    namespace
    {
        constexpr std::uint32_t kMsgShadowMaskHud = 0x534D5549u;  // 'SMUI'

        bool IsShadowHudHiddenByMenu()
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui) return true;
            if (ui->GameIsPaused()) return true;
            return ui->IsMenuOpen(RE::MainMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::FaderMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MistMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::Console::MENU_NAME) ||
                   ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MapMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::TweenMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::JournalMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::BarterMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MagicMenu::MENU_NAME);
        }

        const char* DisguiseFactionLabel(std::uint8_t a_fac) noexcept
        {
            switch (a_fac) {
            case 1:  return "Bandit";
            case 2:  return "Forsworn";
            case 3:  return "Thalmor";
            case 4:  return "Imperial Legion";
            case 5:  return "Stormcloak";
            case 6:  return "Necromancer";
            case 7:  return "Vampire";
            case 8:  return "Silver Hand";
            default: return "None";
            }
        }

        const char* SecretGuildLabel(std::uint8_t a_kind) noexcept
        {
            switch (a_kind) {
            case 1:  return "Thieves Guild";
            case 2:  return "Dark Brotherhood";
            default: return "None";
            }
        }

        std::string SafeFixedString(const char* a_buf, std::size_t a_cap)
        {
            if (!a_buf || a_cap == 0) return {};
            std::size_t len = 0;
            while (len < a_cap && a_buf[len] != '\0') ++len;
            return std::string(a_buf, len);
        }
    }

    ShadowMaskHudOverlay& ShadowMaskHudOverlay::GetSingleton() noexcept
    {
        static ShadowMaskHudOverlay instance;
        return instance;
    }

    void ShadowMaskHudOverlay::RegisterListener()
    {
        if (_listenerRegistered.exchange(true)) {
            return;
        }
        if (auto* mi = SKSE::GetMessagingInterface()) {
            mi->RegisterListener("ShadowMask", OnShadowMaskMessage);
            SKSE::log::info("ResonanceHub v2.3.0: Registered live ShadowMask Suspicion & Identity HUD listener ('SMUI').");
        } else {
            _listenerRegistered.store(false);
        }
    }

    void ShadowMaskHudOverlay::Reset()
    {
        std::scoped_lock lock(_mutex);
        _packet = {};
        _hasPacket = false;
        _visible.store(false, std::memory_order_release);
    }

    void ShadowMaskHudOverlay::OnShadowMaskMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg || a_msg->type != kMsgShadowMaskHud || !a_msg->data || a_msg->dataLen < sizeof(ShadowMaskHudPacket)) {
            return;
        }
        ShadowMaskHudPacket incoming{};
        std::memcpy(&incoming, a_msg->data, sizeof(ShadowMaskHudPacket));
        incoming.maskItemName[sizeof(incoming.maskItemName) - 1] = '\0';
        incoming.observerName[sizeof(incoming.observerName) - 1] = '\0';
        incoming.currentHoldName[sizeof(incoming.currentHoldName) - 1] = '\0';
        GetSingleton().UpdateFromPayload(incoming);
    }

    void ShadowMaskHudOverlay::UpdateFromPayload(const ShadowMaskHudPacket& a_pkt)
    {
        const bool active = (a_pkt.hudEnabled != 0 && a_pkt.alertMode != 0);
        {
            std::scoped_lock lock(_mutex);
            _packet = a_pkt;
            _hasPacket = true;
            _lastPacketTime = std::chrono::steady_clock::now();
        }
        _visible.store(active, std::memory_order_release);

        if (active) {
            OverlayRenderer::GetSingleton().EnsureOverlayReadyForTooltip();
        }
    }

    bool ShadowMaskHudOverlay::CopyLatestPacket(ShadowMaskHudPacket& a_out) const
    {
        std::scoped_lock lock(_mutex);
        if (!_hasPacket) return false;
        a_out = _packet;
        return true;
    }

    bool ShadowMaskHudOverlay::ShouldRender() const
    {
        if (!_visible.load(std::memory_order_acquire)) {
            return false;
        }
        if (IsShadowHudHiddenByMenu()) {
            return false;
        }
        std::scoped_lock lock(_mutex);
        if (!_hasPacket || _packet.hudEnabled == 0 || _packet.alertMode == 0) {
            return false;
        }
        const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - _lastPacketTime).count();
        return elapsedMs <= 2500;
    }

    void ShadowMaskHudOverlay::RenderHudBar()
    {
        ShadowMaskHudPacket pkt{};
        {
            std::scoped_lock lock(_mutex);
            if (!_hasPacket) return;
            pkt = _packet;
        }

        const auto& cfg = Config::GetSingleton();
        const ImVec2 disp = UI::GetDisplaySize();
        const float uiScale = std::clamp(cfg.uiScale, 0.80f, 1.80f);
        const float fontScale = std::clamp(cfg.fontScale, 0.80f, 2.20f);
        const float scale = std::max(uiScale, 1.0f + (fontScale - 1.0f) * 0.60f);

        if (!SMFBridge::IsInSmfRender()) {
            constexpr float kBaseFontRatio = 18.0f / 32.0f;
            ImGui::GetIO().FontGlobalScale = fontScale * kBaseFontRatio;
        }

        // Configurable screen anchor + X/Y pixel offset (v2.6.1) so ShadowMask HUD never clashes with Compass / Nordic UI / TrueHUD!
        const bool compactMaskPill = (pkt.alertMode == 1);
        const float winW = std::min(disp.x * 0.52f, (compactMaskPill ? 320.0f : 376.0f) * scale);
        const float barH = 12.0f * scale;
        const float padX = 32.0f;
        const float padTop = 54.0f;
        const float padBottom = 110.0f;

        ImVec2 pos{};
        ImVec2 pivot{};
        switch (cfg.shadowMaskHudPosition) {
        case 1:  // Top-Left
            pos   = ImVec2(padX, 36.0f);
            pivot = ImVec2(0.0f, 0.0f);
            break;
        case 2:  // Top-Right
            pos   = ImVec2(disp.x - padX, 36.0f);
            pivot = ImVec2(1.0f, 0.0f);
            break;
        case 3:  // Bottom-Left
            pos   = ImVec2(padX, disp.y - padBottom);
            pivot = ImVec2(0.0f, 1.0f);
            break;
        case 4:  // Bottom-Center
            pos   = ImVec2(disp.x * 0.5f, disp.y - 168.0f);
            pivot = ImVec2(0.5f, 1.0f);
            break;
        case 5:  // Bottom-Right
            pos   = ImVec2(disp.x - padX, disp.y - padBottom);
            pivot = ImVec2(1.0f, 1.0f);
            break;
        default: // 0 = Top-Center (Default - cleanly below Skyrim's compass)
            pos   = ImVec2(disp.x * 0.5f, padTop);
            pivot = ImVec2(0.5f, 0.0f);
            break;
        }
        pos.x = std::clamp(pos.x + cfg.shadowMaskHudOffsetX, 8.0f, std::max(8.0f, disp.x - 8.0f));
        pos.y = std::clamp(pos.y + cfg.shadowMaskHudOffsetY, 8.0f, std::max(8.0f, disp.y - 8.0f));

        const float pct = std::clamp(pkt.suspicionPct, 0.0f, 100.0f);
        const float t = static_cast<float>(UI::GetTime());
        const float pulse = 0.5f + 0.5f * std::sin(t * 7.5f);

        ImVec4 accentCol{};
        ImVec4 fillColL{};
        ImVec4 fillColR{};
        if (pkt.alertMode == 4) {
            // Cover Blown - Pulsing Crimson
            accentCol = ImVec4(0.98f, 0.24f + 0.14f * pulse, 0.24f, 1.00f);
            fillColL  = ImVec4(0.74f, 0.10f, 0.12f, 0.98f);
            fillColR  = ImVec4(0.98f, 0.28f, 0.24f, 1.00f);
        } else if (pkt.alertMode == 5) {
            // Secret Guild Scrutiny by Hold Guards - Gold / Crimson
            accentCol = (pct >= 50.0f)
                ? ImVec4(0.98f, 0.36f, 0.24f, 1.00f)
                : ImVec4(0.96f, 0.72f, 0.24f, 1.00f);
            fillColL  = ImVec4(0.84f, 0.44f, 0.12f, 0.96f);
            fillColR  = (pct >= 50.0f)
                ? ImVec4(0.96f, 0.24f, 0.22f, 1.00f)
                : ImVec4(0.98f, 0.78f, 0.28f, 1.00f);
        } else if (pkt.alertMode == 3) {
            // Active Faction Disguise Under Suspicion - Indigo -> Amber -> Crimson
            if (pct >= 65.0f) {
                accentCol = ImVec4(0.98f, 0.34f, 0.24f, 1.00f);
                fillColL  = ImVec4(0.85f, 0.34f, 0.12f, 0.96f);
                fillColR  = ImVec4(0.98f, 0.26f, 0.24f, 1.00f);
            } else if (pct >= 30.0f) {
                accentCol = ImVec4(0.96f, 0.70f, 0.22f, 1.00f);
                fillColL  = ImVec4(0.56f, 0.36f, 0.84f, 0.95f);
                fillColR  = ImVec4(0.96f, 0.70f, 0.22f, 0.98f);
            } else {
                accentCol = ImVec4(0.68f, 0.56f, 0.98f, 1.00f);
                fillColL  = ImVec4(0.32f, 0.28f, 0.72f, 0.95f);
                fillColR  = ImVec4(0.68f, 0.56f, 0.98f, 0.98f);
            }
        } else if (pkt.alertMode == 2) {
            // Disguise Holding Cleanly - Calm Shadow Violet
            accentCol = ImVec4(0.64f, 0.54f, 0.96f, 0.98f);
            fillColL  = ImVec4(0.28f, 0.24f, 0.62f, 0.92f);
            fillColR  = ImVec4(0.58f, 0.48f, 0.92f, 0.95f);
        } else {
            // Masked Outlaw Pill - Deep Obsidian & Violet-Silver
            accentCol = ImVec4(0.76f, 0.64f, 0.98f, 0.96f);
            fillColL  = accentCol;
            fillColR  = accentCol;
        }

        const ImVec4 borderCol(
            accentCol.x,
            accentCol.y,
            accentCol.z,
            (pkt.alertMode == 4) ? (0.72f + 0.28f * pulse) : 0.66f);

        UI::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
        UI::SetNextWindowSize(ImVec2(winW, 0.0f), ImGuiCond_Always);

        UI::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.032f, 0.035f, 0.062f, compactMaskPill ? 0.78f : 0.88f));
        UI::PushStyleColor(ImGuiCol_Border, borderCol);
        UI::PushStyleVar(ImGuiStyleVar_WindowBorderSize, (pkt.alertMode == 4) ? 2.0f : 1.3f);
        UI::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
        UI::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f * scale, (compactMaskPill ? 6.0f : 8.0f) * scale));

        constexpr ImGuiWindowFlags kHudFlags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoSavedSettings;

        if (UI::Begin("##ResonanceShadowMaskHud", nullptr, kHudFlags)) {
            if (SMFBridge::IsInSmfRender()) {
                UI::SetWindowFontScale(fontScale);
            }

            const std::string maskName = SafeFixedString(pkt.maskItemName, sizeof(pkt.maskItemName));
            const std::string obsName  = SafeFixedString(pkt.observerName, sizeof(pkt.observerName));
            const std::string holdName = SafeFixedString(pkt.currentHoldName, sizeof(pkt.currentHoldName));
            const char* facName        = DisguiseFactionLabel(pkt.disguiseFaction);
            const char* guildName      = SecretGuildLabel(pkt.secretGuildExposed);

            if (compactMaskPill) {
                // Sleek minimal Masked Outlaw indicator
                UI::TextColored(accentCol, "MASKED OUTLAW");
                const std::string rightTxt = (pkt.currentHoldMaskedBounty > 0)
                    ? std::format("{}: {}g", holdName.empty() ? "Hold" : holdName, pkt.currentHoldMaskedBounty)
                    : std::format("{}: Clean", holdName.empty() ? "Hold" : holdName);
                const float rw = UI::CalcTextSize(rightTxt.c_str()).x;
                UI::SameLine(std::max(120.0f * scale, UI::GetWindowContentRegionMax().x - rw));
                UI::TextColored(
                    (pkt.currentHoldMaskedBounty > 0) ? ImVec4(0.96f, 0.56f, 0.34f, 1.0f) : ImVec4(0.76f, 0.80f, 0.88f, 0.92f),
                    "%s", rightTxt.c_str());

                if (!maskName.empty()) {
                    UI::TextColored(ImVec4(0.64f, 0.68f, 0.78f, 0.90f), "Identity Concealed (%s)", maskName.c_str());
                }
            } else {
                // Full Disguise / Cover Blown / Guild Scrutiny HUD with gradient Suspicion Bar
                std::string leftTitle;
                std::string rightTxt;
                if (pkt.alertMode == 4) {
                    leftTitle = "COVER BLOWN!";
                    rightTxt  = std::format("{} Compromised", facName);
                } else if (pkt.alertMode == 5) {
                    leftTitle = std::format("GUARD SCRUTINY: {}", guildName);
                    rightTxt  = std::format("{:.0f}%", pct);
                } else {
                    leftTitle = std::format("{} DISGUISE", facName);
                    rightTxt  = (pct > 1.0f) ? std::format("Suspicion {:.0f}%", pct) : "Holding";
                }

                UI::TextColored(accentCol, "%s", leftTitle.c_str());
                const float rw = UI::CalcTextSize(rightTxt.c_str()).x;
                UI::SameLine(std::max(140.0f * scale, UI::GetWindowContentRegionMax().x - rw));
                UI::TextColored(
                    (pkt.alertMode == 4 || pct >= 50.0f) ? accentCol : ImVec4(0.90f, 0.90f, 0.94f, 0.98f),
                    "%s", rightTxt.c_str());

                // Gradient progress bar
                const ImVec2 p0 = UI::GetCursorScreenPos();
                const float availW = UI::GetContentRegionAvail().x;
                const ImVec2 p1(p0.x + availW, p0.y + barH);
                auto* dl = UI::GetWindowDrawList();

                UI::DrawRectFilled(dl, p0, p1, IM_COL32(14, 15, 26, 235), 3.0f);

                const float ratio = std::clamp(pct / 100.0f, 0.0f, 1.0f);
                if (ratio > 0.005f) {
                    const float fillW = std::max(3.0f, availW * ratio);
                    const ImVec2 f1(p0.x + fillW, p1.y);
                    UI::DrawRectFilledMultiColor(
                        dl, p0, f1,
                        UI::ColorConvertFloat4ToU32(fillColL),
                        UI::ColorConvertFloat4ToU32(fillColR),
                        UI::ColorConvertFloat4ToU32(fillColR),
                        UI::ColorConvertFloat4ToU32(fillColL));
                    UI::DrawRectFilled(
                        dl,
                        ImVec2(p0.x, p0.y),
                        ImVec2(f1.x, p0.y + barH * 0.35f),
                        IM_COL32(255, 255, 255, 42));
                }

                // 50% Warning tick
                const float midX = p0.x + availW * 0.5f;
                UI::DrawLine(dl, ImVec2(midX, p0.y - 1.0f), ImVec2(midX, p1.y + 1.0f), IM_COL32(255, 210, 110, 150), 1.4f);

                UI::DrawRect(dl, p0, p1, UI::ColorConvertFloat4ToU32(borderCol), 3.0f, 0, 1.2f);
                UI::Dummy(ImVec2(availW, barH + 2.0f));

                // Compact context footer: active cover bonuses + nearest observer
                std::string leftFoot;
                if (pkt.alertMode == 5) {
                    leftFoot = obsName.empty() ? "Keep distance from Hold Guards" : std::format("Watcher: {}", obsName);
                } else if (pkt.alertMode == 4) {
                    leftFoot = obsName.empty() ? "Escape cell or wait for cooldown" : std::format("Spotted by: {}", obsName);
                } else {
                    leftFoot = std::format("{} pc(s)", pkt.disguisePieces);
                    if (pkt.isMasked)         leftFoot += " | Masked";
                    if (pkt.raceBonusActive)  leftFoot += " | Race";
                    if (pkt.nightBonusActive) leftFoot += " | Night";
                }

                UI::TextColored(ImVec4(0.68f, 0.72f, 0.82f, 0.92f), "%s", leftFoot.c_str());

                if (pkt.alertMode == 3 && !obsName.empty()) {
                    const std::string obsTxt = std::format("Watcher: {}", obsName);
                    const float ow = UI::CalcTextSize(obsTxt.c_str()).x;
                    UI::SameLine(std::max(140.0f * scale, UI::GetWindowContentRegionMax().x - ow));
                    UI::TextColored(accentCol, "%s", obsTxt.c_str());
                }
            }
        }
        UI::End();

        UI::PopStyleVar(3);
        UI::PopStyleColor(2);
    }
}

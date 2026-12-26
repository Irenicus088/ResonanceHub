// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#include "ArtisanHudOverlay.h"
#include "Config.h"
#include "OverlayRenderer.h"
#include "SMFBridge.h"
#include "ShadowMaskHudOverlay.h"

namespace ResonanceHub
{
    namespace
    {
        constexpr std::uint32_t kMsgArtisanHud = 0x41535549u;  // 'ASUI'

        bool IsArtisanHudHiddenByMenu(bool a_allowDialogue)
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui) return true;
            const bool inDialogueMenu = ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME);
            if (a_allowDialogue && inDialogueMenu) {
                return ui->IsMenuOpen(RE::MainMenu::MENU_NAME) ||
                       ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) ||
                       ui->IsMenuOpen(RE::Console::MENU_NAME) ||
                       ui->IsMenuOpen(RE::BarterMenu::MENU_NAME);
            }
            if (ui->GameIsPaused()) return true;
            return ui->IsMenuOpen(RE::MainMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::FaderMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MistMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::Console::MENU_NAME) ||
                   inDialogueMenu ||
                   ui->IsMenuOpen(RE::MapMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::TweenMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::JournalMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::BarterMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MagicMenu::MENU_NAME);
        }

        std::string SafeFixedStr(const char* a_buf, std::size_t a_cap)
        {
            if (!a_buf || a_cap == 0) return {};
            std::size_t len = 0;
            while (len < a_cap && a_buf[len] != '\0') ++len;
            return std::string(a_buf, len);
        }
    }

    ArtisanHudOverlay& ArtisanHudOverlay::GetSingleton() noexcept
    {
        static ArtisanHudOverlay instance;
        return instance;
    }

    void ArtisanHudOverlay::RegisterListener()
    {
        if (_listenerRegistered.exchange(true)) {
            return;
        }
        if (auto* mi = SKSE::GetMessagingInterface()) {
            mi->RegisterListener("ArtisanServicesNG", OnArtisanMessage);
            SKSE::log::info("ResonanceHub v2.4.0: Registered live Artisan Services NG Proximity & Order HUD listener ('ASUI').");
        } else {
            _listenerRegistered.store(false);
        }
    }

    void ArtisanHudOverlay::Reset()
    {
        std::scoped_lock lock(_mutex);
        _packet = {};
        _hasPacket = false;
        _visible.store(false, std::memory_order_release);
    }

    void ArtisanHudOverlay::OnArtisanMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg || a_msg->type != kMsgArtisanHud || !a_msg->data || a_msg->dataLen < sizeof(ArtisanHudPacket)) {
            return;
        }
        ArtisanHudPacket incoming{};
        std::memcpy(&incoming, a_msg->data, sizeof(ArtisanHudPacket));
        incoming.artisanName[sizeof(incoming.artisanName) - 1] = '\0';
        incoming.readyItemName[sizeof(incoming.readyItemName) - 1] = '\0';
        GetSingleton().UpdateFromPayload(incoming);
    }

    void ArtisanHudOverlay::UpdateFromPayload(const ArtisanHudPacket& a_pkt)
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

    bool ArtisanHudOverlay::CopyLatestPacket(ArtisanHudPacket& a_out) const
    {
        std::scoped_lock lock(_mutex);
        if (!_hasPacket) return false;
        a_out = _packet;
        return true;
    }

    bool ArtisanHudOverlay::IsInArtisanDialogue() const
    {
        std::scoped_lock lock(_mutex);
        if (!_hasPacket || _packet.inDialogue == 0) {
            return false;
        }
        const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - _lastPacketTime).count();
        if (elapsedMs > 4000) return false;
        auto* ui = RE::UI::GetSingleton();
        return ui && ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME);
    }

    bool ArtisanHudOverlay::ShouldRender() const
    {
        if (!_visible.load(std::memory_order_acquire)) {
            return false;
        }
        bool allowDialogue = false;
        {
            std::scoped_lock lock(_mutex);
            if (!_hasPacket || _packet.alertMode == 0) {
                return false;
            }
            if (_packet.hudEnabled == 0 && _packet.inDialogue == 0) {
                return false;
            }
            allowDialogue = (_packet.inDialogue != 0);
            const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - _lastPacketTime).count();
            if (elapsedMs > 3500) return false;
        }
        if (IsArtisanHudHiddenByMenu(allowDialogue)) {
            return false;
        }
        return true;
    }

    void ArtisanHudOverlay::RenderHudBar()
    {
        ArtisanHudPacket pkt{};
        {
            std::scoped_lock lock(_mutex);
            if (!_hasPacket) return;
            pkt = _packet;
        }

        const auto& cfg = Config::GetSingleton();
        const ImVec2 disp = UI::GetDisplaySize();
        const float uiScale = std::clamp(cfg.uiScale, 0.80f, 1.80f);
        const float fontScale = std::clamp(cfg.fontScale, 0.50f, 2.20f);
        const float scale = std::max(uiScale, 1.0f + (fontScale - 1.0f) * 0.60f);

        if (!SMFBridge::IsInSmfRender()) {
            constexpr float kBaseFontRatio = 18.0f / 32.0f;
            ImGui::GetIO().FontGlobalScale = fontScale * kBaseFontRatio;
        }

        const bool shadowAtTopCenter = (cfg.shadowMaskHudPosition == 0 && std::abs(cfg.shadowMaskHudOffsetX) < 180.0f && std::abs(cfg.shadowMaskHudOffsetY) < 75.0f);
        const bool shadowActive = shadowAtTopCenter && ShadowMaskHudOverlay::GetSingleton().ShouldRender();
        const float topY = shadowActive ? (132.0f * scale) : 54.0f;
        const float winW = std::min(disp.x * 0.50f, 344.0f * scale);

        const bool isDialogue = (pkt.inDialogue != 0);
        const bool isReady = (!isDialogue && pkt.alertMode == 2);
        const float t = static_cast<float>(UI::GetTime());
        const float pulse = 0.5f + 0.5f * std::sin(t * 5.0f);

        const ImVec4 accentCol = isDialogue
            ? ImVec4(0.98f, 0.80f + 0.10f * pulse, 0.28f, 1.00f)
            : (isReady
                ? ImVec4(0.98f, 0.82f + 0.12f * pulse, 0.30f, 1.00f)
                : ((pkt.artisanRole == 2)
                    ? ImVec4(0.45f, 0.78f, 0.98f, 0.96f)
                    : ImVec4(0.95f, 0.68f, 0.24f, 0.96f)));
        const ImVec4 borderCol(accentCol.x, accentCol.y, accentCol.z, (isReady || isDialogue) ? (0.72f + 0.26f * pulse) : 0.62f);

        const float dlgWinW = isDialogue ? std::min(disp.x * 0.58f, 430.0f * scale) : winW;
        UI::SetNextWindowPos(ImVec2(disp.x * 0.5f, isDialogue ? 42.0f : topY), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
        UI::SetNextWindowSize(ImVec2(dlgWinW, 0.0f), ImGuiCond_Always);

        UI::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.036f, 0.042f, 0.068f, isDialogue ? 0.90f : 0.82f));
        UI::PushStyleColor(ImGuiCol_Border, borderCol);
        UI::PushStyleVar(ImGuiStyleVar_WindowBorderSize, (isReady || isDialogue) ? 1.8f : 1.2f);
        UI::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
        UI::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f * scale, 6.0f * scale));

        constexpr ImGuiWindowFlags kHudFlags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoSavedSettings;

        if (UI::Begin("##ResonanceArtisanHud", nullptr, kHudFlags)) {
            if (SMFBridge::IsInSmfRender()) {
                UI::SetWindowFontScale(fontScale);
            }

            const auto keyLbl = Config::VirtualKeyToLabel(cfg.toggleKeyVK);
            if (isDialogue) {
                const std::string artName = SafeFixedStr(pkt.artisanName, sizeof(pkt.artisanName));
                const char* roleTitle = (pkt.artisanRole == 3)
                    ? "ASK MASTER ARTISAN"
                    : ((pkt.artisanRole == 2) ? "ASK ENCHANTER" : "ASK BLACKSMITH");
                UI::TextColored(accentCol, "%s: %s", roleTitle, artName.empty() ? "Artisan" : artName.c_str());
                const std::string rightTxt = std::format("[{}] Open Workshop", keyLbl);
                const float rw = UI::CalcTextSize(rightTxt.c_str()).x;
                UI::SameLine(std::max(180.0f * scale, UI::GetWindowContentRegionMax().x - rw));
                UI::TextColored(ImVec4(0.45f, 0.95f, 0.62f, 1.0f), "%s", rightTxt.c_str());

                std::string detail;
                if (pkt.smithingSkill > 0)   detail += std::format("Smithing {} (Forge & Temper)", pkt.smithingSkill);
                if (pkt.enchantingSkill > 0) {
                    if (!detail.empty()) detail += "  |  ";
                    detail += std::format("Enchanting {}", pkt.enchantingSkill);
                }
                if (pkt.readyOrderCount > 0) {
                    detail += std::format("  |  {} Order(s) Ready!", pkt.readyOrderCount);
                }
                UI::TextColored(ImVec4(0.84f, 0.86f, 0.92f, 0.95f), "%s", detail.c_str());
            } else if (isReady) {
                const std::string itemName = SafeFixedStr(pkt.readyItemName, sizeof(pkt.readyItemName));
                UI::TextColored(accentCol, "ARTISAN ORDER READY (%d)", pkt.readyOrderCount);
                const std::string rightTxt = std::format("[{}] Collect", keyLbl);
                const float rw = UI::CalcTextSize(rightTxt.c_str()).x;
                UI::SameLine(std::max(140.0f * scale, UI::GetWindowContentRegionMax().x - rw));
                UI::TextColored(ImVec4(0.45f, 0.92f, 0.58f, 1.0f), "%s", rightTxt.c_str());

                if (!itemName.empty()) {
                    UI::TextColored(ImVec4(0.86f, 0.86f, 0.90f, 0.95f), "%s", itemName.c_str());
                }
            } else {
                const std::string artName = SafeFixedStr(pkt.artisanName, sizeof(pkt.artisanName));
                const char* roleTitle = (pkt.artisanRole == 3)
                    ? "MASTER ARTISAN"
                    : ((pkt.artisanRole == 2) ? "ENCHANTER NEARBY" : "BLACKSMITH NEARBY");
                UI::TextColored(accentCol, "%s", roleTitle);
                const std::string rightTxt = std::format("[{}] Services", keyLbl);
                const float rw = UI::CalcTextSize(rightTxt.c_str()).x;
                UI::SameLine(std::max(140.0f * scale, UI::GetWindowContentRegionMax().x - rw));
                UI::TextColored(ImVec4(0.76f, 0.80f, 0.88f, 0.94f), "%s", rightTxt.c_str());

                std::string detail = artName.empty() ? "Artisan" : artName;
                if (pkt.smithingSkill > 0)   detail += std::format(" | Smith {}", pkt.smithingSkill);
                if (pkt.enchantingSkill > 0) detail += std::format(" | Ench {}", pkt.enchantingSkill);
                UI::TextColored(ImVec4(0.72f, 0.76f, 0.84f, 0.92f), "%s", detail.c_str());
            }
        }
        UI::End();

        UI::PopStyleVar(3);
        UI::PopStyleColor(2);
    }
}

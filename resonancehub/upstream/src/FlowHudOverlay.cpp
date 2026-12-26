#include "FlowHudOverlay.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "SMFBridge.h"

namespace ResonanceHub
{
    namespace
    {
        constexpr std::uint32_t kMsgFlowHudState = 0x43465549u;  // 'CFUI'

        bool IsHudHiddenByMenu()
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

        std::string WeaponClassShortLabel(std::uint8_t a_cls)
        {
            switch (a_cls) {
            case 1:  return Tr("flow.style.sword",      "Sword");
            case 2:  return Tr("flow.style.dagger",     "Dagger");
            case 3:  return Tr("flow.style.axe",        "Axe");
            case 4:  return Tr("flow.style.mace",       "Mace");
            case 5:  return Tr("flow.style.bow",        "Bow");
            case 6:  return Tr("flow.style.spellsword", "Spellsword");
            default: return Tr("flow.style.martial",    "Martial");
            }
        }

        std::string TierLabel(std::uint8_t a_tier, bool a_overdrive)
        {
            if (a_overdrive) return Tr("flow.tier.overdrive", "OVERDRIVE");
            switch (a_tier) {
            case 1:  return Tr("flow.tier.1", "TIER I · KINDLED");
            case 2:  return Tr("flow.tier.2", "TIER II · SURGING");
            case 3:  return Tr("flow.tier.3", "TIER III · APEX FLOW");
            default: return Tr("flow.tier.0", "COMBAT FLOW");
            }
        }
    }

    FlowHudOverlay& FlowHudOverlay::GetSingleton() noexcept
    {
        static FlowHudOverlay instance;
        return instance;
    }

    void FlowHudOverlay::RegisterListener()
    {
        if (_listenerRegistered.exchange(true)) {
            return;
        }
        if (auto* mi = SKSE::GetMessagingInterface()) {
            mi->RegisterListener("CombatFlow", OnCombatFlowMessage);
            SKSE::log::info("ResonanceHub v1.5.0: Registered live CombatFlow Visual HUD Meter listener ('CFUI').");
        } else {
            _listenerRegistered.store(false);
        }
    }

    void FlowHudOverlay::Reset()
    {
        std::scoped_lock lock(_mutex);
        _state = {};
        _visible.store(false, std::memory_order_release);
    }

    void FlowHudOverlay::OnCombatFlowMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg || a_msg->type != kMsgFlowHudState || !a_msg->data || a_msg->dataLen < sizeof(FlowHudState)) {
            return;
        }
        FlowHudState incoming{};
        std::memcpy(&incoming, a_msg->data, sizeof(FlowHudState));
        GetSingleton().UpdateFromPayload(incoming);
    }

    void FlowHudOverlay::UpdateFromPayload(const FlowHudState& a_state)
    {
        const bool active = (a_state.flow > 0.05f || a_state.overdriveActive != 0 || a_state.overdriveCooldown > 0.05f);
        {
            std::scoped_lock lock(_mutex);
            _state = a_state;
            _lastPacketTime = std::chrono::steady_clock::now();
        }
        _visible.store(active, std::memory_order_release);

        if (active && Config::GetSingleton().enableFlowBar) {
            // Safe lazy activation: never hooks on Main Menu; activates only on first live combat hit!
            OverlayRenderer::GetSingleton().EnsureOverlayReadyForTooltip();
        }
    }

    bool FlowHudOverlay::ShouldRender() const
    {
        if (!Config::GetSingleton().enableFlowBar || !_visible.load(std::memory_order_acquire)) {
            return false;
        }
        if (IsHudHiddenByMenu()) {
            return false;
        }
        std::scoped_lock lock(_mutex);
        const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - _lastPacketTime).count();
        if (elapsedMs > 2500) {
            return false;
        }
        return (_state.flow > 0.05f || _state.overdriveActive != 0 || _state.overdriveCooldown > 0.05f);
    }

    void FlowHudOverlay::RenderHudBar()
    {
        FlowHudState st{};
        {
            std::scoped_lock lock(_mutex);
            st = _state;
        }

        const auto& cfg = Config::GetSingleton();
        const ImVec2 disp = UI::GetDisplaySize();
        const float uiScale = std::clamp(cfg.uiScale, 0.80f, 1.80f);
        const float fontScale = std::clamp(cfg.fontScale, 0.50f, 2.20f);
        const float scale = std::max(uiScale, 1.0f + (fontScale - 1.0f) * 0.65f);

        if (!SMFBridge::IsInSmfRender()) {
            constexpr float kBaseFontRatio = 18.0f / 32.0f;
            ImGui::GetIO().FontGlobalScale = fontScale * kBaseFontRatio;
        }

        const float barWinW = std::min(disp.x * 0.55f, 356.0f * scale);
        const float barH    = 14.0f * scale;
        const float padX    = 36.0f;
        const float padY    = 40.0f;

        ImVec2 pos{};
        ImVec2 pivot{};
        switch (cfg.flowBarPosition) {
        case 1:  // Bottom-Left
            pos   = ImVec2(padX, disp.y - 110.0f);
            pivot = ImVec2(0.0f, 1.0f);
            break;
        case 2:  // Top-Left
            pos   = ImVec2(padX, padY);
            pivot = ImVec2(0.0f, 0.0f);
            break;
        case 3:  // Top-Center
            pos   = ImVec2(disp.x * 0.5f, padY);
            pivot = ImVec2(0.5f, 0.0f);
            break;
        default: // 0 = Bottom-Center (above Skyrim's Health/Stamina bars)
            pos   = ImVec2(disp.x * 0.5f, disp.y - 116.0f);
            pivot = ImVec2(0.5f, 1.0f);
            break;
        }

        const bool isOd = (st.overdriveActive != 0);
        const bool odReady = (!isOd && st.overdriveCooldown <= 0.05f && st.flow >= st.overdriveMinFlow);
        const float t = static_cast<float>(UI::GetTime());
        const float pulse = 0.5f + 0.5f * std::sin(t * (isOd ? 7.5f : 4.5f));

        ImVec4 accentCol{};
        ImVec4 fillColL{};
        ImVec4 fillColR{};
        if (isOd) {
            accentCol = ImVec4(1.00f, 0.82f + 0.14f * pulse, 0.24f, 1.00f);
            fillColL  = ImVec4(0.95f, 0.42f, 0.12f, 0.98f);
            fillColR  = ImVec4(1.00f, 0.88f, 0.28f, 1.00f);
        } else if (st.tier >= 3 || odReady) {
            accentCol = ImVec4(0.98f, 0.82f, 0.28f, 1.00f);
            fillColL  = ImVec4(0.88f, 0.56f, 0.12f, 0.96f);
            fillColR  = ImVec4(0.98f, 0.85f, 0.34f, 1.00f);
        } else if (st.tier == 2) {
            accentCol = ImVec4(0.96f, 0.62f, 0.18f, 1.00f);
            fillColL  = ImVec4(0.82f, 0.36f, 0.10f, 0.95f);
            fillColR  = ImVec4(0.96f, 0.68f, 0.22f, 0.98f);
        } else if (st.tier == 1) {
            accentCol = ImVec4(0.32f, 0.80f, 0.98f, 1.00f);
            fillColL  = ImVec4(0.14f, 0.48f, 0.78f, 0.95f);
            fillColR  = ImVec4(0.38f, 0.84f, 0.98f, 0.98f);
        } else {
            accentCol = ImVec4(0.68f, 0.78f, 0.88f, 0.95f);
            fillColL  = ImVec4(0.32f, 0.44f, 0.58f, 0.92f);
            fillColR  = ImVec4(0.56f, 0.70f, 0.84f, 0.95f);
        }

        const ImVec4 borderCol(
            accentCol.x,
            accentCol.y,
            accentCol.z,
            isOd ? (0.75f + 0.25f * pulse) : (odReady ? (0.60f + 0.35f * pulse) : 0.68f));

        UI::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
        UI::SetNextWindowSize(ImVec2(barWinW, 0.0f), ImGuiCond_Always);

        UI::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.035f, 0.045f, 0.070f, 0.86f));
        UI::PushStyleColor(ImGuiCol_Border, borderCol);
        UI::PushStyleVar(ImGuiStyleVar_WindowBorderSize, isOd ? 2.0f : 1.4f);
        UI::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
        UI::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f * scale, 8.0f * scale));

        constexpr ImGuiWindowFlags kHudFlags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoSavedSettings;

        if (UI::Begin("##ResonanceCombatFlowBar", nullptr, kHudFlags)) {
            if (SMFBridge::IsInSmfRender()) {
                UI::SetWindowFontScale(fontScale);
            }

            // Top Header Row: Tier/Overdrive label (left) + numeric readout (right)
            const std::string tierStr = TierLabel(st.tier, isOd);
            UI::TextColored(accentCol, "%s", tierStr.c_str());

            std::string rightTxt;
            if (isOd) {
                rightTxt = std::format("{:.1f}s  |  x{}", st.overdriveRemaining, st.comboCount);
            } else if (odReady) {
                rightTxt = std::format("{}  {:.0f}/100", Tr("flow.ready", "READY!"), st.flow);
            } else if (st.overdriveCooldown > 0.05f) {
                rightTxt = std::format("{:.0f}/100  (CD {:.0f}s)", st.flow, st.overdriveCooldown);
            } else {
                rightTxt = std::format("{:.0f}/100", st.flow);
            }
            const float rightW = UI::CalcTextSize(rightTxt.c_str()).x;
            UI::SameLine(std::max(120.0f * scale, UI::GetWindowContentRegionMax().x - rightW));
            UI::TextColored(isOd || odReady ? accentCol : ImVec4(0.92f, 0.90f, 0.86f, 1.0f), "%s", rightTxt.c_str());

            // Custom crisp gradient progress bar with Overdrive threshold tick
            const ImVec2 p0 = UI::GetCursorScreenPos();
            const float availW = UI::GetContentRegionAvail().x;
            const ImVec2 p1(p0.x + availW, p0.y + barH);
            auto* dl = UI::GetWindowDrawList();

            UI::DrawRectFilled(dl, p0, p1, IM_COL32(14, 18, 28, 235), 3.0f);

            const float ratio = isOd
                ? std::clamp(st.overdriveRemaining / std::max(1.0f, st.overdriveDuration), 0.0f, 1.0f)
                : std::clamp(st.flow / 100.0f, 0.0f, 1.0f);

            if (ratio > 0.005f) {
                const float fillW = std::max(3.0f, availW * ratio);
                const ImVec2 f1(p0.x + fillW, p1.y);
                UI::DrawRectFilledMultiColor(
                    dl, p0, f1,
                    UI::ColorConvertFloat4ToU32(fillColL),
                    UI::ColorConvertFloat4ToU32(fillColR),
                    UI::ColorConvertFloat4ToU32(fillColR),
                    UI::ColorConvertFloat4ToU32(fillColL));
                // Subtle top specular highlight
                UI::DrawRectFilled(
                    dl,
                    ImVec2(p0.x, p0.y),
                    ImVec2(f1.x, p0.y + barH * 0.35f),
                    IM_COL32(255, 255, 255, isOd ? 65 : 42));
            }

            // Threshold marker tick on the bar showing exact Overdrive unlock point (e.g. 85%)
            if (!isOd && st.overdriveMinFlow > 10.0f && st.overdriveMinFlow < 99.0f) {
                const float tx = p0.x + availW * (st.overdriveMinFlow / 100.0f);
                UI::DrawLine(dl, ImVec2(tx, p0.y - 1.0f), ImVec2(tx, p1.y + 1.0f), IM_COL32(255, 224, 120, 220), 1.8f);
            }

            UI::DrawRect(dl, p0, p1, UI::ColorConvertFloat4ToU32(borderCol), 3.0f, 0, 1.2f);
            UI::Dummy(ImVec2(availW, barH + 2.0f));

            // Compact footer line: Weapon Class & Combo streak
            const ImVec4 subCol(0.68f, 0.72f, 0.80f, 0.92f);
            const std::string styleLbl = WeaponClassShortLabel(st.weaponClass);
            UI::TextColored(subCol, "%s: %s", Tr("flow.style_label", "Style").c_str(), styleLbl.c_str());
            if (st.comboCount > 0 && !isOd) {
                const std::string comboTxt = std::format("{} x{}", Tr("flow.combo", "Combo"), st.comboCount);
                const float cw = UI::CalcTextSize(comboTxt.c_str()).x;
                UI::SameLine(std::max(100.0f * scale, UI::GetWindowContentRegionMax().x - cw));
                UI::TextColored(accentCol, "%s", comboTxt.c_str());
            }
        }
        UI::End();

        UI::PopStyleVar(3);
        UI::PopStyleColor(2);
    }
}

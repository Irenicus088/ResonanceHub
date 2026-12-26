// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#pragma once

namespace ResonanceHub
{
    // Exact binary POD IPC layout matching ShadowMask/src/ShadowMaskData.h ('SMUI' = 0x534D5549u)
    struct ShadowMaskHudPacket
    {
        float         suspicionPct{ 0.0f };
        std::uint8_t  isMasked{ 0 };
        std::uint8_t  disguiseFaction{ 0 };
        std::uint8_t  disguisePieces{ 0 };
        std::uint8_t  coverBlown{ 0 };
        std::uint8_t  secretGuildExposed{ 0 };
        std::uint8_t  alertMode{ 0 };
        std::uint8_t  hudEnabled{ 1 };
        std::uint8_t  raceBonusActive{ 0 };
        std::uint8_t  nightBonusActive{ 0 };
        std::uint8_t  pad0{ 0 };
        std::uint8_t  pad1{ 0 };
        std::uint8_t  pad2{ 0 };
        std::int32_t  currentHoldRealBounty{ 0 };
        std::int32_t  currentHoldMaskedBounty{ 0 };
        std::int32_t  totalMaskedBountyAllHolds{ 0 };
        char          maskItemName[64]{};
        char          observerName[64]{};
        char          currentHoldName[32]{};
    };

    class ShadowMaskHudOverlay
    {
    public:
        static ShadowMaskHudOverlay& GetSingleton() noexcept;

        // Registers SKSE message listener for live telemetry from ShadowMask.dll ('SMUI')
        void RegisterListener();
        void Reset();

        // Thread-safe render check (called on Render Thread in SMFBridge / PresentThunk)
        [[nodiscard]] bool ShouldRender() const;

        // Renders the sleek Obsidian & Shadow-Violet Suspicion / Identity HUD at Top-Center
        void RenderHudBar();

        // Thread-safe copy of latest live telemetry packet for HubUI::DrawShadowMaskTab()
        [[nodiscard]] bool CopyLatestPacket(ShadowMaskHudPacket& a_out) const;

    private:
        ShadowMaskHudOverlay() = default;

        static void OnShadowMaskMessage(SKSE::MessagingInterface::Message* a_msg);
        void        UpdateFromPayload(const ShadowMaskHudPacket& a_pkt);

        mutable std::mutex                    _mutex;
        ShadowMaskHudPacket                   _packet{};
        std::chrono::steady_clock::time_point _lastPacketTime{};
        bool                                  _hasPacket{ false };
        std::atomic<bool>                     _visible{ false };
        std::atomic<bool>                     _listenerRegistered{ false };
    };
}

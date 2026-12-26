// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#pragma once

namespace ResonanceHub
{
    // Exact binary POD IPC layout matching ArtisanServicesNG/src/ArtisanData.h ('ASUI' = 0x41535549u)
    struct ArtisanHudPacket
    {
        std::uint8_t  alertMode{ 0 };
        std::uint8_t  artisanRole{ 0 };
        std::uint8_t  hudEnabled{ 1 };
        std::uint8_t  inDialogue{ 0 };  // v1.1.0: 1 when currently talking to this Artisan in DialogueMenu
        std::int32_t  smithingSkill{ 0 };
        std::int32_t  enchantingSkill{ 0 };
        std::int32_t  pendingOrderCount{ 0 };
        std::int32_t  readyOrderCount{ 0 };
        char          artisanName[64]{};
        char          readyItemName[64]{};
    };

    class ArtisanHudOverlay
    {
    public:
        static ArtisanHudOverlay& GetSingleton() noexcept;

        void RegisterListener();
        void Reset();

        [[nodiscard]] bool ShouldRender() const;
        [[nodiscard]] bool IsInArtisanDialogue() const;
        void RenderHudBar();
        [[nodiscard]] bool CopyLatestPacket(ArtisanHudPacket& a_out) const;

    private:
        ArtisanHudOverlay() = default;

        static void OnArtisanMessage(SKSE::MessagingInterface::Message* a_msg);
        void        UpdateFromPayload(const ArtisanHudPacket& a_pkt);

        mutable std::mutex                    _mutex;
        ArtisanHudPacket                      _packet{};
        std::chrono::steady_clock::time_point _lastPacketTime{};
        bool                                  _hasPacket{ false };
        std::atomic<bool>                     _visible{ false };
        std::atomic<bool>                     _listenerRegistered{ false };
    };
}

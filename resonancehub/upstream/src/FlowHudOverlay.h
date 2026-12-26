#pragma once

namespace ResonanceHub
{
    struct FlowHudState
    {
        float         flow{ 0.0f };
        float         overdriveMinFlow{ 85.0f };
        float         overdriveRemaining{ 0.0f };
        float         overdriveDuration{ 8.0f };
        float         overdriveCooldown{ 0.0f };
        std::uint32_t comboCount{ 0 };
        std::uint8_t  tier{ 0 };
        std::uint8_t  overdriveActive{ 0 };
        std::uint8_t  weaponClass{ 0 };
        std::uint8_t  inCombat{ 0 };
    };

    class FlowHudOverlay
    {
    public:
        static FlowHudOverlay& GetSingleton() noexcept;

        // Registers SKSE message listener for live telemetry from CombatFlow.dll ('CFUI')
        void RegisterListener();
        void Reset();

        // Thread-safe render check (called on D3D11 Render Thread inside PresentThunk)
        [[nodiscard]] bool ShouldRender() const;

        // Renders the sleek Obsidian & Gold Skyrim Visual Flow Meter Bar
        void RenderHudBar();

    private:
        FlowHudOverlay() = default;

        static void OnCombatFlowMessage(SKSE::MessagingInterface::Message* a_msg);
        void        UpdateFromPayload(const FlowHudState& a_state);

        mutable std::mutex                    _mutex;
        FlowHudState                          _state{};
        std::chrono::steady_clock::time_point _lastPacketTime{};
        std::atomic<bool>                     _visible{ false };
        std::atomic<bool>                     _listenerRegistered{ false };
    };
}

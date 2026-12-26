#pragma once

namespace ResonanceHub
{
    struct TooltipLine
    {
        std::string label;
        std::string detail;
        ImVec4      color{ 0.94f, 0.92f, 0.87f, 1.0f };
    };

    struct TooltipSection
    {
        std::string              header;
        ImVec4                   headerColor{ 0.89f, 0.74f, 0.34f, 1.0f };
        std::vector<TooltipLine> lines;
    };

    struct FloatingItemTooltip
    {
        bool                        valid{ false };
        std::string                 itemName;
        std::string                 badgeText;
        ImVec4                      borderColor{ 0.83f, 0.69f, 0.22f, 0.85f };
        std::vector<TooltipSection> sections;
    };

    class ItemTooltipTracker final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
    {
    public:
        static ItemTooltipTracker& GetSingleton() noexcept;

        void Register();

        // Thread-safe request from InputEvent / MenuOpenCloseEvent:
        // Strictly queues at most ONE SKSE AddUITask so Scaleform GFxValue calls NEVER
        // run from BSInputDeviceManager or race with ContainerMenu/SkyUI/QuickLootIE!
        void RequestPollOnUIThread(bool a_refreshLedgers = false);

        // Thread-safe snapshot read from D3D11 Render Thread (PresentThunk)
        [[nodiscard]] bool                HasActiveTooltip() const noexcept { return _hasTooltip.load(std::memory_order_acquire); }
        [[nodiscard]] bool                IsItemMenuOpen() const noexcept { return _itemMenuOpen.load(std::memory_order_acquire); }
        [[nodiscard]] FloatingItemTooltip CopySnapshot() const;

        // Renders the sleek floating Skyrim info card (non-interactive, persistent while item is highlighted)
        void RenderFloatingCard();

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* a_event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

    private:
        ItemTooltipTracker() = default;

        // Runs strictly inside SKSE::TaskInterface::AddUITask (serialized on Skyrim's UI Scaleform thread)
        void PollSelectedItemUIThread();

        void ClearSnapshot();
        void BuildSnapshotForEntry(RE::InventoryEntryData* a_entry, std::string_view a_fallbackName);

        std::atomic<bool>          _registered{ false };
        std::atomic<bool>          _itemMenuOpen{ false };
        std::atomic<bool>          _hasTooltip{ false };
        std::atomic<bool>          _uiPollQueued{ false };
        std::atomic<std::uint64_t> _lastPollRequestMs{ 0 };

        // UI-thread deduplication cache so we only rebuild when the highlighted item changes
        RE::FormID    _lastFormID{ 0 };
        std::uint16_t _lastUniqueID{ 0 };
        std::string   _lastDisplayName;
        std::uint64_t _lastLedgerGen{ 0 };

        mutable std::mutex  _snapMutex;
        FloatingItemTooltip _snapshot{};
    };
}

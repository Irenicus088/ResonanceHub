#pragma once

#include "RenderBridge.h"

namespace ResonanceHub
{
    class OverlayRenderer
    {
    public:
        static OverlayRenderer& GetSingleton() noexcept;

        // Safe kDataLoaded entrypoint: registers Skyrim's native BSInputDeviceManager sink ONLY.
        // Zero D3D11 / DXGI / WndProc hooks run on the Main Menu!
        void RegisterInputSink();

        void SetOpen(bool a_open);
        void ToggleOpen();
        void EnsureOverlayReadyForTooltip();
        [[nodiscard]] bool IsOpen() const noexcept;
        // Render-thread rising-edge F6 / ESC / keybind-capture poll (guarantees close even when SMF or another mod blocks BSInputDeviceManager!)
        bool PollOpenHotkeysFromRenderThread();
        void SetNativeHotkeyEnabled(bool a_enabled) noexcept { _nativeHotkeyEnabled.store(a_enabled, std::memory_order_release); }
        [[nodiscard]] bool IsNativeHotkeyEnabled() const noexcept { return _nativeHotkeyEnabled.load(std::memory_order_acquire); }
        [[nodiscard]] OverlayRenderBridge::RenderDiagnostics GetRenderDiagnostics() const
        {
            return OverlayRenderBridge::Bridge::GetSingleton().GetDiagnostics();
        }

        // Called from our RE::BSTEventSink<RE::InputEvent*> on Skyrim's Main Thread
        void FeedMouseDelta(float a_dx, float a_dy);
        void FeedMouseButton(int a_button, bool a_down);
        void FeedMouseWheel(float a_delta);
        void FeedNavKey(ImGuiKey a_key, bool a_down);
        void FeedChar(unsigned int a_ch);

    private:
        OverlayRenderer() = default;

        bool EnsurePresentHookInstalled();
        void InitializeImGui(IDXGISwapChain* a_swapChain);
        void ApplyGameFocusLock(bool a_open);
        void FlushInputToImGui(float a_displayW, float a_displayH);

        static HRESULT __stdcall PresentThunk(IDXGISwapChain* a_this, UINT a_syncInterval, UINT a_flags);

        using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
        static inline std::atomic<PresentFn> _origPresent{ nullptr };

        ID3D11Device*        _device{ nullptr };
        ID3D11DeviceContext* _context{ nullptr };
        HWND                 _hwnd{ nullptr };

        std::atomic<bool> _inputSinkRegistered{ false };
        std::atomic<bool> _presentHookInstalled{ false };
        std::atomic<bool> _imguiReady{ false };
        std::atomic<bool> _open{ false };
        std::atomic<bool> _nativeHotkeyEnabled{ true };
        std::atomic<std::int64_t> _lastOpenMs{ 0 };
        std::atomic<std::int64_t> _lastCloseMs{ 0 };
        std::atomic<bool> _pollWasToggleDown{ true };
        std::atomic<bool> _pollWasEscDown{ true };
        std::atomic<bool> _pollCapturePrimed{ false };
        std::array<bool, 256> _pollWasKeyDown{};

        // Main-thread control/pause state restore
        bool          _wePausedGame{ false };
        bool          _weLockedControls{ false };
        std::uint32_t _lockedControlMask{ 0 };

        // Thread-safe input queue (Main Thread InputEvent sink -> Render Thread PresentThunk)
        struct PendingNavKey
        {
            ImGuiKey key;
            bool     down;
        };

        std::mutex                 _inputMutex;
        float                      _pendingDeltaX{ 0.0f };
        float                      _pendingDeltaY{ 0.0f };
        float                      _pendingWheel{ 0.0f };
        std::array<bool, 3>        _dinputButtons{ false, false, false };
        std::vector<PendingNavKey> _pendingKeys;
        std::vector<unsigned int>  _pendingChars;
        bool                       _resetCursorNextFrame{ false };

        // Render-thread cursor & timing state
        float                                 _cursorX{ 640.0f };
        float                                 _cursorY{ 360.0f };
        POINT                                 _lastWinCursor{ -1, -1 };
        std::array<bool, 3>                   _lastImGuiButtons{ false, false, false };
        std::chrono::steady_clock::time_point _lastFrameTime{};
        bool                                  _hasLastFrameTime{ false };
    };
}

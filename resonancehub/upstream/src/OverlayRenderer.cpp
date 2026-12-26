#include "OverlayRenderer.h"
#include "Config.h"
#include "ArtisanHudOverlay.h"
#include "FlowHudOverlay.h"
#include "HubUI.h"
#include "ItemTooltipTracker.h"
#include "ShadowMaskHudOverlay.h"
#include "SMFBridge.h"
#include "SuiteController.h"

namespace ResonanceHub
{
    namespace
    {
        std::int64_t NowMonotonicMs() noexcept
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        HWND ResolveSkyrimHwnd(HWND a_cached) noexcept
        {
            if (a_cached && IsWindow(a_cached)) return a_cached;
            if (auto* rw = RE::BSGraphics::Renderer::GetCurrentRenderWindow(); rw && rw->hWnd) {
                return reinterpret_cast<HWND>(rw->hWnd);
            }
            if (auto* rd = RE::BSGraphics::Renderer::GetRendererDataSingleton(); rd && rd->renderWindows[0].hWnd) {
                return reinterpret_cast<HWND>(rd->renderWindows[0].hWnd);
            }
            return nullptr;
        }

        bool IsBlockingSystemMenuOpen()
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui) return true;
            return ui->IsMenuOpen(RE::MainMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::FaderMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MistMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::Console::MENU_NAME);
        }

        bool IsModifierScanCode(std::uint32_t a_sc) noexcept
        {
            // LShift(0x2A), RShift(0x36), LCtrl(0x1D), RCtrl(0x9D), LAlt(0x38), RAlt(0xB8), LWin(0xDB), RWin(0xDC)
            return a_sc == 0x2Au || a_sc == 0x36u || a_sc == 0x1Du || a_sc == 0x9Du ||
                   a_sc == 0x38u || a_sc == 0xB8u || a_sc == 0xDBu || a_sc == 0xDCu;
        }

        ImGuiKey ScanCodeToNavKey(std::uint32_t a_sc) noexcept
        {
            switch (a_sc) {
            case 0x0Eu: return ImGuiKey_Backspace;
            case 0x0Fu: return ImGuiKey_Tab;
            case 0xC8u: return ImGuiKey_UpArrow;
            case 0xD0u: return ImGuiKey_DownArrow;
            case 0xCBu: return ImGuiKey_LeftArrow;
            case 0xCDu: return ImGuiKey_RightArrow;
            case 0xC7u: return ImGuiKey_Home;
            case 0xCFu: return ImGuiKey_End;
            case 0xD3u: return ImGuiKey_Delete;
            case 0x1Cu: return ImGuiKey_Enter;
            case 0x39u: return ImGuiKey_Space;
            default:    return ImGuiKey_None;
            }
        }

        unsigned int ScanCodeToPrintableChar(std::uint32_t a_sc) noexcept
        {
            const bool shift = ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0);
            const UINT vk = MapVirtualKeyW(a_sc & 0x7Fu, MAPVK_VSC_TO_VK);
            if (vk >= 'A' && vk <= 'Z') {
                return shift ? static_cast<unsigned int>(vk) : static_cast<unsigned int>(vk + ('a' - 'A'));
            }
            if (vk >= '0' && vk <= '9') {
                return static_cast<unsigned int>(vk);
            }
            switch (a_sc) {
            case 0x39u: return ' ';
            case 0x0Cu: return shift ? '_' : '-';
            case 0x34u: return '.';
            default:    return 0;
            }
        }

        class HubInputSink final : public RE::BSTEventSink<RE::InputEvent*>
        {
        public:
            static HubInputSink* GetSingleton() noexcept
            {
                static HubInputSink instance;
                return &instance;
            }

            RE::BSEventNotifyControl ProcessEvent(
                RE::InputEvent* const* a_events,
                RE::BSTEventSource<RE::InputEvent*>*) override
            {
                if (!a_events) return RE::BSEventNotifyControl::kContinue;

                auto& renderer = OverlayRenderer::GetSingleton();
                auto& ui = HubUI::GetSingleton();
                const bool isOpen = renderer.IsOpen();
                const bool smfPopupMode = SMFBridge::IsPopupAvailable();
                const std::uint32_t toggleScan = Config::VirtualKeyToDXScanCode(Config::GetSingleton().toggleKeyVK);

                // Queue a throttled UI-thread Scaleform poll (NEVER touch Scaleform directly inside InputEvent!)
                if (!isOpen && ItemTooltipTracker::GetSingleton().IsItemMenuOpen()) {
                    ItemTooltipTracker::GetSingleton().RequestPollOnUIThread(false);
                }

                for (auto* ev = *a_events; ev; ev = ev->next) {
                    const auto evType = ev->GetEventType();
                    const auto dev = ev->GetDevice();

                    if (evType == RE::INPUT_EVENT_TYPE::kMouseMove) {
                        if (isOpen && !smfPopupMode) {
                            if (auto* mm = ev->AsMouseMoveEvent()) {
                                if (mm->mouseInputX != 0 || mm->mouseInputY != 0) {
                                    renderer.FeedMouseDelta(
                                        static_cast<float>(mm->mouseInputX),
                                        static_cast<float>(mm->mouseInputY));
                                }
                            }
                        }
                        continue;
                    }

                    if (evType != RE::INPUT_EVENT_TYPE::kButton) continue;
                    auto* btn = ev->AsButtonEvent();
                    if (!btn) continue;

                    const std::uint32_t code = btn->GetIDCode();

                    if (dev == RE::INPUT_DEVICE::kMouse && isOpen && !smfPopupMode) {
                        using MKey = RE::BSWin32MouseDevice::Key;
                        if (code == MKey::kLeftButton) {
                            renderer.FeedMouseButton(0, btn->IsPressed());
                        } else if (code == MKey::kRightButton) {
                            renderer.FeedMouseButton(1, btn->IsPressed());
                        } else if (code == MKey::kMiddleButton) {
                            renderer.FeedMouseButton(2, btn->IsPressed());
                        } else if (code == MKey::kWheelUp && btn->IsDown()) {
                            renderer.FeedMouseWheel(1.0f);
                        } else if (code == MKey::kWheelDown && btn->IsDown()) {
                            renderer.FeedMouseWheel(-1.0f);
                        }
                        continue;
                    }

                    if (dev == RE::INPUT_DEVICE::kKeyboard) {
                        if (ui.IsCapturingKeybind() && btn->IsDown()) {
                            if (code == 0x01u) {  // ESC
                                ui.CancelKeybindCapture();
                            } else if (!IsModifierScanCode(code)) {
                                if (const auto vk = Config::DXScanCodeToVirtualKey(code); vk != 0) {
                                    ui.FinishKeybindCapture(vk);
                                }
                            }
                            continue;
                        }

                        if (btn->IsDown() && code == toggleScan && toggleScan != 0 && renderer.IsNativeHotkeyEnabled()) {
                            if (isOpen) {
                                renderer.SetOpen(false);
                            } else if (!IsBlockingSystemMenuOpen()) {
                                renderer.SetOpen(true);
                            }
                            continue;
                        }

                        if (isOpen && btn->IsDown() && code == 0x01u) {  // ESC closes Hub
                            renderer.SetOpen(false);
                            continue;
                        }

                        if (isOpen && !smfPopupMode) {
                            if (const auto navKey = ScanCodeToNavKey(code); navKey != ImGuiKey_None) {
                                if (btn->IsDown()) {
                                    renderer.FeedNavKey(navKey, true);
                                } else if (btn->IsUp()) {
                                    renderer.FeedNavKey(navKey, false);
                                }
                            }
                            if (btn->IsDown()) {
                                if (const auto ch = ScanCodeToPrintableChar(code); ch != 0) {
                                    renderer.FeedChar(ch);
                                }
                            }
                        }
                    }
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };

        struct ScopeFlag
        {
            bool& flag;
            explicit ScopeFlag(bool& a_flag) noexcept : flag(a_flag) { flag = true; }
            ~ScopeFlag() noexcept { flag = false; }
        };
    }

    OverlayRenderer& OverlayRenderer::GetSingleton() noexcept
    {
        static OverlayRenderer instance;
        return instance;
    }

    void OverlayRenderer::RegisterInputSink()
    {
        if (_inputSinkRegistered.exchange(true)) return;
        if (REL::Module::IsVR()) {
            SKSE::log::warn("ResonanceHub: Skyrim VR detected; flat D3D11 overlay skipped.");
            return;
        }
        if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
            input->AddEventSink(HubInputSink::GetSingleton());
            SKSE::log::info("ResonanceHub v1.1.0: Registered native BSInputDeviceManager sink (Hotkey={}, deferred D3D11 hook).",
                Config::VirtualKeyToLabel(Config::GetSingleton().toggleKeyVK));
        } else {
            _inputSinkRegistered.store(false);
            SKSE::log::error("ResonanceHub: BSInputDeviceManager unavailable at kDataLoaded.");
        }
    }

    bool OverlayRenderer::EnsurePresentHookInstalled()
    {
        if (_presentHookInstalled.load(std::memory_order_acquire)) {
            return true;
        }
        if (REL::Module::IsVR()) {
            return false;
        }

        RE::BSGraphics::RendererWindow* rw = RE::BSGraphics::Renderer::GetCurrentRenderWindow();
        if (!rw || !rw->swapChain) {
            if (auto* rd = RE::BSGraphics::Renderer::GetRendererDataSingleton()) {
                rw = &rd->renderWindows[0];
            }
        }
        if (!rw || !rw->swapChain || !rw->hWnd) {
            SKSE::log::error("ResonanceHub: Failed to locate Skyrim D3D11 SwapChain or HWND.");
            return false;
        }

        _hwnd = reinterpret_cast<HWND>(rw->hWnd);
        auto* swapChain = reinterpret_cast<IDXGISwapChain*>(rw->swapChain);
        auto** vtbl = *reinterpret_cast<void***>(swapChain);
        if (!vtbl || !vtbl[8]) {
            SKSE::log::error("ResonanceHub: SwapChain vtable invalid.");
            return false;
        }

        if (!_presentHookInstalled.exchange(true)) {
            if (vtbl[8] != reinterpret_cast<void*>(&PresentThunk)) {
                _origPresent.store(reinterpret_cast<PresentFn>(vtbl[8]), std::memory_order_release);
                REL::safe_write(reinterpret_cast<std::uintptr_t>(&vtbl[8]), reinterpret_cast<std::uintptr_t>(&PresentThunk));
                SKSE::log::info("ResonanceHub v1.1.0: Deferred SwapChain::Present hook installed cleanly (zero WndProc/ResizeBuffers hooks).");
            }
        }
        return true;
    }

    void OverlayRenderer::InitializeImGui(IDXGISwapChain* a_swapChain)
    {
        if (_imguiReady.load(std::memory_order_acquire) || !a_swapChain) return;

        if (FAILED(a_swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&_device))) || !_device) {
            _device = reinterpret_cast<ID3D11Device*>(RE::BSGraphics::Renderer::GetDevice());
            if (_device) {
                _device->AddRef();
            }
        }
        if (!_device) return;
        _device->GetImmediateContext(&_context);
        if (!_context) return;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        auto& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
        io.IniFilename = nullptr;

        HubUI::GetSingleton().InitThemeAndFonts();
        ImGui_ImplDX11_Init(_device, _context);

        _imguiReady.store(true, std::memory_order_release);
        SKSE::log::info("ResonanceHub v2.1.0: Dear ImGui DX11 backend initialized lazily (TRP + HDR + FrameGen RenderBridge ready).");
    }

    void OverlayRenderer::ApplyGameFocusLock(bool a_open)
    {
        const bool pauseWanted = Config::GetSingleton().pauseGameWhenOpen;
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this, a_open, pauseWanted]() {
                if (!a_open) {
                    if (auto* main = RE::Main::GetSingleton()) {
                        auto& rt = main->GetRuntimeData();
                        if (_wePausedGame) {
                            rt.freezeTime = false;
                            _wePausedGame = false;
                        }
                    }
                }
                if (auto* cm = RE::ControlMap::GetSingleton()) {
                    using UE = RE::UserEvents::USER_EVENT_FLAG;
                    if (a_open && !_weLockedControls) {
                        std::uint32_t curEnabled = 0;
                        std::uint32_t curStored = 0;
                        cm->GetControlsState(curEnabled, curStored);
                        constexpr std::uint32_t kLockMask =
                            static_cast<std::uint32_t>(UE::kMovement)  |
                            static_cast<std::uint32_t>(UE::kLooking)   |
                            static_cast<std::uint32_t>(UE::kActivate)  |
                            static_cast<std::uint32_t>(UE::kMenu)      |
                            static_cast<std::uint32_t>(UE::kPOVSwitch) |
                            static_cast<std::uint32_t>(UE::kFighting)  |
                            static_cast<std::uint32_t>(UE::kSneaking)  |
                            static_cast<std::uint32_t>(UE::kMainFour)  |
                            static_cast<std::uint32_t>(UE::kWheelZoom) |
                            static_cast<std::uint32_t>(UE::kJumping)   |
                            static_cast<std::uint32_t>(UE::kVATS);
                        _lockedControlMask = kLockMask & curEnabled;
                        if (_lockedControlMask != 0) {
                            cm->ToggleControls(static_cast<UE>(_lockedControlMask), false, false);
                        }
                        _weLockedControls = true;
                    } else if (!a_open && _weLockedControls) {
                        // CRITICAL: Use ToggleControls(..., true, false) — NOT SetControlsState!
                        // SetControlsState mutates enabledControls silently without sending UserEventEnabledEvent,
                        // leaving HUDMenu's crosshair and activate ("Open / Take") prompt permanently hidden.
                        if (_lockedControlMask != 0) {
                            cm->ToggleControls(static_cast<UE>(_lockedControlMask), true, false);
                            _lockedControlMask = 0;
                        }
                        _weLockedControls = false;
                    }
                }
                if (a_open && pauseWanted) {
                    if (auto* main = RE::Main::GetSingleton()) {
                        auto& rt = main->GetRuntimeData();
                        if (!rt.freezeTime) {
                            rt.freezeTime = true;
                            _wePausedGame = true;
                        }
                    }
                }
            });
        }
    }

    bool OverlayRenderer::IsOpen() const noexcept
    {
        if (SMFBridge::IsPopupAvailable()) {
            return SMFBridge::IsPopupOpen();
        }
        return _open.load(std::memory_order_acquire);
    }

    void OverlayRenderer::EnsureOverlayReadyForTooltip()
    {
        // When SKSE Menu Framework owns HUD rendering (PureDark DLSS/FrameGen/HDR/TRP/VR safe),
        // never install a D3D11 SwapChain::Present hook!
        if (SMFBridge::IsHudRegistered()) {
            return;
        }
        (void)EnsurePresentHookInstalled();
    }

    void OverlayRenderer::SetOpen(bool a_open)
    {
        const std::int64_t nowMs = NowMonotonicMs();
        if (a_open) {
            // Prevent same-keypress bounce-reopen if SMF AddInputEvent or render-loop poll just closed the window!
            const std::int64_t lastClose = _lastCloseMs.load(std::memory_order_acquire);
            if (lastClose > 0 && (nowMs - lastClose) < 220) {
                return;
            }
        } else {
            // Prevent same-keypress bounce-close right after opening!
            const std::int64_t lastOpen = _lastOpenMs.load(std::memory_order_acquire);
            if (lastOpen > 0 && (nowMs - lastOpen) < 120) {
                return;
            }
        }

        // Route F6 / custom hotkey directly through SKSE Menu Framework's native AddWindow when installed!
        // Zero D3D11 SwapChain::Present hook -> 100% PureDark DLSS + FrameGen + ENB + ReShade + HDR safe.
        if (SMFBridge::IsPopupAvailable()) {
            const bool prev = SMFBridge::IsPopupOpen();
            if (prev == a_open) return;
            if (a_open) {
                _lastOpenMs.store(nowMs, std::memory_order_release);
                _pollWasToggleDown.store(true, std::memory_order_release);
                _pollWasEscDown.store((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0, std::memory_order_release);
                _pollCapturePrimed.store(false, std::memory_order_release);
            } else {
                _lastCloseMs.store(nowMs, std::memory_order_release);
            }
            SMFBridge::SetPopupOpen(a_open);
            _open.store(a_open, std::memory_order_release);
            if (a_open) {
                if (ArtisanHudOverlay::GetSingleton().IsInArtisanDialogue()) {
                    HubUI::GetSingleton().FocusArtisanServicesTab();
                }
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([]() {
                        SuiteController::GetSingleton().RefreshAll();
                    });
                }
            } else {
                HubUI::GetSingleton().CancelKeybindCapture();
            }
            return;
        }

        if (a_open && !EnsurePresentHookInstalled()) {
            return;
        }

        const bool prev = _open.exchange(a_open, std::memory_order_acq_rel);
        if (prev == a_open) return;

        if (a_open) {
            _lastOpenMs.store(nowMs, std::memory_order_release);
            _pollWasToggleDown.store(true, std::memory_order_release);
            _pollWasEscDown.store((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0, std::memory_order_release);
            _pollCapturePrimed.store(false, std::memory_order_release);
        } else {
            _lastCloseMs.store(nowMs, std::memory_order_release);
        }

        {
            std::scoped_lock lock(_inputMutex);
            _pendingDeltaX = 0.0f;
            _pendingDeltaY = 0.0f;
            _pendingWheel = 0.0f;
            _dinputButtons = { false, false, false };
            _pendingKeys.clear();
            _pendingChars.clear();
            if (a_open) {
                _resetCursorNextFrame = true;
            }
        }

        if (a_open) {
            if (ArtisanHudOverlay::GetSingleton().IsInArtisanDialogue()) {
                HubUI::GetSingleton().FocusArtisanServicesTab();
            }
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([]() {
                    SuiteController::GetSingleton().RefreshAll();
                });
            }
        } else {
            HubUI::GetSingleton().CancelKeybindCapture();
        }
        ApplyGameFocusLock(a_open);
    }

    void OverlayRenderer::ToggleOpen()
    {
        SetOpen(!IsOpen());
    }

    bool OverlayRenderer::PollOpenHotkeysFromRenderThread()
    {
        if (!IsOpen()) {
            return false;
        }

        const HWND skyrimHwnd = ResolveSkyrimHwnd(_hwnd);
        if (skyrimHwnd && GetForegroundWindow() != skyrimHwnd) {
            _pollWasToggleDown.store(true, std::memory_order_release);
            _pollWasEscDown.store(true, std::memory_order_release);
            return false;
        }

        auto& ui = HubUI::GetSingleton();
        const int toggleVk = static_cast<int>(Config::GetSingleton().toggleKeyVK);
        const bool toggleDown = (toggleVk >= 0x08 && toggleVk <= 0xFE) && ((GetAsyncKeyState(toggleVk) & 0x8000) != 0);
        const bool escDown = ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0);

        if (ui.IsCapturingKeybind()) {
            static constexpr std::array<int, 25> kBindableVks = {
                VK_ESCAPE,
                VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12,
                VK_HOME, VK_END, VK_INSERT, VK_DELETE, VK_PRIOR, VK_NEXT, VK_OEM_3,
                VK_TAB, VK_BACK, VK_OEM_MINUS, VK_OEM_PLUS, VK_PAUSE
            };
            if (!_pollCapturePrimed.exchange(true, std::memory_order_acq_rel)) {
                for (int vk = 0x08; vk <= 0xFE; ++vk) {
                    _pollWasKeyDown[static_cast<std::size_t>(vk)] = ((GetAsyncKeyState(vk) & 0x8000) != 0);
                }
                _pollWasToggleDown.store(toggleDown, std::memory_order_release);
                _pollWasEscDown.store(escDown, std::memory_order_release);
                return false;
            }
            for (int vk : kBindableVks) {
                const bool down = ((GetAsyncKeyState(vk) & 0x8000) != 0);
                const bool was  = _pollWasKeyDown[static_cast<std::size_t>(vk)];
                _pollWasKeyDown[static_cast<std::size_t>(vk)] = down;
                if (down && !was) {
                    if (vk == VK_ESCAPE) {
                        ui.CancelKeybindCapture();
                    } else {
                        ui.FinishKeybindCapture(static_cast<std::uint32_t>(vk));
                    }
                    _pollCapturePrimed.store(false, std::memory_order_release);
                    _pollWasToggleDown.store(true, std::memory_order_release);
                    _pollWasEscDown.store(true, std::memory_order_release);
                    return false;
                }
            }
            for (int vk = '0'; vk <= 'Z'; ++vk) {
                if (vk > '9' && vk < 'A') continue;
                const bool down = ((GetAsyncKeyState(vk) & 0x8000) != 0);
                const bool was  = _pollWasKeyDown[static_cast<std::size_t>(vk)];
                _pollWasKeyDown[static_cast<std::size_t>(vk)] = down;
                if (down && !was) {
                    ui.FinishKeybindCapture(static_cast<std::uint32_t>(vk));
                    _pollCapturePrimed.store(false, std::memory_order_release);
                    _pollWasToggleDown.store(true, std::memory_order_release);
                    _pollWasEscDown.store(true, std::memory_order_release);
                    return false;
                }
            }
            _pollWasToggleDown.store(toggleDown, std::memory_order_release);
            _pollWasEscDown.store(escDown, std::memory_order_release);
            return false;
        }
        _pollCapturePrimed.store(false, std::memory_order_release);

        const bool wasToggleDown = _pollWasToggleDown.exchange(toggleDown, std::memory_order_acq_rel);
        const bool wasEscDown    = _pollWasEscDown.exchange(escDown, std::memory_order_acq_rel);

        const std::int64_t nowMs = NowMonotonicMs();
        const std::int64_t openedAt = _lastOpenMs.load(std::memory_order_acquire);
        if (openedAt > 0 && (nowMs - openedAt) < 160) {
            return false;
        }

        if ((toggleDown && !wasToggleDown && IsNativeHotkeyEnabled()) || (escDown && !wasEscDown)) {
            SetOpen(false);
            return true;
        }
        return false;
    }

    void OverlayRenderer::FeedMouseDelta(float a_dx, float a_dy)
    {
        std::scoped_lock lock(_inputMutex);
        _pendingDeltaX += a_dx;
        _pendingDeltaY += a_dy;
    }

    void OverlayRenderer::FeedMouseButton(int a_button, bool a_down)
    {
        if (a_button < 0 || a_button >= 3) return;
        std::scoped_lock lock(_inputMutex);
        _dinputButtons[static_cast<std::size_t>(a_button)] = a_down;
    }

    void OverlayRenderer::FeedMouseWheel(float a_delta)
    {
        std::scoped_lock lock(_inputMutex);
        _pendingWheel += a_delta;
    }

    void OverlayRenderer::FeedNavKey(ImGuiKey a_key, bool a_down)
    {
        std::scoped_lock lock(_inputMutex);
        _pendingKeys.push_back({ a_key, a_down });
    }

    void OverlayRenderer::FeedChar(unsigned int a_ch)
    {
        if (a_ch == 0) return;
        std::scoped_lock lock(_inputMutex);
        if (_pendingChars.size() < 64) {
            _pendingChars.push_back(a_ch);
        }
    }

    void OverlayRenderer::FlushInputToImGui(float a_displayW, float a_displayH)
    {
        auto& io = ImGui::GetIO();

        // Exact wall-clock delta time
        const auto now = std::chrono::steady_clock::now();
        if (_hasLastFrameTime) {
            const float dt = std::chrono::duration<float>(now - _lastFrameTime).count();
            io.DeltaTime = std::clamp(dt, 0.0005f, 0.1f);
        } else {
            io.DeltaTime = 1.0f / 60.0f;
            _hasLastFrameTime = true;
        }
        _lastFrameTime = now;

        io.DisplaySize = ImVec2(a_displayW, a_displayH);
        io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
        io.MouseDrawCursor = true;

        float dx = 0.0f;
        float dy = 0.0f;
        float wheel = 0.0f;
        std::array<bool, 3> diBtns{};
        std::vector<PendingNavKey> navKeys;
        std::vector<unsigned int> typedChars;
        bool resetCursor = false;

        {
            std::scoped_lock lock(_inputMutex);
            dx = _pendingDeltaX;
            dy = _pendingDeltaY;
            wheel = _pendingWheel;
            diBtns = _dinputButtons;
            navKeys.swap(_pendingKeys);
            typedChars.swap(_pendingChars);
            resetCursor = _resetCursorNextFrame;
            _pendingDeltaX = 0.0f;
            _pendingDeltaY = 0.0f;
            _pendingWheel = 0.0f;
            _resetCursorNextFrame = false;
        }

        const bool isForeground = (_hwnd != nullptr) && (GetForegroundWindow() == _hwnd);

        if (resetCursor) {
            _cursorX = a_displayW * 0.5f;
            _cursorY = a_displayH * 0.5f;
            _lastImGuiButtons = { false, false, false };
            for (int i = 0; i < 3; ++i) {
                io.AddMouseButtonEvent(i, false);
            }
            if (isForeground) {
                GetCursorPos(&_lastWinCursor);
            } else {
                _lastWinCursor = { -1, -1 };
            }
        }

        if (dx != 0.0f || dy != 0.0f) {
            // Primary path: DirectInput deltas from Skyrim's BSInputDeviceManager (works in Fullscreen, Borderless, 4K, Upscalers)
            _cursorX = std::clamp(_cursorX + dx, 0.0f, std::max(1.0f, a_displayW - 1.0f));
            _cursorY = std::clamp(_cursorY + dy, 0.0f, std::max(1.0f, a_displayH - 1.0f));
            if (isForeground) {
                GetCursorPos(&_lastWinCursor);
            }
        } else if (isForeground) {
            // Fallback path: OS cursor tracking for Gamepad-enabled mode or free windowed/borderless mouse
            POINT cur{};
            if (GetCursorPos(&cur)) {
                const bool moved = (_lastWinCursor.x >= 0) &&
                    (std::abs(cur.x - _lastWinCursor.x) >= 2 || std::abs(cur.y - _lastWinCursor.y) >= 2);
                if (moved) {
                    _lastWinCursor = cur;
                    POINT clientPt = cur;
                    RECT rc{};
                    if (ScreenToClient(_hwnd, &clientPt) && GetClientRect(_hwnd, &rc)) {
                        const float rcW = static_cast<float>(std::max<LONG>(1, rc.right - rc.left));
                        const float rcH = static_cast<float>(std::max<LONG>(1, rc.bottom - rc.top));
                        _cursorX = std::clamp(static_cast<float>(clientPt.x) * (a_displayW / rcW), 0.0f, std::max(1.0f, a_displayW - 1.0f));
                        _cursorY = std::clamp(static_cast<float>(clientPt.y) * (a_displayH / rcH), 0.0f, std::max(1.0f, a_displayH - 1.0f));
                    }
                }
            }
        }

        io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
        io.AddMousePosEvent(_cursorX, _cursorY);

        static constexpr std::array<int, 3> kWinVks = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON };
        for (int i = 0; i < 3; ++i) {
            const bool winDown = isForeground && ((GetAsyncKeyState(kWinVks[static_cast<std::size_t>(i)]) & 0x8000) != 0);
            const bool downNow = isForeground && (diBtns[static_cast<std::size_t>(i)] || winDown);
            if (downNow != _lastImGuiButtons[static_cast<std::size_t>(i)]) {
                io.AddMouseButtonEvent(i, downNow);
                _lastImGuiButtons[static_cast<std::size_t>(i)] = downNow;
            }
        }

        if (wheel != 0.0f) {
            io.AddMouseWheelEvent(0.0f, wheel);
        }

        for (const auto& nk : navKeys) {
            io.AddKeyEvent(nk.key, nk.down);
        }
        for (const auto ch : typedChars) {
            io.AddInputCharacter(ch);
        }
    }

    HRESULT __stdcall OverlayRenderer::PresentThunk(IDXGISwapChain* a_this, UINT a_syncInterval, UINT a_flags)
    {
        auto* orig = _origPresent.load(std::memory_order_acquire);
        if (!orig) {
            return S_OK;
        }

        thread_local bool g_inPresent = false;
        auto& self = GetSingleton();

        const bool hubOpen = self._open.load(std::memory_order_acquire);
        if (hubOpen && self.PollOpenHotkeysFromRenderThread()) {
            return orig(a_this, a_syncInterval, a_flags);
        }
        const bool showTooltip = !hubOpen && ItemTooltipTracker::GetSingleton().HasActiveTooltip();
        const bool showFlowBar = !hubOpen && !showTooltip && FlowHudOverlay::GetSingleton().ShouldRender();
        const bool showShadowHud = !hubOpen && !showTooltip && ShadowMaskHudOverlay::GetSingleton().ShouldRender();
        const bool showArtisanHud = !hubOpen && !showTooltip && ArtisanHudOverlay::GetSingleton().ShouldRender();

        // Zero overhead & zero D3D11 interaction during normal idle gameplay or DXGI wrapper re-entry (ENB/ReShade/DLSS)
        if (g_inPresent || (!hubOpen && !showTooltip && !showFlowBar && !showShadowHud && !showArtisanHud)) {
            return orig(a_this, a_syncInterval, a_flags);
        }

        ScopeFlag guard(g_inPresent);

        if (!self._imguiReady.load(std::memory_order_acquire)) {
            self.InitializeImGui(a_this);
        }

        if (self._imguiReady.load(std::memory_order_acquire) && self._device && self._context && a_this) {
            const auto targetMode = OverlayRenderBridge::ParseTargetMode(Config::GetSingleton().renderTargetMode);
            OverlayRenderBridge::Bridge::GetSingleton().RenderFrame(
                self._device,
                self._context,
                a_this,
                targetMode,
                [&](float a_dispW, float a_dispH) {
                    if (hubOpen) {
                        self.FlushInputToImGui(a_dispW, a_dispH);
                    } else {
                        auto& io = ImGui::GetIO();
                        io.DisplaySize = ImVec2(a_dispW, a_dispH);
                        io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
                        io.DeltaTime = 1.0f / 60.0f;
                        io.MouseDrawCursor = false;
                    }

                    ImGui_ImplDX11_NewFrame();
                    ImGui::NewFrame();

                    if (hubOpen) {
                        HubUI::GetSingleton().Render();
                    } else if (showTooltip) {
                        ItemTooltipTracker::GetSingleton().RenderFloatingCard();
                    } else {
                        if (showFlowBar) {
                            FlowHudOverlay::GetSingleton().RenderHudBar();
                        }
                        if (showShadowHud) {
                            ShadowMaskHudOverlay::GetSingleton().RenderHudBar();
                        }
                        if (showArtisanHud) {
                            ArtisanHudOverlay::GetSingleton().RenderHudBar();
                        }
                    }

                    ImGui::Render();
                },
                []() {
                    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
                });
        }

        return orig(a_this, a_syncInterval, a_flags);
    }
}

#pragma once

#include <SKSE/Impl/PCH.h>
#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include <SKSE/SKSE.h>

#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <imgui.h>
#include <imgui_impl_dx11.h>

#include <nlohmann/json.hpp>
#include <spdlog/sinks/basic_file_sink.h>

using namespace std::literals;

namespace ResonanceHub
{
    inline constexpr std::uint32_t kSerializationUniqueID = 'RHUB';
    inline constexpr std::uint32_t kHubMsgExecuteAction   = 0x52480001u;
    inline constexpr std::uint32_t kHubMsgSetHotkeysMuted = 0x52480002u;
    inline constexpr std::uint32_t kHubMsgRegisterMod     = 0x52480010u;
    inline constexpr std::uint32_t kHubMsgDiscoverMods    = 0x52480011u;

    inline void Notify(std::string_view a_msg, const char* a_sound = nullptr)
    {
        std::string copy(a_msg);
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([text = std::move(copy), snd = a_sound ? std::string(a_sound) : std::string()]() {
                RE::SendHUDMessage::ShowHUDMessage(text.c_str(), snd.empty() ? nullptr : snd.c_str(), true);
            });
        }
    }
}

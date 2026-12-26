#include "RisaIntegration.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"

#include <Windows.h>
#include "RisaMenuIntegrationAPI.h"

namespace ResonanceHub::RisaIntegration
{
    void Register()
    {
        const auto module = GetModuleHandleW(L"RisaAllInOneMenu.dll");
        if (!module) return;

        const auto getApi = reinterpret_cast<RisaMenuIntegrationAPI::GetInterfaceFn>(
            GetProcAddress(module, "RisaAllInOneMenu_GetIntegrationAPI"));
        if (!getApi) return;

        const auto* api = getApi(RisaMenuIntegrationAPI::kInterfaceVersion);
        if (!api || !api->RegisterMenu) return;

        const auto name = Tr("risa.open_hub", "Resonance Hub (All Suite Mods)");
        const auto key  = Config::VirtualKeyToLabel(Config::GetSingleton().toggleKeyVK);

        RisaMenuIntegrationAPI::MenuRegistrationV1 reg;
        reg.menuId            = "SkyrimSECombatSuite.ResonanceHub.Main";
        reg.displayName       = name.c_str();
        reg.iconCodepoint     = 0xF14E;  // fa-compass
        reg.nativeHotkeyLabel = key.c_str();
        reg.OpenMenu = [](void*) -> bool {
            OverlayRenderer::GetSingleton().SetOpen(true);
            return true;
        };
        reg.CloseMenu = [](void*) {
            OverlayRenderer::GetSingleton().SetOpen(false);
        };
        reg.IsMenuOpen = [](void*) -> bool {
            return OverlayRenderer::GetSingleton().IsOpen();
        };
        reg.SetHotkeyEnabled = [](void*, bool a_enabled) {
            OverlayRenderer::GetSingleton().SetNativeHotkeyEnabled(a_enabled);
        };

        const auto res = api->RegisterMenu(&reg);
        if (res == RisaMenuIntegrationAPI::Registration_Success) {
            SKSE::log::info("ResonanceHub: Registered master Menu with Risa's All In One Menu.");
        }
    }
}

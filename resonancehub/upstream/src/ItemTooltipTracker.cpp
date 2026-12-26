#include "ItemTooltipTracker.h"
#include "CodexData.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "SMFBridge.h"
#include "SuiteController.h"

namespace ResonanceHub
{
    namespace
    {
        bool IsTrackedItemMenu(const RE::BSFixedString& a_name) noexcept
        {
            return a_name == RE::InventoryMenu::MENU_NAME ||
                   a_name == RE::ContainerMenu::MENU_NAME ||
                   a_name == RE::BarterMenu::MENU_NAME;
        }

        bool IsAnyTrackedItemMenuOpen(RE::UI* a_ui) noexcept
        {
            if (!a_ui || a_ui->closingAllMenus) return false;
            return a_ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME) ||
                   a_ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME) ||
                   a_ui->IsMenuOpen(RE::BarterMenu::MENU_NAME);
        }

        // Must ONLY be called on Skyrim's UI thread (inside SKSE::TaskInterface::AddUITask)
        RE::ItemList::Item* GetActiveSelectedItemSafe(RE::UI* a_ui)
        {
            if (!a_ui || a_ui->closingAllMenus) return nullptr;

            RE::ItemList*     itemList = nullptr;
            RE::GFxMovieView* movie    = nullptr;

            if (a_ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME)) {
                if (auto menu = a_ui->GetMenu<RE::ContainerMenu>(); menu && menu->uiMovie) {
                    const auto& rt = menu->GetRuntimeData();
                    if (rt.root.IsObject() && rt.itemList) {
                        itemList = rt.itemList;
                        movie    = menu->uiMovie.get();
                    }
                }
            } else if (a_ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME)) {
                if (auto menu = a_ui->GetMenu<RE::InventoryMenu>(); menu && menu->uiMovie) {
                    const auto& rt = menu->GetRuntimeData();
                    if (rt.root.IsObject() && rt.itemList) {
                        itemList = rt.itemList;
                        movie    = menu->uiMovie.get();
                    }
                }
            } else if (a_ui->IsMenuOpen(RE::BarterMenu::MENU_NAME)) {
                if (auto menu = a_ui->GetMenu<RE::BarterMenu>(); menu && menu->uiMovie) {
                    const auto& rt = menu->GetRuntimeData();
                    if (rt.root.IsObject() && rt.itemList) {
                        itemList = rt.itemList;
                        movie    = menu->uiMovie.get();
                    }
                }
            }

            if (!itemList || !movie) return nullptr;
            if (itemList->updatePending) return nullptr;
            if (!itemList->view || itemList->view.get() != movie) return nullptr;
            if (itemList->items.empty()) return nullptr;

            // CRITICAL: CommonLibSSE-NG ItemList::GetSelectedItem() relies on assert(IsObject()),
            // which is stripped in Release builds. Guard explicitly before touching Scaleform!
            if (!itemList->root.IsObject()) return nullptr;

            RE::GFxValue selectedIndex;
            if (!itemList->root.GetMember("selectedIndex", &selectedIndex) || !selectedIndex.IsNumber()) {
                return nullptr;
            }

            const auto idx = static_cast<std::int32_t>(selectedIndex.GetNumber());
            if (idx < 0 || static_cast<std::size_t>(idx) >= itemList->items.size()) {
                return nullptr;
            }

            return itemList->items[static_cast<std::size_t>(idx)];
        }

        std::uint64_t NowMillis() noexcept
        {
            return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
        }

        std::uint16_t ExtractUniqueID(RE::InventoryEntryData* a_entry) noexcept
        {
            if (!a_entry || !a_entry->extraLists) return 0;
            for (auto* xList : *a_entry->extraLists) {
                if (!xList) continue;
                if (auto* xUid = xList->GetByType<RE::ExtraUniqueID>()) {
                    return xUid->uniqueID;
                }
            }
            return 0;
        }

        ImVec4 RarityColor(int a_rarityLevel) noexcept
        {
            if (a_rarityLevel >= 4) return ImVec4(0.98f, 0.84f, 0.36f, 1.0f);  // Mythic Gold
            if (a_rarityLevel == 3) return ImVec4(0.76f, 0.48f, 0.98f, 1.0f);  // Relic Violet
            if (a_rarityLevel == 2) return ImVec4(0.35f, 0.80f, 0.98f, 1.0f);  // Rare Cyan
            return ImVec4(0.42f, 0.88f, 0.56f, 1.0f);                          // Tempered Emerald
        }
    }

    ItemTooltipTracker& ItemTooltipTracker::GetSingleton() noexcept
    {
        static ItemTooltipTracker instance;
        return instance;
    }

    void ItemTooltipTracker::Register()
    {
        if (_registered.exchange(true)) return;
        if (REL::Module::IsVR()) return;
        if (auto* ui = RE::UI::GetSingleton()) {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(this);
            SKSE::log::info("ResonanceHub v1.5.1: Registered UI-thread-safe Inventory/Container/Barter item tooltip tracker.");
        } else {
            _registered.store(false);
        }
    }

    void ItemTooltipTracker::ClearSnapshot()
    {
        _lastFormID = 0;
        _lastUniqueID = 0;
        _lastDisplayName.clear();
        {
            std::scoped_lock lock(_snapMutex);
            _snapshot = {};
        }
        _hasTooltip.store(false, std::memory_order_release);
    }

    void ItemTooltipTracker::RequestPollOnUIThread(bool a_refreshLedgers)
    {
        if (!Config::GetSingleton().enableItemTooltips || OverlayRenderer::GetSingleton().IsOpen()) {
            return;
        }
        if (!_itemMenuOpen.load(std::memory_order_acquire)) {
            return;
        }

        // Throttle high-frequency input polls (~65ms) unless this is an explicit menu-open refresh
        const std::uint64_t now = NowMillis();
        if (!a_refreshLedgers) {
            const std::uint64_t prev = _lastPollRequestMs.load(std::memory_order_relaxed);
            if (now >= prev && (now - prev) < 65u) {
                return;
            }
        }
        _lastPollRequestMs.store(now, std::memory_order_relaxed);

        // Coalesce to at most ONE pending AddUITask in flight at any instant
        if (_uiPollQueued.exchange(true, std::memory_order_acq_rel)) {
            return;
        }

        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddUITask([a_refreshLedgers]() {
                auto& self = ItemTooltipTracker::GetSingleton();
                self._uiPollQueued.store(false, std::memory_order_release);
                if (a_refreshLedgers) {
                    SuiteController::GetSingleton().RefreshLedgers();
                    self._lastLedgerGen = 0;
                }
                self.PollSelectedItemUIThread();
            });
        } else {
            _uiPollQueued.store(false, std::memory_order_release);
        }
    }

    RE::BSEventNotifyControl ItemTooltipTracker::ProcessEvent(
        const RE::MenuOpenCloseEvent* a_event,
        RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
    {
        if (!a_event || !IsTrackedItemMenu(a_event->menuName)) {
            return RE::BSEventNotifyControl::kContinue;
        }

        auto* ui = RE::UI::GetSingleton();
        if (a_event->opening) {
            _itemMenuOpen.store(true, std::memory_order_release);
            if (Config::GetSingleton().enableItemTooltips) {
                OverlayRenderer::GetSingleton().EnsureOverlayReadyForTooltip();
                // Strictly defer ledger reload + Scaleform inspection onto SKSE's UI task queue
                RequestPollOnUIThread(true);
            }
        } else {
            if (!IsAnyTrackedItemMenuOpen(ui)) {
                _itemMenuOpen.store(false, std::memory_order_release);
                ClearSnapshot();
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    void ItemTooltipTracker::PollSelectedItemUIThread()
    {
        if (!Config::GetSingleton().enableItemTooltips) {
            if (_hasTooltip.load(std::memory_order_relaxed)) {
                ClearSnapshot();
            }
            return;
        }
        if (OverlayRenderer::GetSingleton().IsOpen()) {
            return;
        }

        auto* ui = RE::UI::GetSingleton();
        if (!IsAnyTrackedItemMenuOpen(ui)) {
            if (_itemMenuOpen.load(std::memory_order_relaxed) || _hasTooltip.load(std::memory_order_relaxed)) {
                _itemMenuOpen.store(false, std::memory_order_release);
                ClearSnapshot();
            }
            return;
        }

        auto* sel = GetActiveSelectedItemSafe(ui);
        if (!sel || !sel->data.objDesc || !sel->data.objDesc->object) {
            ClearSnapshot();
            return;
        }

        auto* entry = sel->data.objDesc;
        const RE::FormID formID = entry->object->GetFormID();
        const std::uint16_t uid = ExtractUniqueID(entry);
        const char* rawDisp = entry->GetDisplayName();
        const std::string dispName = (rawDisp && rawDisp[0]) ? std::string(rawDisp)
            : (entry->object->GetName() && entry->object->GetName()[0] ? std::string(entry->object->GetName()) : std::string());

        const auto gen = SuiteController::GetSingleton().GetLedgerGeneration();
        if (formID == _lastFormID && uid == _lastUniqueID && dispName == _lastDisplayName && gen == _lastLedgerGen) {
            return;
        }
        _lastFormID = formID;
        _lastUniqueID = uid;
        _lastDisplayName = dispName;
        _lastLedgerGen = gen;

        BuildSnapshotForEntry(entry, dispName);
    }

    void ItemTooltipTracker::BuildSnapshotForEntry(RE::InventoryEntryData* a_entry, std::string_view a_fallbackName)
    {
        if (!a_entry || !a_entry->object) {
            ClearSnapshot();
            return;
        }

        const RE::FormID formID = a_entry->object->GetFormID();
        const std::uint16_t uid = ExtractUniqueID(a_entry);
        const std::string baseName = (a_entry->object->GetName() && a_entry->object->GetName()[0])
            ? std::string(a_entry->object->GetName())
            : std::string(a_fallbackName);

        FloatingItemTooltip card{};
        card.itemName = a_fallbackName.empty() ? baseName : std::string(a_fallbackName);

        auto& ctrl = SuiteController::GetSingleton();
        auto lock = ctrl.LockData();

        // 1. Match Relic Resonance entry (exact formID+uid -> displayName)
        const LedgerRelicRow* matchedRelic = nullptr;
        for (const auto& r : ctrl.GetRelics()) {
            if (r.baseFormID != 0 && r.baseFormID == formID && r.uniqueID == uid) {
                matchedRelic = &r;
                break;
            }
        }
        if (!matchedRelic && !card.itemName.empty()) {
            for (const auto& r : ctrl.GetRelics()) {
                if (r.name == card.itemName) {
                    matchedRelic = &r;
                    break;
                }
            }
        }

        if (matchedRelic) {
            const ImVec4 rCol = RarityColor(matchedRelic->rarityLevel);
            card.borderColor = rCol;
            card.badgeText   = std::format("{}  |  {}  |  Found in {}", matchedRelic->rarity, matchedRelic->kind, matchedRelic->origin);

            TooltipSection sec{};
            sec.header      = "RELIC RESONANCE — INTRINSIC TRAITS";
            sec.headerColor = rCol;

            if (!matchedRelic->primaryTrait.empty()) {
                sec.lines.push_back({
                    matchedRelic->primaryTrait,
                    Codex::DescribeRelicTrait(matchedRelic->primaryTrait),
                    rCol
                });
            }
            if (!matchedRelic->secondaryTrait.empty()) {
                sec.lines.push_back({
                    matchedRelic->secondaryTrait,
                    Codex::DescribeRelicTrait(matchedRelic->secondaryTrait),
                    ImVec4(0.86f, 0.90f, 0.98f, 1.0f)
                });
            }
            if (matchedRelic->pureSuppressed) {
                sec.lines.push_back({
                    "PURE TRAIT DORMANT",
                    "Enchanting a Pure Relic suppresses its Quicksilver / Adamant Shell bonus.",
                    ImVec4(0.95f, 0.42f, 0.38f, 1.0f)
                });
            }
            if (!matchedRelic->awakening.empty()) {
                const std::string awLabel = matchedRelic->awakened
                    ? std::format("Awakened: {}", matchedRelic->awakening)
                    : std::format("Sealed Awakening: {} ({}/{} kills)", matchedRelic->awakening, matchedRelic->kills, matchedRelic->threshold);
                sec.lines.push_back({
                    awLabel,
                    Codex::DescribeRelicAwakening(matchedRelic->awakening),
                    matchedRelic->awakened ? ImVec4(0.98f, 0.87f, 0.45f, 1.0f) : ImVec4(0.75f, 0.78f, 0.85f, 1.0f)
                });
            }
            card.sections.push_back(std::move(sec));
        }

        // 2. Match Weapon Resonance entry (exact formID+uid -> formID -> weapon name)
        const LedgerWeaponRow* matchedWep = nullptr;
        for (const auto& w : ctrl.GetWeapons()) {
            if (w.baseFormID != 0 && w.baseFormID == formID && w.uniqueID == uid) {
                matchedWep = &w;
                break;
            }
        }
        if (!matchedWep) {
            for (const auto& w : ctrl.GetWeapons()) {
                if ((w.baseFormID != 0 && w.baseFormID == formID) || (!baseName.empty() && w.name == baseName)) {
                    matchedWep = &w;
                    break;
                }
            }
        }

        if (matchedWep) {
            const ImVec4 wCol = matchedWep->mythic ? ImVec4(0.98f, 0.84f, 0.36f, 1.0f) : ImVec4(0.96f, 0.66f, 0.24f, 1.0f);
            if (!matchedRelic) {
                card.borderColor = wCol;
                card.badgeText   = std::format("LIVING BLADE  |  Rank {} {}  |  {:.0f} XP",
                    matchedWep->rank, matchedWep->mythic ? "(Mythic Spiritblade)" : "", matchedWep->xp);
            }

            TooltipSection sec{};
            sec.header      = std::format("WEAPON RESONANCE - RANK {} ({:.0f} XP | {} Kills)", matchedWep->rank, matchedWep->xp, matchedWep->kills);
            sec.headerColor = wCol;

            if (!matchedWep->dominantBane.empty()) {
                sec.lines.push_back({
                    std::format("Dominant Bane: {} ({} slain)", matchedWep->dominantBane, matchedWep->dominantBaneKills),
                    Codex::DescribeWeaponBane(matchedWep->dominantBane),
                    ImVec4(0.96f, 0.86f, 0.62f, 1.0f)
                });
            }
            for (const auto& seal : matchedWep->seals) {
                if (seal.empty() || seal == "Empty" || seal == "None") continue;
                sec.lines.push_back({
                    std::format("Seal: {}", seal),
                    Codex::DescribeWeaponSeal(seal),
                    ImVec4(0.98f, 0.78f, 0.44f, 1.0f)
                });
            }
            if (std::abs(matchedWep->karma) >= 10.0f) {
                const bool pur = matchedWep->karma > 0.0f;
                sec.lines.push_back({
                    std::format("Karma: {:+.0f} ({})", matchedWep->karma, pur ? "Purifier" : "Bloodreaver"),
                    pur ? "Sanctified weapon: stronger against Undead, Vampires, Daedra & wicked foes."
                        : "Bloodreaver blade: ruthless slaughter amplifies raw bloodlust damage.",
                    pur ? ImVec4(0.55f, 0.88f, 0.98f, 1.0f) : ImVec4(0.94f, 0.36f, 0.36f, 1.0f)
                });
            }
            card.sections.push_back(std::move(sec));
        }

        // 3. Match Aegis Resonance entry (exact formID+uid -> formID -> armor name)
        const LedgerAegisRow* matchedAegis = nullptr;
        for (const auto& a : ctrl.GetArmors()) {
            if (a.baseFormID != 0 && a.baseFormID == formID && a.uniqueID == uid) {
                matchedAegis = &a;
                break;
            }
        }
        if (!matchedAegis) {
            for (const auto& a : ctrl.GetArmors()) {
                if ((a.baseFormID != 0 && a.baseFormID == formID) || (!baseName.empty() && a.name == baseName)) {
                    matchedAegis = &a;
                    break;
                }
            }
        }

        if (matchedAegis) {
            const ImVec4 aCol = matchedAegis->eternal ? ImVec4(0.98f, 0.84f, 0.36f, 1.0f) : ImVec4(0.42f, 0.90f, 0.62f, 1.0f);
            if (!matchedRelic && !matchedWep) {
                card.borderColor = aCol;
                card.badgeText   = std::format("LIVING AEGIS  |  {}  |  Rank {}", matchedAegis->armorClass, matchedAegis->rank);
            }

            TooltipSection sec{};
            sec.header      = std::format("AEGIS RESONANCE - RANK {} {} ({:.0f} XP)",
                matchedAegis->rank, matchedAegis->eternal ? "[ETERNAL]" : "", matchedAegis->xp);
            sec.headerColor = aCol;

            sec.lines.push_back({
                std::format("Class Path: {}", matchedAegis->armorClass),
                Codex::DescribeAegisClass(matchedAegis->armorClass),
                ImVec4(0.76f, 0.95f, 0.84f, 1.0f)
            });
            if (!matchedAegis->dominantMemory.empty()) {
                sec.lines.push_back({
                    std::format("Battle-Scar Memory: {}", matchedAegis->dominantMemory),
                    Codex::DescribeAegisMemory(matchedAegis->dominantMemory),
                    ImVec4(0.65f, 0.88f, 0.98f, 1.0f)
                });
            }
            for (const auto& seal : matchedAegis->seals) {
                if (seal.empty() || seal == "None") continue;
                sec.lines.push_back({
                    std::format("Aegis Seal: {}", seal),
                    Codex::DescribeAegisSeal(seal),
                    ImVec4(0.98f, 0.86f, 0.48f, 1.0f)
                });
            }
            if (matchedAegis->eternal) {
                sec.lines.push_back({
                    "Eternal Bastion (Rank VI)",
                    "Once every 90s, shatters a fatal blow at 15% HP with a golden Ward shockwave and 3.5s 50% mitigation.",
                    ImVec4(0.98f, 0.84f, 0.36f, 1.0f)
                });
            }
            card.sections.push_back(std::move(sec));
        }

        card.valid = !card.sections.empty();
        {
            std::scoped_lock slock(_snapMutex);
            _snapshot = std::move(card);
        }
        _hasTooltip.store(!_snapshot.sections.empty(), std::memory_order_release);
    }

    FloatingItemTooltip ItemTooltipTracker::CopySnapshot() const
    {
        std::scoped_lock lock(_snapMutex);
        return _snapshot;
    }

    void ItemTooltipTracker::RenderFloatingCard()
    {
        const auto card = CopySnapshot();
        if (!card.valid || card.sections.empty()) {
            return;
        }

        auto& cfg = Config::GetSingleton();
        const ImVec2 disp = UI::GetDisplaySize();
        const float uiScale = std::clamp(cfg.uiScale, 0.80f, 1.80f);
        const float fontScale = std::clamp(cfg.fontScale, 0.50f, 2.20f);
        const float layoutScale = std::max(uiScale, 1.0f + (fontScale - 1.0f) * 0.55f);

        if (!SMFBridge::IsInSmfRender()) {
            constexpr float kBaseFontRatio = 18.0f / 32.0f;
            ImGui::GetIO().FontGlobalScale = fontScale * kBaseFontRatio;
        }

        const float padX = 28.0f;
        const float padY = 32.0f;
        const float cardW = std::min(460.0f * layoutScale, disp.x * 0.44f);

        ImVec2 pos{};
        ImVec2 pivot{};
        if (cfg.tooltipCorner == 1) {          // Bottom-Right
            pos   = ImVec2(disp.x - padX, disp.y - 90.0f);
            pivot = ImVec2(1.0f, 1.0f);
        } else if (cfg.tooltipCorner == 2) {   // Top-Left
            pos   = ImVec2(padX, padY);
            pivot = ImVec2(0.0f, 0.0f);
        } else {                               // Top-Right (Default — clean open area in Vanilla & SkyUI)
            pos   = ImVec2(disp.x - padX, padY);
            pivot = ImVec2(1.0f, 0.0f);
        }

        UI::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
        UI::SetNextWindowSizeConstraints(ImVec2(cardW, 0.0f), ImVec2(cardW, disp.y * 0.85f));

        UI::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.05f, 0.08f, 0.94f));
        UI::PushStyleColor(ImGuiCol_Border, card.borderColor);
        UI::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
        UI::PushStyleVar(ImGuiStyleVar_WindowRounding, 7.0f);
        UI::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15.0f, 13.0f));

        constexpr ImGuiWindowFlags kCardFlags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoSavedSettings;

        if (UI::Begin("##ResonanceFloatingItemCard", nullptr, kCardFlags)) {
            if (SMFBridge::IsInSmfRender()) {
                UI::SetWindowFontScale(fontScale);
            }

            UI::TextColored(card.borderColor, "%s", card.itemName.c_str());
            if (!card.badgeText.empty()) {
                UI::TextColored(ImVec4(0.72f, 0.76f, 0.84f, 1.0f), "%s", card.badgeText.c_str());
            }
            UI::Separator();

            for (std::size_t s = 0; s < card.sections.size(); ++s) {
                const auto& sec = card.sections[s];
                if (s > 0) {
                    UI::Spacing();
                    UI::Separator();
                }
                UI::Spacing();
                UI::TextColored(sec.headerColor, "%s", sec.header.c_str());
                UI::Spacing();

                for (const auto& line : sec.lines) {
                    UI::TextColored(line.color, "* %s", line.label.c_str());
                    if (!line.detail.empty()) {
                        UI::Indent(14.0f);
                        UI::PushStyleColor(ImGuiCol_Text, ImVec4(0.86f, 0.85f, 0.80f, 0.96f));
                        UI::TextWrapped("%s", line.detail.c_str());
                        UI::PopStyleColor();
                        UI::Unindent(14.0f);
                    }
                }
            }

            UI::Spacing();
            UI::Separator();
            const auto keyLbl = Config::VirtualKeyToLabel(cfg.toggleKeyVK);
            const auto footerHint = Tr("tooltip.footer_hint", "Resonance Hub [%s] for Codex & Live Tuning");
            UI::TextColored(ImVec4(0.55f, 0.60f, 0.68f, 0.90f), footerHint.c_str(), keyLbl.c_str());
        }
        UI::End();

        UI::PopStyleVar(3);
        UI::PopStyleColor(2);
    }
}

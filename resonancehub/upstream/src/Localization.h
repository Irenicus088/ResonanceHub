// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#pragma once

namespace ResonanceHub
{
    struct LanguageOption
    {
        const char* code;
        const char* label;
    };

    inline constexpr std::array<LanguageOption, 8> kSupportedLanguages = {{
        { "en", "English (EN)" },
        { "tr", "Türkçe (TR)" },
        { "ru", "Русский (RU)" },
        { "de", "Deutsch (DE)" },
        { "fr", "Français (FR)" },
        { "es", "Español (ES)" },
        { "pl", "Polski (PL)" },
        { "zh", "简体中文 (ZH)" }
    }};

    class Localization
    {
    public:
        static Localization& GetSingleton() noexcept
        {
            static Localization instance;
            return instance;
        }

        static std::filesystem::path GetTranslationsDir()
        {
            return std::filesystem::path("Data") / "SKSE" / "Plugins" / "ResonanceHub" / "Translations";
        }

        static int FindLanguageIndex(std::string_view a_code) noexcept
        {
            for (int i = 0; i < static_cast<int>(kSupportedLanguages.size()); ++i) {
                if (a_code == kSupportedLanguages[static_cast<std::size_t>(i)].code) {
                    return i;
                }
            }
            return 0;
        }

        void Load(std::string_view a_lang)
        {
            std::unordered_map<std::string, std::string> next;
            const auto dir = GetTranslationsDir();
            LoadFileInto(dir / "en.json", next);
            if (!a_lang.empty() && a_lang != "en") {
                LoadFileInto(dir / (std::string(a_lang) + ".json"), next);
            }
            std::scoped_lock lock(_mutex);
            _strings = std::move(next);
            _language = a_lang.empty() ? "en" : std::string(a_lang);
            SKSE::log::info("ResonanceHub: Loaded localization '{}' ({} strings).", _language, _strings.size());
        }

        [[nodiscard]] std::string GetLanguage() const
        {
            std::scoped_lock lock(_mutex);
            return _language;
        }

        [[nodiscard]] std::string Get(std::string_view a_key, std::string_view a_fallback) const
        {
            std::scoped_lock lock(_mutex);
            if (auto it = _strings.find(std::string(a_key)); it != _strings.end() && !it->second.empty()) {
                return it->second;
            }
            return std::string(a_fallback);
        }

    private:
        static void LoadFileInto(const std::filesystem::path& a_path, std::unordered_map<std::string, std::string>& a_out)
        {
            if (!std::filesystem::exists(a_path)) return;
            try {
                std::ifstream f(a_path, std::ios::binary);
                if (!f.is_open()) return;
                std::string raw((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                if (raw.size() >= 3 &&
                    static_cast<unsigned char>(raw[0]) == 0xEF &&
                    static_cast<unsigned char>(raw[1]) == 0xBB &&
                    static_cast<unsigned char>(raw[2]) == 0xBF) {
                    raw.erase(0, 3);
                }
                const auto j = nlohmann::json::parse(raw);
                if (j.is_object()) {
                    for (auto it = j.begin(); it != j.end(); ++it) {
                        if (it->is_string()) {
                            a_out[it.key()] = it->get<std::string>();
                        }
                    }
                }
            } catch (const std::exception& e) {
                SKSE::log::warn("ResonanceHub: Failed parsing translation file {}: {}", a_path.string(), e.what());
            } catch (...) {
            }
        }

        mutable std::mutex                           _mutex;
        std::string                                  _language{ "en" };
        std::unordered_map<std::string, std::string> _strings;
    };

    [[nodiscard]] inline std::string Tr(std::string_view a_key, std::string_view a_fallback)
    {
        return Localization::GetSingleton().Get(a_key, a_fallback);
    }
}

#pragma once

namespace ResonanceHub
{
    struct CodexEntry
    {
        const char* name;
        const char* category;
        const char* effect;
    };

    namespace Codex
    {
        [[nodiscard]] const char* DescribeRelicTrait(std::string_view a_name) noexcept;
        [[nodiscard]] const char* DescribeRelicAwakening(std::string_view a_name) noexcept;
        [[nodiscard]] const char* DescribeWeaponSeal(std::string_view a_name) noexcept;
        [[nodiscard]] const char* DescribeWeaponBane(std::string_view a_name) noexcept;
        [[nodiscard]] const char* AegisSealNameById(int a_id) noexcept;
        [[nodiscard]] const char* DescribeAegisSeal(std::string_view a_name) noexcept;
        [[nodiscard]] const char* DescribeAegisMemory(std::string_view a_name) noexcept;
        [[nodiscard]] const char* DescribeAegisClass(std::string_view a_name) noexcept;
        [[nodiscard]] const char* VanguardSealNameById(int a_id) noexcept;
        [[nodiscard]] const char* DescribeVanguardRole(std::string_view a_name) noexcept;
        [[nodiscard]] const char* DescribeVanguardSeal(std::string_view a_name) noexcept;
        [[nodiscard]] const char* ForgeSealNameById(int a_id) noexcept;
        [[nodiscard]] const char* DescribeForgeSeal(std::string_view a_name) noexcept;

        [[nodiscard]] const std::vector<CodexEntry>& GetRelicCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetAegisCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetVanguardCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetForgeCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetWeaponCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetArcaneCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetThuumCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetCombatFlowCodex();
        [[nodiscard]] const std::vector<CodexEntry>& GetTrialsCodex();
    }
}

#include "stdafx.h"

#include "Data/DataHandler/SkillData/SkillDataLoader.h"
#include "Data/DataHandler/DataFileIO.h"
#include "Data/GameData/SkillData/SkillStructs.h"
#include "Core/Globals/_struct.h"
#include "Core/Globals/_define.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Data/Translation/MultiLanguage.h"

#include <algorithm>
#include <type_traits>

#ifdef _EDITOR
#include "../MuEditor/UI/Console/MuEditorConsoleUI.h"
#include "Core/Utilities/StringUtils.h"
#include <string>
#endif

// External references
extern SKILL_ATTRIBUTE* SkillAttribute;
extern HWND g_hWnd;

bool SkillDataLoader::Load(wchar_t* fileName)
{
    const bool success = LoadInto(fileName, SkillAttribute, true);

#ifdef _EDITOR
    if (success)
    {
        // Count non-empty skills (skills with names)
        int skillCount = 0;
        for (int i = 0; i < MAX_SKILLS; i++)
        {
            if (SkillAttribute[i].Name[0] != L'\0')
            {
                skillCount++;
            }
        }

        wchar_t successMsg[256];
        mu_swprintf(successMsg, L"Loaded %d skills from %ls", skillCount, fileName);
        g_MuEditorConsoleUI.LogEditor(StringUtils::WideToNarrow(successMsg));
    }
#endif

    return success;
}

bool SkillDataLoader::LoadAlternate(const wchar_t* fileName, SKILL_ATTRIBUTE* attributes)
{
    return LoadInto(fileName, attributes, false);
}

bool SkillDataLoader::LoadInto(const wchar_t* fileName, SKILL_ATTRIBUTE* attributes, bool reportErrors)
{
    FILE* fp = _wfopen(fileName, L"rb");
    if (!fp)
    {
        if (reportErrors)
        {
            wchar_t errorMsg[256];
            mu_swprintf(errorMsg, L"Skill file not found: %ls", fileName);
            DataFileIO::ReportError(errorMsg);
        }
        return false;
    }

    fseek(fp, 0, SEEK_END);
    const long fileSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    constexpr long legacySize = sizeof(SKILL_ATTRIBUTE_FILE_LEGACY) * MAX_SKILLS + sizeof(DWORD);
    const bool legacy = fileSize == legacySize;
#ifdef _EDITOR
    if (legacy && reportErrors)
        g_MuEditorConsoleUI.LogEditor("Detected legacy skill format (32-byte names)");
#endif
    const bool success = legacy
        ? LoadFormat<SKILL_ATTRIBUTE_FILE_LEGACY>(fp, L"legacy format", attributes, reportErrors)
        : LoadFormat<SKILL_ATTRIBUTE_FILE>(fp, L"new format", attributes, reportErrors);
    fclose(fp);
    return success;
}

template<typename TFileFormat>
bool SkillDataLoader::LoadFormat(FILE* fp, const wchar_t* formatName,
    SKILL_ATTRIBUTE* attributes, bool reportErrors)
{
    const int Size = sizeof(TFileFormat);

    // Configure I/O
    DataFileIO::IOConfig config;
    config.itemSize = Size;
    config.itemCount = MAX_SKILLS;
    config.checksumKey = 0x5A18;
    config.decryptRecord = [](BYTE* data, int size) { BuxConvert(data, size); };

    // Read buffer and checksum
    DWORD dwCheckSum;
    auto buffer = DataFileIO::ReadBuffer(fp, config, &dwCheckSum);
    if (!buffer)
    {
        if (reportErrors)
            DataFileIO::ReportError((std::wstring(L"Failed to read skill file (") + formatName + L").").c_str());
        return false;
    }

    // Verify checksum
    if (!DataFileIO::VerifyChecksum(buffer.get(), config, dwCheckSum))
    {
        if (reportErrors)
            DataFileIO::ReportError((std::wstring(L"Skill file corrupted (") + formatName + L").").c_str());
        return false;
    }

    // Decrypt buffer
    DataFileIO::DecryptBuffer(buffer.get(), config);

    // Copy skills
    BYTE* pSeek = buffer.get();
    for (int i = 0; i < MAX_SKILLS; i++)
    {
        TFileFormat source;
        memcpy(&source, pSeek, sizeof(source));
        CopySkillAttributeFromSource(attributes[i], source);
#ifdef _WIN32
        if constexpr (std::is_same_v<TFileFormat, SKILL_ATTRIBUTE_FILE_LEGACY>)
        {
            // The bundled alternate Spanish and Portuguese catalogs also contain Windows-1252 names.
            if (!reportErrors)
            {
                const auto* end = std::find(std::begin(source.Name), std::end(source.Name), '\0');
                const auto length = static_cast<int>(end - source.Name);
                if (length > 0 && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source.Name, length, nullptr, 0))
                {
                    constexpr UINT westernCodePage = 1252;
                    const int written = MultiByteToWideChar(westernCodePage, 0, source.Name, length,
                        attributes[i].Name, MAX_SKILL_NAME - 1);
                    if (written > 0) attributes[i].Name[written] = L'\0';
                }
            }
        }
#endif
        pSeek += Size;
    }

    return true;
}

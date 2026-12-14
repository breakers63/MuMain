#pragma once

#include "Data/GameData/SkillData/SkillStructs.h"

#include <stdio.h>

// Skill Data Loading Operations
// Loads skill data from encrypted BMD files with checksum verification
// This is the single source of truth for skill data loading (used in ALL builds)
class SkillDataLoader
{
public:
    // Load skill data from file
    // Returns true on success, false on failure
    static bool Load(wchar_t* fileName);
    static bool LoadAlternate(const wchar_t* fileName, SKILL_ATTRIBUTE* attributes);

private:
    template <typename TFileFormat> static bool LoadFormat(FILE* fp, const wchar_t* formatName,
        SKILL_ATTRIBUTE* attributes, bool reportErrors);
    static bool LoadInto(const wchar_t* fileName, SKILL_ATTRIBUTE* attributes, bool reportErrors);
};

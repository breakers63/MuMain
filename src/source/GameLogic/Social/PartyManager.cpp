
#include "stdafx.h"
#include "GameLogic/Social/PartyManager.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInventory.h"

using namespace SEASON3B;
using namespace mu::ui::window;

CPartyManager::CPartyManager() {}

CPartyManager::~CPartyManager()
{
    Release();
}

bool CPartyManager::Create()
{
    return true;
}

void CPartyManager::Release() {}

bool CPartyManager::Update()
{
    return true;
}

bool CPartyManager::Render()
{
    return true;
}

CPartyManager* CPartyManager::GetInstance()
{
    static CPartyManager sPartyManager;
    return &sPartyManager;
}

void CPartyManager::SearchPartyMember()
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;
        if (o->Type == MODEL_PLAYER && o->Kind == KIND_PLAYER && o->Live && o->Visible && o->Alpha > 0.f &&
            c->Dead == 0)
        {
            for (int j = 0; j < PartyNumber; ++j)
            {
                PARTY_t* p = &Party[j];

                if (p->index != -2)
                    continue;
                if (p->index > -1)
                    continue;

                int length = std::max<int>(wcslen(p->Name), std::max<int>(1, wcslen(c->ID)));

                if (!wcsncmp(p->Name, c->ID, length))
                {
                    p->index = i;
                    break;
                }
            }
        }
    }

    for (int j = 0; j < PartyNumber; ++j)
    {
        PARTY_t* p = &Party[j];

        if (p->index >= 0)
            continue;

        int length = std::max<int>(wcslen(p->Name), std::max<int>(1, wcslen(Hero->ID)));

        if (!wcsncmp(p->Name, Hero->ID, length))
        {
            p->index = -3;
        }
        else
        {
            p->index = -1;
        }
    }
}

bool CPartyManager::IsPartyActive()
{
    return PartyNumber > 1;
}

bool CPartyManager::IsPartyMember(int index)
{
    if (index < 0 || index >= MAX_CHARACTERS_CLIENT) return false;
    CHARACTER* c = &CharactersClient[index];
    return IsPartyMemberChar(c);
}

bool CPartyManager::IsPartyMemberChar(CHARACTER* c)
{
    if (c == nullptr) return false;
    for (int i = 0; i < std::min<int>(PartyNumber, MAX_PARTYS); ++i)
    {
        PARTY_t* p = &Party[i];

        size_t length = wcsnlen_s(c->ID, sizeof(c->ID) / sizeof(wchar_t));
        if (length == 0 || length >= sizeof(c->ID) / sizeof(wchar_t)) return false;
        if (wcsnlen_s(p->Name, sizeof(p->Name) / sizeof(wchar_t)) == length && !wcsncmp(p->Name, c->ID, length))
            return true;
    }

    return false;
}

CHARACTER* CPartyManager::GetPartyMemberChar(PARTY_t* pMember)
{
    if (pMember == nullptr || pMember->Name[0] == L'\0')
    {
        return NULL;
    }

    return FindCharacterByID(pMember->Name);
}
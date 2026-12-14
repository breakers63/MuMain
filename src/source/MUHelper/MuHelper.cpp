#include "stdafx.h"
#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/Movement.h"
#include "GameLogic/Automation/Pickup.h"
#include "GameLogic/Automation/Skill.h"
#include "GameLogic/Combat/SkillExecution.h"

#include <thread>
#include <atomic>
#include <chrono>
#include <cmath>

#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/PlayerActionState.h"
#include "UI/Core/WindowSystem.h"
#include "Core/Utilities/Log/muConsoleDebug.h"
#include "Character/CharacterManager.h"
#include "GameLogic/Skills/SkillManager.h"
#include "GameLogic/Items/ItemProgressionConfig.h"
#include "GameLogic/Items/ItemRarityConfig.h"
#include "GameLogic/Social/PartyManager.h"
#include "World/MapInfra/MapManager.h"
#include "Network/Server/WSclient.h"
#include "GameLogic/Items/ItemCategories.h"
#include "Engine/Object/ZzzInventory.h"

#include "GameLogic/Items/ShopRestrictions.h"
#include "MuHelper.h"
#include "ParisMuHelperOptions.h"
#include "ParisMuHelperPermissions.h"
#include "UI/MuHelper/MuHelperConfigWindow.h"

constexpr int MAX_ACTIONABLE_DISTANCE = 10;
constexpr int DEFAULT_DURABILITY_THRESHOLD = 50;

SpinLock _targetsLock;
SpinLock _itemsLock;

// Movement/target globals are defined in ZzzInterface.cpp.
extern MovementSkill g_MovementSkill;
extern int SelectedCharacter;
extern int TargetX;
extern int TargetY;

namespace MUHelper
{
	MovementSkill& g_MovementSkill = ::g_MovementSkill;
	int& SelectedCharacter = ::SelectedCharacter;
	int& TargetX = ::TargetX;
	int& TargetY = ::TargetY;

    CMuHelper g_MuHelper;

    namespace ParisPermissions
    {
        namespace
        {
            Policy current;
            ULONGLONG requestedAt = 0;
            int initialAttempts = 0;
        }

        const Policy& Current() { return current; }

        void Reset()
        {
            current = {};
            requestedAt = 0;
            initialAttempts = 0;
        }

        void Refresh()
        {
            if (SceneFlag != MAIN_SCENE || !SocketClient || !SocketClient->IsConnected()) return;
            if (!current.Received && initialAttempts >= 2) return;

            const auto now = GetTickCount64();
            if (requestedAt != 0 && now - requestedAt < (current.Received ? 10000 : 2000)) return;

            BYTE packet[] = {0xc1, 5, 0xfa, RequestCode, Version};
            requestedAt = now;
            if (!current.Received) ++initialAttempts;
            SocketClient->Send(packet, sizeof(packet));
        }

        void Receive(const std::uint8_t* data, std::size_t size)
        {
            ReadReply(current, data, size);
        }
    }

    namespace
    {
        using ParisPermissions::Category;
        using ParisPermissions::Feature;

        bool Allowed(Feature feature) { return ParisPermissions::Current().Online.Allows(feature); }

        ParisOptions::Options OnlineOptions(const ConfigData& config)
        {
            auto options = ParisOptions::Read(config);
            if (!Allowed(Feature::MovementRadius)) options.MovementRadius = 0;
            if (!Allowed(Feature::MapDelay)) options.MapDelaySeconds = 0;
            if (!Allowed(Feature::SkillPause)) options.SkillPauseMs = 0;
            return options;
        }
        int routineMap = -1;
        ULONGLONG routineResumeAt = 0;
        ULONGLONG nextParisSkill = 0;
        int manualDropsMap = -1;
        std::array<bool, MAX_ITEMS> manualDrops{};

        void PrepareManualDrops()
        {
            if (manualDropsMap == gMapManager.WorldActive) return;
            manualDrops.fill(false);
            manualDropsMap = gMapManager.WorldActive;
        }

        bool WithinRoutineRadius(POINT origin, int x, int y, int radius)
        {
            return radius == 0 || (std::abs(origin.x - x) <= radius && std::abs(origin.y - y) <= radius);
        }
    }

    void MarkParisHelperPlayerDrop(unsigned id)
    {
        if (id >= manualDrops.size()) return;
        _itemsLock.lock();
        PrepareManualDrops();
        manualDrops[id] = true;
        _itemsLock.unlock();
    }

    void CALLBACK CMuHelper::TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime)
    {
        g_MuHelper.WorkLoop(hwnd, uMsg, idEvent, dwTime);
    }

    void CMuHelper::Save(const ConfigData& config)
    {
        m_config = config;

        if (SocketClient == nullptr || !SocketClient->IsConnected()) return;

        PRECEIVE_MUHELPER_DATA netData;
        ConfigDataSerDe::Serialize(m_config, netData);
        if (ParisOptions::Read(m_config).Present)
            netData._UnusedPadding[ParisOptions::LiveClientMarkerIndex] = ParisOptions::LiveClientMarker;

        SocketClient->ToGameServer()->SendMuHelperSaveDataRequest(reinterpret_cast<BYTE*>(&netData), sizeof(netData));
    }

    void CMuHelper::Load(const ConfigData& config)
    {
        m_config = config;
    }

    ConfigData CMuHelper::GetConfig() const {
        return m_config;
    }

    void CMuHelper::Toggle()
    {
        if (m_bActive)
        {
            TriggerStop();

            // Stop the client-driven bot immediately instead of waiting for the
            // server's status reply. After an auto-reconnect the server's new
            // session doesn't have the helper marked active, so it never replies
            // and the bot would otherwise keep running with no way to stop it.
            Stop();
        }
        else
        {
            TriggerStart();
        }
    }

    void CMuHelper::TriggerStart()
    {
        if (!Hero->SafeZone)
        {
            ParisPermissions::Refresh();
            if (ParisOptions::Read(m_config).Present) Save(m_config);
            SocketClient->ToGameServer()->SendMuHelperStatusChangeRequest(0);
        }
    }

    void CMuHelper::TriggerStop()
    {
        SocketClient->ToGameServer()->SendMuHelperStatusChangeRequest(1);
    }

    void CMuHelper::Start()
    {
        if (m_bActive)
        {
            return;
        }

        m_iTotalCost = 0;
        m_iComboState = 0;
        m_iCurrentBuffIndex = 0;
        m_iCurrentBuffPartyIndex = 0;
        m_iCurrentHealPartyIndex = 0;
        m_iCurrentTarget = -1;
        m_iCurrentSkill = (ActionSkillType)m_config.aiSkill[0];
        m_iCurrentItem = MAX_ITEMS;
        m_posOriginal = { Hero->PositionX, Hero->PositionY };
        routineMap = gMapManager.WorldActive;
        routineResumeAt = 0;
        nextParisSkill = 0;

        m_iHuntingDistance = m_config.iHuntingRange == 0 ? MAX_ACTIONABLE_DISTANCE : ComputeDistanceByRange(m_config.iHuntingRange);
        m_iObtainingDistance = ComputeDistanceByRange(m_config.iObtainingRange);

        m_iSecondsElapsed = 0;
        m_iSecondsAway = 0;

        m_bTimerActivatedBuffOngoing = false;
        m_bPetActivated = false;

        m_iLoopCounter = 0;

        m_bActive = true;
        const auto options = ParisOptions::Read(m_config);
        if (options.Has(ParisOptions::Behavior::MinimizeOnStart) && Allowed(Feature::MinimizeOnStart) && g_pMuHelperConfig)
            g_pMuHelperConfig->Show(false);
        g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Started");
    }

    void CMuHelper::Stop()
    {
        m_bActive = false;
        g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Stopped");
    }

    void CMuHelper::WorkLoop(HWND hWnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime)
    {
        if (!m_bActive)
        {
            return;
        }

        if (!ParisPermissions::Current().Online.Allows(Category::Enabled))
        {
            TriggerStop();
            Stop();
            return;
        }
        if (Hero->SafeZone)
        {
            g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Entered safezone. Stopping.");
            TriggerStop();
            return;
        }

        const auto options = OnlineOptions(m_config);
        if (routineMap != gMapManager.WorldActive)
        {
            routineMap = gMapManager.WorldActive;
            routineResumeAt = GetTickCount64() + 1000ULL * options.MapDelaySeconds;
            m_posOriginal = {Hero->PositionX, Hero->PositionY};
            m_iCurrentTarget = -1;
            m_iCurrentItem = MAX_ITEMS;
            DeleteAllTargets();
        }
        if (options.MapDelaySeconds > 0 && GetTickCount64() < routineResumeAt) return;

        Work();

        if (m_iLoopCounter++ == 4)
        {
            m_iSecondsElapsed++;

            if (ComputeDistanceBetween({ Hero->PositionX, Hero->PositionY }, m_posOriginal) > 1)
            {
                m_iSecondsAway++;
            }
            else
            {
                m_iSecondsAway = 0;
            }

            m_iLoopCounter = 0;
        }
    }

    void CMuHelper::Work()
    {
        try
        {
            // A new route starts from the next logical tile, so wait until the current step
            // or server position correction has finished before choosing another action.
            if (Hero->Movement || Hero->JumpTime > 0)
            {
                ConsumePotion();
                return;
            }

            const int leash = OnlineOptions(m_config).MovementRadius;
            if (!WithinRoutineRadius(m_posOriginal, Hero->PositionX, Hero->PositionY, leash))
            {
                SimulateMove(m_posOriginal);
                return;
            }

            if (!ActivatePet())
            {
                return;
            }

            if (!Buff() || Hero->Movement)
            {
                return;
            }

            if (!RecoverHealth() || Hero->Movement)
            {
                return;
            }

            if (!ObtainItem())
            {
                return;
            }

            if (!Regroup())
            {
                return;
            }

            Attack();

            RepairEquipments();
        }
        catch (...)
        {
            g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Exception occurred. Ignoring...");
        }
    }

    void CMuHelper::AddTarget(int iTargetId, bool bIsAttacking)
    {
        if (!m_bActive)
        {
            return;
        }

        CHARACTER* pTarget = FindCharacterByKey(iTargetId);
        if (!pTarget || pTarget == Hero)
        {
            return;
        }
        if (!WithinRoutineRadius(m_posOriginal, pTarget->PositionX, pTarget->PositionY,
            OnlineOptions(m_config).MovementRadius)) return;

        int iDistance = ComputeDistanceFromTarget(pTarget);

        if ((iDistance <= m_iHuntingDistance)
            || (bIsAttacking && m_config.bLongRangeCounterAttack && Allowed(Feature::LongRangeCounterAttack)))
        {
            _targetsLock.lock();

            m_setTargets.insert(iTargetId);

            if (bIsAttacking)
            {
                m_setTargetsAttacking.insert(iTargetId);
            }

            _targetsLock.unlock();
        }

        if (m_config.bUseSelfDefense && Allowed(Feature::SelfDefense) && IsMonster(pTarget))
        {
            m_iCurrentTarget = iTargetId;
        }
    }

    void CMuHelper::DeleteTarget(int iTargetId)
    {
        _targetsLock.lock();

        m_setTargets.erase(iTargetId);
        m_setTargetsAttacking.erase(iTargetId);

        _targetsLock.unlock();

        if (iTargetId == m_iCurrentTarget)
        {
            m_iCurrentTarget = -1;
        }
    }

    void CMuHelper::DeleteAllTargets()
    {
        _targetsLock.lock();

        m_setTargets.clear();
        m_setTargetsAttacking.clear();

        _targetsLock.unlock();
    }

    int CMuHelper::ComputeDistanceByRange(int iRange)
    {
        return ComputeDistanceBetween({ 0, 0 }, { iRange, iRange });
    }

    int CMuHelper::ComputeDistanceFromTarget(CHARACTER* pTarget)
    {
        const POINT posHero = { Hero->PositionX, Hero->PositionY };

        const POINT posCurrent = { pTarget->PositionX, pTarget->PositionY };
        const POINT posNext    = { pTarget->TargetX,   pTarget->TargetY };

        return std::min(
            ComputeDistanceBetween(posHero, posCurrent),
            ComputeDistanceBetween(posHero, posNext)
        );
    }

    int CMuHelper::ComputeDistanceBetween(POINT posA, POINT posB)
    {
        int iDx = posA.x - posB.x;
        int iDy = posA.y - posB.y;

        return static_cast<int>(std::ceil(std::sqrt(iDx * iDx + iDy * iDy)));
    }

    int CMuHelper::GetNearestTarget()
    {
        int iClosestMonsterId = -1;
        int iMinDistance = m_iHuntingDistance;
        std::set<int> setTargets;
        {
            _targetsLock.lock();
            setTargets = m_setTargets;
            _targetsLock.unlock();
        }

        for (const int& iMonsterId : setTargets)
        {
            int iIndex = FindCharacterIndex(iMonsterId);
            CHARACTER* pTarget = &CharactersClient[iIndex];

            if (!IsMonster(pTarget))
            {
                continue;
            }

            int iDistance = ComputeDistanceFromTarget(pTarget);
            if (iDistance <= iMinDistance)
            {
                iMinDistance = iDistance;
                iClosestMonsterId = iMonsterId;
            }
        }

        return iClosestMonsterId;
    }

    int CMuHelper::GetFarthestAttackingTarget()
    {
        int iFarthestMonsterId = -1;
        int iMaxDistance = -1;

        std::set<int> setTargets;
        {
            _targetsLock.lock();
            setTargets = m_setTargetsAttacking;
            _targetsLock.unlock();
        }

        for (const int& iMonsterId : setTargets)
        {
            int iIndex = FindCharacterIndex(iMonsterId);
            CHARACTER* pTarget = &CharactersClient[iIndex];

            if (!IsMonster(pTarget))
            {
                continue;
            }

            int iDistance = ComputeDistanceFromTarget(pTarget);
            if (iDistance > iMaxDistance)
            {
                iMaxDistance = iDistance;
                iFarthestMonsterId = iMonsterId;
            }
        }

        return iFarthestMonsterId;
    }

    void CMuHelper::CleanupTargets()
    {
        std::set<int> setTargets;
        {
            _targetsLock.lock();
            setTargets = m_setTargets;
            _targetsLock.unlock();
        }

        for (const int& iMonsterId : setTargets)
        {
            int iIndex = FindCharacterIndex(iMonsterId);
            if (iIndex == MAX_CHARACTERS_CLIENT)
            {
                DeleteTarget(iMonsterId);
                continue;
            }

            CHARACTER* pTarget = &CharactersClient[iIndex];
            if (pTarget->Dead > 0 || !pTarget->Object.Live)
            {
                DeleteTarget(iMonsterId);
            }
        }
    }

    int CMuHelper::ActivatePet()
    {
        if (!m_config.bUseDarkRaven || !Allowed(Feature::DarkRaven))
        {
            return 1;
        }

        if (m_bPetActivated)
        {
            return 1;
        }

        if (m_config.iDarkRavenMode == PET_ATTACK_CEASE)
        {
            SocketClient->ToGameServer()->SendPetCommandRequest(PetType::DarkRaven, PetCommandMode::Normal, 0xFFFF);
        }
        else if (m_config.iDarkRavenMode == PET_ATTACK_AUTO)
        {
            SocketClient->ToGameServer()->SendPetCommandRequest(PetType::DarkRaven, PetCommandMode::AttackRandom, 0xFFFF);
        }
        else if (m_config.iDarkRavenMode == PET_ATTACK_TOGETHER)
        {
            SocketClient->ToGameServer()->SendPetCommandRequest(PetType::DarkRaven, PetCommandMode::AttackWithOwner, 0xFFFF);
        }

        m_bPetActivated = true;
        return 1;
    }

    int CMuHelper::Buff()
    {
        if (!HasAssignedBuffSkill() || !Allowed(Feature::Buffs))
        {
            return 1;
        }

        if (m_config.bSupportParty && Allowed(Feature::PartySupport) && g_pPartyManager->IsPartyActive())
        {
            m_iCurrentBuffPartyIndex %= PartyNumber;

            PARTY_t* pMember = &Party[m_iCurrentBuffPartyIndex];
            CHARACTER* pChar = g_pPartyManager->GetPartyMemberChar(pMember);
            int iBuffResult = 1;

            if (pChar != NULL
                && ComputeDistanceFromTarget(pChar) <= MAX_ACTIONABLE_DISTANCE)
            {
                if (!m_config.bBuffDurationParty
                    && m_config.iBuffCastInterval != 0
                    && m_iSecondsElapsed % m_config.iBuffCastInterval == 0)
                {
                    m_bTimerActivatedBuffOngoing = true;
                }

                iBuffResult = BuffTarget(pChar, (ActionSkillType)m_config.aiBuff[m_iCurrentBuffIndex]);
            }

            m_iCurrentBuffPartyIndex = (m_iCurrentBuffPartyIndex + 1) % PartyNumber;

            if (m_iCurrentBuffPartyIndex == 0)
            {
                m_iCurrentBuffIndex = (m_iCurrentBuffIndex + 1) % m_config.aiBuff.size();

                // Reaching this branch means everyone's been buffed, 
                // so we're resetting the timer activated buff flag
                if (m_iCurrentBuffIndex == 0)
                {
                    m_bTimerActivatedBuffOngoing = false;
                }
            }

            return iBuffResult;
        }
        else
        {
            m_iCurrentBuffPartyIndex = 0;

            if (!m_config.bBuffDuration
                && m_config.iBuffCastInterval != 0
                && m_iSecondsElapsed % m_config.iBuffCastInterval == 0)
            {
                m_bTimerActivatedBuffOngoing = true;
            }

            (void)BuffTarget(Hero, (ActionSkillType)m_config.aiBuff[m_iCurrentBuffIndex]);
        }

        if (m_iCurrentBuffPartyIndex == 0)
        {
            m_iCurrentBuffIndex = (m_iCurrentBuffIndex + 1) % m_config.aiBuff.size();

            // Reaching this branch means everyone's been buffed, 
            // so we're resetting the timer activated buff flag
            if (m_iCurrentBuffIndex == 0)
            {
                m_bTimerActivatedBuffOngoing = false;
            }
        }

        return 1;
    }

    int CMuHelper::BuffTarget(CHARACTER* pTargetChar, ActionSkillType iBuffSkill)
    {
        if (pTargetChar == nullptr || g_pSkillList->GetSkillIndex(iBuffSkill) == -1)
        {
            return 1;
        }

        OBJECT* obj = &pTargetChar->Object;

        auto CastIfMissing = [&](bool bBuffActive, bool bTimerRespected, bool bNeedsTarget) -> int
        {
            if (!bBuffActive || (bTimerRespected && m_bTimerActivatedBuffOngoing))
                return SimulateSkill(iBuffSkill, bNeedsTarget, pTargetChar->Key);
            return 1;
        };

        switch (iBuffSkill)
        {
        case AT_SKILL_ATTACK:
        case AT_SKILL_ATTACK_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Attack), true, true);

        case AT_SKILL_DEFENSE:
        case AT_SKILL_DEFENSE_STR:
        case AT_SKILL_DEFENSE_MASTERY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Defense), true, true);

        case AT_SKILL_INFINITY_ARROW:
        case AT_SKILL_INFINITY_ARROW_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_InfinityArrow), false, false);

        case AT_SKILL_SOUL_BARRIER:
        case AT_SKILL_SOUL_BARRIER_STR:
        case AT_SKILL_SOUL_BARRIER_PROFICIENCY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_WizDefense), true, true);

        // Some master skills give a buff of their own, not the one of the skill they strengthen.
        case AT_SKILL_SWELL_LIFE:
        case AT_SKILL_SWELL_LIFE_STR:
        case AT_SKILL_SWELL_LIFE_PROFICIENCY:
            if (m_iComboState == 2)
            {
                return 1;
            }
            return CastIfMissing(g_isCharacterBuff(obj, iBuffSkill == AT_SKILL_SWELL_LIFE_PROFICIENCY
                                                            ? EFFECT_GREATER_LIFE_ENHANCED
                                                            : eBuff_Life),
                                 true, false);

        case AT_SKILL_EXPANSION_OF_WIZARDRY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_SwellOfMagicPower), false, false);
        case AT_SKILL_EXPANSION_OF_WIZARDRY_STR:
            return CastIfMissing(g_isCharacterBuff(obj, EFFECT_MAGIC_CIRCLE_IMPROVED), false, false);
        case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY:
            return CastIfMissing(g_isCharacterBuff(obj, EFFECT_MAGIC_CIRCLE_ENHANCED), false, false);

        case AT_SKILL_ADD_CRITICAL:
        case AT_SKILL_ADD_CRITICAL_STR1:
        case AT_SKILL_ADD_CRITICAL_STR2:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_AddCriticalDamage), false, false);
        case AT_SKILL_ADD_CRITICAL_STR3:
            return CastIfMissing(g_isCharacterBuff(obj, EFFECT_GREATER_CRITICAL_DAMAGE_MASTERED), false, false);

        case AT_SKILL_ALICE_BERSERKER:
        case AT_SKILL_BerserkerProficiency:
        case AT_SKILL_ALICE_BERSERKER_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Berserker), false, false);

        case AT_SKILL_ALICE_THORNS:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Thorns), false, false);

        // Rage Fighter party buffs — self/party AoE, no explicit target needed.
        case AT_SKILL_ATT_UP_OURFORCES:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Att_up_Ourforces), true, false);

        case AT_SKILL_HP_UP_OURFORCES:
        case AT_SKILL_HP_UP_OURFORCES_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Hp_up_Ourforces), true, false);

        case AT_SKILL_DEF_UP_OURFORCES:
        case AT_SKILL_DEF_UP_OURFORCES_STR:
        case AT_SKILL_DEF_UP_OURFORCES_MASTERY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Def_up_Ourforces), true, false);

        default:
            return 1;
        }
    }


    int CMuHelper::ConsumePotion()
    {
        int64_t iLife = CharacterAttribute->Life;
        int64_t iLifeMax = CharacterAttribute->LifeMax;

        if (m_config.bUseHealPotion && Allowed(Feature::HealthPotion) && iLifeMax > 0 && iLife > 0)
        {
            int64_t iRemaining = (iLife * 100 + iLifeMax - 1) / iLifeMax;
            if (iRemaining <= m_config.iPotionThreshold)
            {
                int iPotionIndex = g_pMyInventory->FindHealingItemIndex();
                if (iPotionIndex != -1)
                {
                    SendRequestUse(iPotionIndex, 0);
                }
            }
        }

        return 1;
    }

    int CMuHelper::RecoverHealth()
    {
        if (!Heal())
        {
            return 0;
        }
        
        if (!DrainLife())
        {
            return 0;
        }

        if (!ConsumePotion())
        {
            return 0;
        }

        return 1;
    }

    int CMuHelper::Heal()
    {
        if (!m_config.bAutoHeal || !Allowed(Feature::AutoHeal))
        {
            return 1;
        }

        auto iHealingSkill = GetHealingSkill();
        if (iHealingSkill == AT_SKILL_UNDEFINED)
        {
            return 1;
        }

        if (m_config.bAutoHealParty && Allowed(Feature::PartySupport) && g_pPartyManager->IsPartyActive())
        {
            m_iCurrentHealPartyIndex %= PartyNumber;

            PARTY_t* pMember = &Party[m_iCurrentHealPartyIndex];
            CHARACTER* pChar = g_pPartyManager->GetPartyMemberChar(pMember);
            int iHealResult = 1;

            if (pChar != NULL)
            {
                if (pChar == Hero)
                {
                    iHealResult = HealSelf(iHealingSkill);
                }
                else if (pMember->stepHP * 10 <= m_config.iHealPartyThreshold
                    && ComputeDistanceFromTarget(pChar) <= MAX_ACTIONABLE_DISTANCE)
                {
                    iHealResult = SimulateSkill(iHealingSkill, true, pChar->Key);
                }
            }

            m_iCurrentHealPartyIndex = (m_iCurrentHealPartyIndex + 1) % PartyNumber;

            return iHealResult;
        }
        else
        {
            m_iCurrentHealPartyIndex = 0;
            return HealSelf(iHealingSkill);
        }

        return 1;
    }

    int CMuHelper::HealSelf(ActionSkillType iHealingSkill)
    {
        int64_t iLife = CharacterAttribute->Life;
        int64_t iLifeMax = CharacterAttribute->LifeMax;
        int64_t iRemaining = (iLife * 100 + iLifeMax - 1) / iLifeMax;

        if (iRemaining <= m_config.iHealThreshold)
        {
            return SimulateSkill(iHealingSkill, true, HeroKey);
        }

        return 1;
    }

    int CMuHelper::DrainLife()
    {
        if (!m_config.bUseDrainLife || !Allowed(Feature::DrainLife))
        {
            return 1;
        }

        auto iDrainLife = GetDrainLifeSkill();
        if (iDrainLife == AT_SKILL_UNDEFINED)
        {
            return 1;
        }

        int64_t iLife = CharacterAttribute->Life;
        int64_t iLifeMax = CharacterAttribute->LifeMax;
        int64_t iRemaining = (iLife * 100 + iLifeMax - 1) / iLifeMax;

        if (iRemaining <= m_config.iHealThreshold)
        {
            m_iCurrentTarget = GetNearestTarget();
            if (m_iCurrentTarget != -1)
            {
                return SimulateSkill(iDrainLife, true, m_iCurrentTarget);
            }
        }

        return 1;
    }

    int CMuHelper::RepairEquipments()
    {
        if (!m_config.bRepairItem || !Allowed(Feature::Repair))
        {
            return 1;
        }

        for (int slot = 0; slot < MAX_EQUIPMENT; ++slot)
        {
            ITEM* item = &CharacterMachine->Equipment[slot];
            if (slot == EQUIPMENT_HELPER || item->Type == -1 || GameLogic::Items::IsRepairBan(item))
            {
                continue;
            }

            const int maximum = CalcMaxDurability(item, &ItemAttribute[item->Type], item->Level);
            if (maximum <= 0 || item->Durability * 100 > maximum * DEFAULT_DURABILITY_THRESHOLD)
            {
                continue;
            }

            const auto cost = CalcSelfRepairCost(ItemValue(item, 2), item->Durability, maximum, item->Type);
            if (cost <= CharacterMachine->Gold)
            {
                const BYTE repairFlag = ParisPermissions::Current().Received ? ParisPermissions::AutomaticRepair : 1;
                SocketClient->ToGameServer()->SendRepairItemRequest(slot, repairFlag);
            }
        }

        return 1;
    }

    int CMuHelper::Attack()
    {
        if (m_iCurrentTarget == -1)
        {
            if (!m_setTargets.empty())
            {
                CleanupTargets();

                if (m_config.bLongRangeCounterAttack && Allowed(Feature::LongRangeCounterAttack))
                {
                    m_iCurrentTarget = GetFarthestAttackingTarget();
                }
                
                if (m_iCurrentTarget == -1)
                {
                    m_iCurrentTarget = GetNearestTarget();
                }
            }
            else
            {
                m_iComboState = 0;
                return 0;
            }
        }

        if (m_config.bUseCombo && Allowed(Feature::Combo) && Allowed(Feature::ConditionalSkills))
        {
            return SimulateComboAttack();
        }

        m_iCurrentSkill = SelectAttackSkill();
        if (m_iCurrentSkill > AT_SKILL_UNDEFINED)
        {
            const float fSkillDistance = gSkillManager.GetSkillDistance(m_iCurrentSkill, Hero);
            if (GameLogic::Combat::CanExecuteSkill(Hero, m_iCurrentSkill, fSkillDistance))
            {
                return SimulateAttack(m_iCurrentSkill);
            }
        }

        if (m_config.bFallbackBasicAttack && Allowed(Feature::BasicAttackFallback))
        {
            if (!Hero->Movement)
            {
                return SimulateBasicAttack(m_iCurrentTarget);
            }
        }

        return 1;
    }

    ActionSkillType CMuHelper::SelectAttackSkill()
    {
        const bool allowConditional = Allowed(Feature::ConditionalSkills);
        const size_t safeSize = std::min({m_config.aiSkill.size(), m_config.aiSkillCondition.size(), m_config.aiSkillInterval.size()});
        for (int i = 1; allowConditional && i < (int)safeSize; i++)
        {
            const int iSkillId = m_config.aiSkill[i];
            if (iSkillId <= 0 || iSkillId >= MAX_SKILLS)
            {
                continue;
            }

            if ((m_config.aiSkillCondition[i] & ON_TIMER)
                && m_config.aiSkillInterval[i] != 0
                && m_iSecondsElapsed > 0
                && m_iSecondsElapsed % m_config.aiSkillInterval[i] == 0)
            {
                return (ActionSkillType)iSkillId;
            }

            if (m_config.aiSkillCondition[i] & ON_CONDITION)
            {
                int iCount = 0;
                if (m_config.aiSkillCondition[i] & ON_MOBS_NEARBY)
                {
                    iCount = (int)m_setTargets.size();
                }
                else if (m_config.aiSkillCondition[i] & ON_MOBS_ATTACKING)
                {
                    iCount = (int)m_setTargetsAttacking.size();
                }
                else
                {
                    continue;
                }

                if (((m_config.aiSkillCondition[i] & ON_MORE_THAN_TWO_MOBS)   && iCount >= 2)
                    || ((m_config.aiSkillCondition[i] & ON_MORE_THAN_THREE_MOBS) && iCount >= 3)
                    || ((m_config.aiSkillCondition[i] & ON_MORE_THAN_FOUR_MOBS)  && iCount >= 4)
                    || ((m_config.aiSkillCondition[i] & ON_MORE_THAN_FIVE_MOBS)  && iCount >= 5))
                {
                    return (ActionSkillType)iSkillId;
                }
            }
        }

        if (m_config.aiSkill[0] > 0 && (Allowed(Feature::BasicAttackFallback)
            || !allowConditional || (m_config.aiSkill[1] == 0 && m_config.aiSkill[2] == 0)))
        {
            return (ActionSkillType)m_config.aiSkill[0];
        }

        return AT_SKILL_UNDEFINED;
    }

    int CMuHelper::SimulateComboAttack()
    {
        for (int i = 0; i < m_config.aiSkill.size(); i++)
        {
            if (m_config.aiSkill[i] == 0)
            {
                return 0;
            }
        }

        if (SimulateAttack((ActionSkillType)m_config.aiSkill[m_iComboState]))
        {
            m_iComboState = (m_iComboState + 1) % 3;
        }

        return 1;
    }

    int CMuHelper::SimulateAttack(ActionSkillType iSkill)
    {
        return SimulateSkill(iSkill, true, m_iCurrentTarget);
    }

    int CMuHelper::SimulateSkill(ActionSkillType iSkill, bool bTargetRequired, int iTarget)
    {
        const auto options = OnlineOptions(m_config);
        const auto now = GetTickCount64();
        if (options.SkillPauseMs > 0 && now < nextParisSkill) return 0;
        if (options.MovementRadius > 0 && bTargetRequired && iTarget != -1)
        {
            const auto* target = FindCharacterByKey(iTarget);
            if (!target || !WithinRoutineRadius(m_posOriginal, target->PositionX, target->PositionY, options.MovementRadius))
            {
                DeleteTarget(iTarget);
                return 0;
            }
        }
        if (m_config.iHuntingRange == 0 && bTargetRequired && iTarget != Hero->Key)
        {
            const int index = FindCharacterIndex(iTarget);
            if (index < 0 || index >= MAX_CHARACTERS_CLIENT) return 0;
            const auto* target = &CharactersClient[index];
            const float dx = (static_cast<int>(target->Object.Position[0] / TERRAIN_SCALE) + 0.5f) * TERRAIN_SCALE - Hero->Object.Position[0];
            const float dy = (static_cast<int>(target->Object.Position[1] / TERRAIN_SCALE) + 0.5f) * TERRAIN_SCALE - Hero->Object.Position[1];
            const float range = gSkillManager.GetSkillDistance(iSkill, Hero) * TERRAIN_SCALE;
            if (dx * dx + dy * dy > range * range)
            {
                DeleteTarget(iTarget);
                return 1;
            }
        }

        using GameLogic::Automation::SkillResult;

        // Players are allowed here, and must be: the helper casts its buffs and
        // heals on party members and on the hero itself. Only the plain attack
        // is monster-only, as it always was. A target that is not attackable is
        // still refused by the primitive when it is dead.
        const SkillResult result =
            GameLogic::Automation::CastSkill(iSkill, bTargetRequired, iTarget, true, m_iHuntingDistance);

        if (result == SkillResult::Cast)
            nextParisSkill = now + options.SkillPauseMs;

        if (iTarget != -1 && GameLogic::Automation::ShouldForgetTarget(result))
        {
            DeleteTarget(iTarget);
        }

        return result == SkillResult::Cast ? 1 : 0;
    }

    int CMuHelper::SimulateBasicAttack(int iTarget)
    {
        if (m_config.iHuntingRange == 0) return 1;

        using GameLogic::Automation::AttackResult;

        // No target is not a failed attack: without this the helper asks the
        // automation for object -1 and then forgets a target it never had.
        if (iTarget == -1)
        {
            return 0;
        }

        const auto pause = OnlineOptions(m_config).SkillPauseMs;
        const auto now = GetTickCount64();
        if (pause > 0 && now < nextParisSkill) return 0;

        const AttackResult result = GameLogic::Automation::AttackObject(iTarget, false, m_iHuntingDistance);
        if (result == AttackResult::Attacked) nextParisSkill = now + pause;

        if (GameLogic::Automation::ShouldForgetTarget(result))
        {
            DeleteTarget(iTarget);
        }

        return result == AttackResult::Attacked ? 1 : 0;
    }

    int CMuHelper::Regroup()
    {
        if (m_config.iHuntingRange == 0) return 1;

        if (m_config.bReturnToOriginalPosition && Allowed(Feature::ReturnToOriginalPosition)
            && m_iSecondsAway > m_config.iMaxSecondsAway)
        {
            if (!SimulateMove(m_posOriginal))
            {
                return 0;
            }

            m_iSecondsAway = 0;
            m_iComboState = 0;
            m_iCurrentTarget = -1;
        }

        return 1;
    }

    int CMuHelper::SimulateMove(POINT posMove)
    {
        const GameLogic::Automation::MoveResult result =
            GameLogic::Automation::WalkTo(static_cast<int>(posMove.x), static_cast<int>(posMove.y));

        return result == GameLogic::Automation::MoveResult::Arrived ? 1 : 0;
    }

    bool CMuHelper::HasAssignedBuffSkill()
    {
        for (int i = 0; i < m_config.aiBuff.size(); i++)
        {
            if (m_config.aiBuff[i] != 0)
            {
                return true;
            }
        }

        return false;
    }

    ActionSkillType CMuHelper::GetHealingSkill()
    {
        std::vector<ActionSkillType> aiHealingSkills =
        {
            AT_SKILL_HEALING,
            AT_SKILL_HEALING_STR,
        };

        for (int i = 0; i < aiHealingSkills.size(); i++)
        {
            int iSkillIndex = g_pSkillList->GetSkillIndex(aiHealingSkills[i]);
            if (iSkillIndex != -1)
            {
                return aiHealingSkills[i];
            }
        }

        return AT_SKILL_UNDEFINED;
    }

    bool CMuHelper::IsSelfPositionSkill(ActionSkillType iSkill)
    {
        return GameLogic::Automation::IsSelfPositionSkill(iSkill);
    }

    ActionSkillType CMuHelper::GetDrainLifeSkill()
    {
        std::vector<ActionSkillType> aiDrainLifeSkills =
        {
            AT_SKILL_ALICE_DRAINLIFE,
            AT_SKILL_ALICE_DRAINLIFE_STR
        };

        for (int i = 0; i < aiDrainLifeSkills.size(); i++)
        {
            int iSkillIndex = g_pSkillList->GetSkillIndex(aiDrainLifeSkills[i]);
            if (iSkillIndex != -1)
            {
                return aiDrainLifeSkills[i];
            }
        }

        return AT_SKILL_UNDEFINED;
    }

    int CMuHelper::ObtainItem()
    {
        const auto options = OnlineOptions(m_config);
        if (!options.Has(ParisOptions::Pickup::Enabled) || !Allowed(Feature::AutoPickup)) return 1;
        if (m_iCurrentItem == MAX_ITEMS)
        {
            m_iCurrentItem = SelectItemToObtain();
            if (m_iCurrentItem == MAX_ITEMS)
            {
                return 1;
            }
        }

        if (!ShouldObtainItem(m_iCurrentItem))
        {
            m_iCurrentItem = MAX_ITEMS;
            return 1;
        }

        const auto& position = Items[m_iCurrentItem].Object.Position;
        const int x = static_cast<int>(position[0] / TERRAIN_SCALE);
        const int y = static_cast<int>(position[1] / TERRAIN_SCALE);
        if (!WithinRoutineRadius(m_posOriginal, x, y, options.MovementRadius))
        {
            m_iCurrentItem = MAX_ITEMS;
            return 1;
        }
        if (m_config.iHuntingRange == 0)
        {
            const int distance = ComputeDistanceBetween({Hero->PositionX, Hero->PositionY}, {x, y});
            if (distance > 1) { DeleteItem(m_iCurrentItem); return 1; }
        }
        using GameLogic::Automation::PickupResult;
        const PickupResult result = GameLogic::Automation::PickUpItem(
            m_iCurrentItem, m_iObtainingDistance,
            options.Present || ParisPermissions::Current().Received || m_pickupPolicySupported.load(std::memory_order_relaxed));

        switch (result)
        {
        case PickupResult::Requested:
            // The request is out; stop tracking the drop, as before.
            DeleteItem(m_iCurrentItem);
            return 1;
        case PickupResult::Gone:
            DeleteItem(m_iCurrentItem);
            return 1;
        case PickupResult::Approaching:
        case PickupResult::NoPath:
            // Walking towards it: the helper's other work waits a frame.
            return 0;
        case PickupResult::TooFar:
        case PickupResult::Busy:
            return 1;
        }

        return 1;
    }

    bool CMuHelper::ShouldObtainItem(int iItemId)
    {
        ITEM_t* pDrop = &Items[iItemId];
        ITEM* pItem = &pDrop->Item;
        if (!pDrop->Object.Live || pItem->Type < 0 || pItem->Type >= MAX_ITEM) return false;

        const auto& rules = ParisPermissions::Current().Online;
        const auto options = ParisOptions::Read(m_config);
        const bool pickNearby = m_config.bPickAllItems && rules.Allows(Feature::PickupNearby);
        const bool pickSelected = rules.Allows(Feature::PickupSelected) && (!options.Present || m_config.bPickSelectItems);
        if (!rules.Allows(Feature::AutoPickup) || (!pickNearby && !pickSelected)) return false;

        const bool money = IsMoneyItem(pItem);
        const bool jewel = GameLogic::Items::IsJewelItem(pItem) || pItem->Type == ITEM_GEMSTONE
            || pItem->Type == ITEM_JEWEL_OF_HARMONY || pItem->Type == ITEM_LOWER_REFINE_STONE
            || pItem->Type == ITEM_HIGHER_REFINE_STONE;
        const bool ancient = IsAncientItem(pItem);
        const bool excellent = IsExcellentItem(pItem);
        const bool equipment = ItemAttribute[pItem->Type].m_byItemSlot < MAX_EQUIPMENT;
        const auto category = money ? Category::Zen : jewel ? Category::Jewels : ancient ? Category::Ancient
            : excellent ? Category::Excellent : equipment ? Category::Common : Category::Other;
        if (!rules.Allows(category)) return false;

        if (options.Present)
        {
            if (!options.Has(ParisOptions::Pickup::Enabled)) return false;
            _itemsLock.lock();
            const bool manual = manualDropsMap == gMapManager.WorldActive && manualDrops[iItemId];
            _itemsLock.unlock();
            if (manual) return rules.Allows(Feature::PickupPlayerDrops) && options.Has(ParisOptions::Pickup::Player);
            if (pickNearby) return true;
            if (!money && !jewel)
            {
                if ((options.Has(ParisOptions::Pickup::Set) && rules.Allows(Feature::PickupSet) && ancient)
                    || (options.Has(ParisOptions::Pickup::Normal) && equipment && !ancient && !excellent)
                    || (options.Has(ParisOptions::Pickup::Other) && !equipment)) return true;

                if (equipment && options.Rarities != 0)
                {
                    const auto& rarity = GameLogic::Items::Rarity::Current();
                    const int count = GameLogic::Items::Rarity::ExcellentCount(pItem->ExcellentFlags);
                    const int grade = std::min(3, count);
                    if ((options.Rarities & (1 << grade)) != 0 && rules.Allows(ParisPermissions::Rarity(grade))
                        && !rarity.Tiers[grade].Name.empty()
                        && (rarity.CategoryByItem[pItem->Type] >= 0
                            || GameLogic::Items::Progression::TierFor(pItem->Type, count) > 0)) return true;
                }
            }
        }

        if (pickSelected && ((m_config.bPickZen && money)
            || (m_config.bPickJewel && (options.Present ? jewel : GameLogic::Items::IsJewelItem(pItem)))
            || (m_config.bPickAncient && ancient)
            || (m_config.bPickExcellent && excellent)))
        {
            return true;
        }

        if (pickSelected && m_config.bPickExtraItems && rules.Allows(Feature::PickupNamed))
        {
            std::wstring strDisplayName = GetItemDisplayName(pItem);

            for (const auto& str : m_config.aExtraItems)
            {
                // "Socket 3" in the existing extra-items list means at least three sockets.
                if (str.size() == 8 && (str.compare(0, 7, L"Socket ") == 0 ||
                    str.compare(0, 7, L"socket ") == 0) && str[7] >= L'1' && str[7] <= L'5')
                {
                    if (pItem->SocketCount >= str[7] - L'0' && pItem->SocketCount <= 5)
                        return true;
                    continue;
                }
                // Check if the search keyword is in the item's display name
                if (strDisplayName.find(str) != std::wstring::npos)
                {
                    return true;
                }
            }
        }

        return pickNearby;
    }

    void CMuHelper::AddItem(int iItemId, POINT posWhere)
    {
        if (iItemId < 0 || iItemId >= MAX_ITEMS) return;
        _itemsLock.lock();
        PrepareManualDrops();
        manualDrops[iItemId] = false;
        m_setItems.insert(iItemId);
        _itemsLock.unlock();
    }

    void CMuHelper::DeleteItem(int iItemId)
    {
        _itemsLock.lock();
        m_setItems.erase(iItemId);
        if (iItemId >= 0 && iItemId < MAX_ITEMS) manualDrops[iItemId] = false;
        _itemsLock.unlock();

        if (iItemId == m_iCurrentItem)
        {
            m_iCurrentItem = MAX_ITEMS;
        }
    }

    int CMuHelper::SelectItemToObtain()
    {
        int iClosestItemId = MAX_ITEMS;
        int iMinDistance = m_config.iObtainingRange + 1;
        const int radius = OnlineOptions(m_config).MovementRadius;

        std::set<int> setItems;
        {
            _itemsLock.lock();
            setItems = m_setItems;
            _itemsLock.unlock();
        }

        for (const int& iItemId : setItems)
        {
            if (!ShouldObtainItem(iItemId))
            {
                continue;
            }

            int iItemX = (int)(Items[iItemId].Object.Position[0] / TERRAIN_SCALE);
            int iItemY = (int)(Items[iItemId].Object.Position[1] / TERRAIN_SCALE);
            if (!WithinRoutineRadius(m_posOriginal, iItemX, iItemY, radius)) continue;

            int iDistance = ComputeDistanceBetween({ Hero->PositionX, Hero->PositionY }, { iItemX, iItemY });
            if (m_config.iHuntingRange == 0 && iDistance > 1) continue;

            if (iDistance <= iMinDistance)
            {
                iMinDistance = iDistance;
                iClosestItemId = iItemId;
            }
        }

        return iClosestItemId;
    }
}

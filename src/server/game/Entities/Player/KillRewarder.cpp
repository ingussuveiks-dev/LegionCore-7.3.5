/*
 * Copyright (C) 2008-2015 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Creature.h"
#include "CreatureTextMgr.h"
#include "DraenorTormmok.h"
#include "CeremonialDrums.h"
#include "Formulas.h"
#include "GarrisonBurningBlade.h"
#include "Group.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "InstanceScript.h"
#include "KillRewarder.h"
#include "NetherstormSocretharAldor.h"
#include "HellfireCitadelAttunements.h"
#include "CleaningHouse.h"
#include "UnleashHell.h"
#include "Dozercism.h"
#include "DesolaceVortexFlight.h"
#include "AgamandExtraction.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "UnGoroObservations.h"
#include "UnGoroPylons.h"
#include "PirateAccuracy.h"
#include "PlaguelandsCaravan.h"
#include "PrimalFury.h"
#include "ScenarioMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "VashjirBattlemaiden.h"
#include "VashjirConfinement.h"
#include "VashjirWilhai.h"
#include "VermillionBattle.h"
#include "DreamgroveJourney.h"
#include "TanaanEyeOfKilrogg.h"
#include "XarilBombingRun.h"
#include "KovokRampage.h"
#include "HostileSkies.h"
#include "LeaderHozen.h"
#include "BurlapGrind.h"
#include "BarrelRoll.h"
#include "GossipDef.h"
#include "QuestData.h"

namespace
{
constexpr uint32 InterrogationQuest = PlaguelandsCaravan::Interrogation;
constexpr uint32 ScourgeSiegeEngineer = 17878;
constexpr uint32 GidwinLocation = 45845;
constexpr uint32 GidwinCaptor = 45846;
constexpr uint32 WetterThanWet = 14264;
constexpr uint32 ServantOfNeptulon = 35842;
constexpr uint32 ServantCredit = 35843;
constexpr uint32 TheldurinStory = 27713;
constexpr uint32 ObsidianDeathwarder = 125951;
constexpr uint32 ObsidianDeathwarderTracking = 48381;
constexpr uint32 AngryBlightSlime = 48319;
constexpr uint32 AngryScrubbingBubbles = 28329;
constexpr uint32 RuinsOfSouthshore = 271;

void OfferAngryScrubbingBubbles(Player& player)
{
    Quest const* quest = sQuestDataStore->GetQuestTemplate(AngryScrubbingBubbles);
    if (!quest || !player.IsAlive() || !player.CanTakeQuest(quest, false) || !player.CanAddQuest(quest, true))
        return;

    bool const autoAccept = quest->IsAutoAccept();
    if (autoAccept)
        player.AddQuestAndCheckCompletion(quest, &player);

    player.SetPopupQuestId(autoAccept ? 0 : AngryScrubbingBubbles);
    player.PlayerTalkClass->SendQuestGiverQuestDetails(quest, player.GetGUID(), true, autoAccept);
}

bool IsPrivateKlaxxiTarget(Creature const& creature)
{
    return XarilBombingRun::IsPrivateTarget(creature) || KovokRampage::IsPrivateTarget(creature);
}

bool IsPlaguewoodEngineer(Creature const& creature)
{
    auto placement = creature.GetCreatureData();
    return placement && placement->id == ScourgeSiegeEngineer && PlaguelandsCaravan::IsStation(creature, 5469);
}

void RewardInterrogation(Player& player, ObjectGuid victim, int32 previousKills)
{
    int32 const kills = player.GetQuestObjectiveData(InterrogationQuest, ScourgeSiegeEngineer);
    if (kills < 1)
        return;

    uint8 line = uint8(std::min(kills, 6) - 1);
    if (kills >= 4 && !player.GetQuestObjectiveData(InterrogationQuest, GidwinLocation))
    {
        player.KilledMonsterCredit(GidwinLocation);
        if (!player.GetQuestObjectiveData(InterrogationQuest, GidwinLocation))
            return;
        line = 3;
    }
    else if (kills >= 6 && !player.GetQuestObjectiveData(InterrogationQuest, GidwinCaptor))
    {
        player.KilledMonsterCredit(GidwinCaptor);
        if (!player.GetQuestObjectiveData(InterrogationQuest, GidwinCaptor))
            return;
        line = 5;
    }
    else if (previousKills == kills)
        return;

    if (Creature* corpse = ObjectAccessor::GetCreature(player, victim); corpse && !corpse->IsAlive())
        sCreatureTextMgr->SendChat(corpse, line, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}
}

// == KillRewarder ====================================================
// KillRewarder incapsulates logic of rewarding player upon kill with:
// * XP;
// * honor;
// * reputation;
// * kill credit (for quest objectives).
// Rewarding is initiated in two cases: when player kills unit in Unit::Kill()
// and on battlegrounds in Battleground::RewardXPAtKill().
//
// Rewarding algorithm is:
// 1. Initialize internal variables to default values.
// 2. In case when player is in group, initialize variables necessary for group calculations:
// 2.1. _count - number of alive group members within reward distance;
// 2.2. _sumLevel - sum of levels of alive group members within reward distance;
// 2.3. _maxLevel - maximum level of alive group member within reward distance;
// 2.4. _maxNotGrayMember - maximum level of alive group member within reward distance,
//      for whom victim is not gray;
// 2.5. _isFullXP - flag identifying that for all group members victim is not gray,
//      so 100% XP will be rewarded (50% otherwise).
// 3. Reward killer (and group, if necessary).
// 3.1. If killer is in group, reward group.
// 3.1.1. Initialize initial XP amount based on maximum level of group member,
//        for whom victim is not gray.
// 3.1.2. Alter group rate if group is in raid (not for battlegrounds).
// 3.1.3. Reward each group member (even dead) within reward distance (see 4. for more details).
// 3.2. Reward single killer (not group case).
// 3.2.1. Initialize initial XP amount based on killer's level.
// 3.2.2. Reward killer (see 4. for more details).
// 4. Reward player.
// 4.1. Give honor (player must be alive and not on BG).
// 4.2. Give XP.
// 4.2.1. If player is in group, adjust XP:
//        * set to 0 if player's level is more than maximum level of not gray member;
//        * cut XP in half if _isFullXP is false.
// 4.2.2. Apply auras modifying rewarded XP.
// 4.2.3. Give XP to player.
// 4.3. Give reputation (player must not be on BG).
// 4.4. Give kill credit (player must not be in group, or he must be alive or without corpse).
// 5. Credit instance encounter.
// 6. Update guild achievements.

// 1. Initialize internal variables to default values.
KillRewarder::KillRewarder(Player* killer, Unit* victim, bool isBattleGround, GuidSet* darkmoonRecipients, uint32 killingSpellId)
{
    _killer = killer;
    _victim = victim;
    // Targets in personal encounters belong to the participant.
    Creature const* creature = victim->ToCreature();
    bool const personalTarget = creature && (IsPrivateKlaxxiTarget(*creature) ||
        HostileSkies::IsPrivateKill(*creature) || LeaderHozen::IsPersonalBoss(*creature) || BurlapGrind::IsPersonalTarget(*creature));
    _group = personalTarget ? nullptr : killer->GetGroup();
    _darkmoonRecipients = darkmoonRecipients;
    _killingSpellId = killingSpellId;
    _groupRate = 1.0f;
    _maxNotGrayMember = nullptr;
    _count = 0;
    _countForRep = 0;
    _sumLevel = 0;
    _maxLevel = 0;
    _xp = 0;
    _isFullXP = false;
    _isBattleGround = isBattleGround;
    _isPvP = false;

    if (victim->IsPlayer())
        _isPvP = true;
    else if (victim->GetCharmerOrOwnerGUID().IsPlayer())
        _isPvP = !victim->IsVehicle();

    _InitGroupData();
}

inline void KillRewarder::_InitGroupData()
{
    if (!_group)
    {
        _count = 1;
        return;
    }

    // 2. In case when player is in group, initialize variables necessary for group calculations:
    for (GroupReference* itr = _group->GetFirstMember(); itr != nullptr; itr = itr->next())
        if (Player* member = itr->getSource())
            if (member->IsAtGroupRewardDistance(_victim))
            {
                ++_countForRep;
                if (!member->IsAlive())
                    continue;

                const uint8 lvl = member->getLevel();
                // 2.1. _count - number of alive group members within reward distance;
                ++_count;
                // 2.2. _sumLevel - sum of levels of alive group members within reward distance;
                _sumLevel += lvl;
                // 2.3. _maxLevel - maximum level of alive group member within reward distance;
                if (_maxLevel < lvl)
                    _maxLevel = lvl;
                // 2.4. _maxNotGrayMember - maximum level of alive group member within reward distance, for whom victim is not gray;
                uint32 grayLevel = Trinity::XP::GetGrayLevel(lvl);
                if (_victim->GetLevelForTarget(member) > grayLevel && (!_maxNotGrayMember || _maxNotGrayMember->getLevel() < lvl))
                    _maxNotGrayMember = member;
            }
    // 2.5. _isFullXP - flag identifying that for all group members victim is not gray, so 100% XP will be rewarded (50% otherwise).
    _isFullXP = _maxNotGrayMember && (_maxLevel == _maxNotGrayMember->getLevel());
}

inline void KillRewarder::_InitXP(Player* player)
{
    // Get initial value of XP for kill.
    // XP is given:
    // * on battlegrounds;
    // * otherwise, not in PvP;
    // * not if killer is on vehicle.
    if (_isBattleGround || (!_isPvP && !_killer->GetVehicle()))
        _xp = Trinity::XP::Gain(player, _victim);
}

inline bool KillRewarder::_RewardHonor(Player* player)
{
    return player->IsAlive() && player->RewardHonor(_victim, _count, -1, true);
}

inline bool KillRewarder::_RewardXP(Player* player, float rate)
{
    uint32 xp(_xp);
    if (_group)
    {
        // 4.2.1. If player is in group, adjust XP:
        //        * set to 0 if player's level is more than maximum level of not gray member;
        //        * cut XP in half if _isFullXP is false.
        if (_maxNotGrayMember && player->IsAlive() &&
            _maxNotGrayMember->getLevel() >= player->getLevel())
            xp = _isFullXP ?
            uint32(xp * rate) :             // Reward FULL XP if all group members are not gray.
            uint32(xp * rate / 2) + 1;      // Reward only HALF of XP if some of group members are gray.
        else
            xp = 0;
    }
    if (xp)
    {
        xp *= player->GetTotalAuraMultiplier(SPELL_AURA_MOD_XP_PCT);
        xp *= player->GetTotalAuraMultiplierByMiscValue(SPELL_AURA_MOD_XP_FROM_CREATURE_TYPE, int32(_victim->GetCreatureType()));

        // 4.2.3. Give XP to player.
        // player->GiveXP(xp, _victim, _groupRate);
        float groupRate = _groupRate;
        ObjectGuid victimGuid = _victim ? _victim->GetGUID() : ObjectGuid::Empty;
        player->AddDelayedEvent(50, [=]() -> void
        {
            if (Unit* target = ObjectAccessor::GetUnit(*player, victimGuid))
                player->GiveXP(xp, target, groupRate);
            else
                player->GiveXP(xp, nullptr, groupRate);
        });
    }
    return xp != 0;
}

void KillRewarder::_RewardDarkmoonTrophy(Player* player)
{
    if (!_darkmoonRecipients || !player->IsAlive() || player->GetQuestStatus(29433) != QUEST_STATUS_INCOMPLETE)
        return;

    Item* guideItem = player->GetItemByEntry(71634);
    if (!guideItem)
        return;

    AuraEffect const* guide = player->GetAuraEffect(100775, EFFECT_0);
    if (!guide)
    {
        // The normal carried-item aura can be lost on death while the guide remains in the bags.
        player->CastSpell(player, 100775, true, guideItem);
        guide = player->GetAuraEffect(100775, EFFECT_0);
    }
    if (!guide || !_darkmoonRecipients->insert(player->GetGUID()).second)
        return;

    if (SpellInfo const* trophy = sSpellMgr->GetSpellInfo(100776))
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(player);
        TriggerCastData trigger;
        trigger.triggerFlags = TRIGGERED_FULL_MASK;
        trigger.triggeredByAura = guide;
        trigger.questKillReward = 29433;
        player->CastSpell(targets, trophy, nullptr, trigger);
    }
}

inline void KillRewarder::_RewardReputation(Player* player, float rate)
{
    // 4.3. Give reputation (player must not be on BG).
    // Even dead players and corpses are rewarded.
    if (Creature* creature = _victim->ToCreature())
        if (uint32 questId = creature->GetTrackingQuestID())
            if(player->IsQuestRewarded(questId))
                return;

    player->RewardReputation(_victim, rate, _killer == player);
}

static bool CanCaptureVashjirDefiler(Player& recipient, Creature const& victim)
{
    using namespace VashjirConfinement;
    if (!IsDefiler(victim.GetEntry()) || victim.GetMapId() != MapId ||
        recipient.GetQuestStatus(VashjirConfinement::Quest) != QUEST_STATUS_INCOMPLETE || !recipient.InSamePhase(&victim) ||
        !recipient.IsAtGroupRewardDistance(&victim))
        return false;

    std::list<Creature*> totems;
    victim.GetCreatureListWithEntryInGrid(totems, VashjirConfinement::Totem, Radius);
    return std::any_of(totems.begin(), totems.end(), [&](Creature const* totem)
    {
        auto const* summon = totem->ToTempSummon();
        if (!summon || !summon->IsAlive() || summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonSpell ||
            !summon->InSamePhase(&victim) || !summon->IsWithinDistInMap(&victim, Radius))
            return false;
        auto* owner = summon->GetSummoner();
        auto* player = owner ? owner->ToPlayer() : nullptr;
        auto const scope = summon->GetQuestObjectScope().lock();
        return player && player->IsAlive() && player->GetQuestStatus(VashjirConfinement::Quest) == QUEST_STATUS_INCOMPLETE &&
            (player == &recipient || (recipient.GetGroup() && recipient.GetGroup() == player->GetGroup() &&
                player->IsAtGroupRewardDistance(&victim))) && scope && !scope->Cancelled && scope->Owner == player->GetGUID() &&
            scope->CancellationReceipt() == player->GetQuestCancellationReceipt(VashjirConfinement::Quest);
    });
}

inline void KillRewarder::_RewardKillCredit(Player* player, bool earnedXP)
{
    // 4.4. Give kill credit (player must not be in group, or he must be alive or without corpse).
    if (!_group || player->IsAlive() || !player->GetCorpse())
        if (Creature* creature = _victim->ToCreature())
        {
            ObjectGuid victimGuid = creature->GetGUID();
            uint32 victimEntry = creature->GetEntry();
            namespace AldorSocrethar = NetherstormSocretharAldor;
            auto aldorSocrethar = victimEntry == AldorSocrethar::Socrethar && creature->GetMapId() == AldorSocrethar::MapId &&
                creature->GetDBTableGUIDLow() == AldorSocrethar::BossSpawn && player->InSamePhase(creature) &&
                player->GetQuestStatus(AldorSocrethar::Quest) == QUEST_STATUS_INCOMPLETE ?
                player->GetQuestCancellationReceipt(AldorSocrethar::Quest) : nullptr;
            auto confinementReceipt = CanCaptureVashjirDefiler(*player, *creature)
                ? player->GetQuestCancellationReceipt(VashjirConfinement::Quest) : nullptr;
            uint32 const wilhaiTentacle = victimEntry == VashjirWilhai::Shrunken && creature->GetMapId() == VashjirWilhai::MapId &&
                creature->GetCreatureData() && creature->GetCreatureData()->id == VashjirWilhai::Tentacle && player->InSamePhase(creature)
                ? VashjirWilhai::TentacleBit(creature->GetDBTableGUIDLow()) : 0;
            auto wilhaiReceipt = wilhaiTentacle && player->GetQuestStatus(VashjirWilhai::QuestId) == QUEST_STATUS_INCOMPLETE
                ? player->GetQuestCancellationReceipt(VashjirWilhai::QuestId) : nullptr;
            bool const vermillionDeath = VermillionBattle::IsBattleEnemy(creature);
            if (vermillionDeath && (!VermillionBattle::HasActiveQuest(*player) || !VermillionBattle::RideOf(*player) ||
                !player->InSamePhase(creature)))
                return;
            auto vermillionReceipt = vermillionDeath ? player->GetQuestCancellationReceipt(VermillionBattle::QuestId) : nullptr;
            // A Stolen Heart credits the completed escape movement instead of death.
            if (GarrisonBurningBlade::GetAzukaQuest(*creature))
                return;
            uint32 const garrisonBattle = GarrisonBurningBlade::GetGuardQuest(*creature);
            if (garrisonBattle && (!GarrisonBurningBlade::OwnsGarrison(*player) || player != _killer ||
                player->GetMap() != creature->GetMap() || player->GetQuestStatus(garrisonBattle) != QUEST_STATUS_INCOMPLETE))
                return;
            auto garrisonBattleReceipt = garrisonBattle ? player->GetQuestCancellationReceipt(garrisonBattle) : nullptr;
            bool const primalBoss = PrimalFury::IsBoss(*creature, PrimalFury::Gorgorek) || PrimalFury::IsBoss(*creature, PrimalFury::Azuka);
            uint32 const primalQuest = primalBoss ? PrimalFury::For(*player).Quest : 0;
            auto primalReceipt = primalQuest && PrimalFury::CanFight(*player, victimEntry) ? player->GetQuestCancellationReceipt(primalQuest) : nullptr;
            auto drumReceipt = CeremonialDrums::IsQuestDrumtaker(creature) && CeremonialDrums::NeedsSmallDrum(*player) &&
                player->InSamePhase(creature) ? player->GetQuestCancellationReceipt(CeremonialDrums::QuestId) : nullptr;
            bool const ritualEye = victimEntry == TanaanEyeOfKilrogg::Eye && creature->GetMapId() == TanaanEyeOfKilrogg::MapId;
            if (ritualEye && (player != _killer || !creature->HasQuestObjectScope() ||
                !creature->CanTargetQuestObject(player) || !TanaanEyeOfKilrogg::HasEye(*player)))
                return;
            auto ritualReceipt = ritualEye ? player->GetQuestCancellationReceipt(TanaanEyeOfKilrogg::QuestId) : nullptr;
            bool const dreamwayBlight = victimEntry == DreamgroveJourney::NightmareBlight &&
                creature->GetMapId() == DreamgroveJourney::Dreamway && creature->HasQuestObjectScope();
            if (dreamwayBlight && (player != _killer || !creature->CanTargetQuestObject(player) ||
                player->GetQuestStatus(DreamgroveJourney::QuestId) != QUEST_STATUS_INCOMPLETE ||
                !player->GetQuestObjectiveData(DreamgroveJourney::QuestId, DreamgroveJourney::EscortGuide)))
                return;
            auto dreamwayReceipt = dreamwayBlight ? player->GetQuestCancellationReceipt(DreamgroveJourney::QuestId) : nullptr;
            bool const klaxxiTarget = IsPrivateKlaxxiTarget(*creature);
            auto* klaxxiRide = klaxxiTarget ? player->GetVehicleCreatureBase() : nullptr;
            uint32 const klaxxiQuest = KovokRampage::IsRide(klaxxiRide) ? KovokRampage::QuestId : XarilBombingRun::FlightQuest(klaxxiRide);
            if (klaxxiTarget && (player != _killer || !klaxxiQuest || klaxxiRide->GetGUID() != creature->GetCreatorGUID() ||
                !creature->CanTargetQuestObject(player) || creature->GetQuestObjectScope().lock() != klaxxiRide->GetQuestObjectScope().lock() ||
                player->GetQuestStatus(klaxxiQuest) != QUEST_STATUS_INCOMPLETE))
                return;
            auto klaxxiReceipt = klaxxiQuest ? player->GetQuestCancellationReceipt(klaxxiQuest) : nullptr;
            ObjectGuid const klaxxiVehicle = klaxxiRide ? klaxxiRide->GetGUID() : ObjectGuid::Empty;
            uint32 personalQuest = 0;
            bool const burlapTarget = BurlapGrind::IsPersonalTarget(*creature);
            auto* kota = burlapTarget ? player->GetVehicleCreatureBase() : nullptr;
            if (HostileSkies::IsPrivateKill(*creature))
                personalQuest = victimEntry == HostileSkies::Swarmer ? HostileSkies::Gallery : HostileSkies::Canyon;
            else if (LeaderHozen::IsPersonalBoss(*creature))
                personalQuest = LeaderHozen::QuestId;
            else if (creature->GetMapId() == CleaningHouse::MapId && creature->HasQuestObjectScope() &&
                (victimEntry == CleaningHouse::Eddy || victimEntry == CleaningHouse::Jooga || victimEntry == CleaningHouse::Alemental))
                personalQuest = CleaningHouse::QuestId;
            else if (creature->GetMapId() == UnleashHell::MapId && creature->HasQuestObjectScope() &&
                (victimEntry == UnleashHell::Grunt || victimEntry == UnleashHell::Shredder))
                personalQuest = UnleashHell::QuestId;
            else if (burlapTarget)
            {
                if (!BurlapGrind::IsRide(kota) || !player->HasAura(BurlapGrind::BeginRide) ||
                    kota->GetQuestObjectScope().lock() != creature->GetQuestObjectScope().lock())
                    return;
                personalQuest = kota->GetCustomData();
            }
            if (personalQuest && (player != _killer || !creature->CanTargetQuestObject(player) ||
                player->GetQuestStatus(personalQuest) != QUEST_STATUS_INCOMPLETE))
                return;
            auto personalReceipt = personalQuest ? player->GetQuestCancellationReceipt(personalQuest) : nullptr;
            uint32 const visionQuest = VashjirBattlemaiden::VisionKillQuest(*creature);
            if (visionQuest && (!VashjirBattlemaiden::GetBattlemaidenForKill(*_killer, visionQuest) ||
                !VashjirBattlemaiden::GetBattlemaidenForKill(*player, visionQuest) || !player->InSamePhase(creature) ||
                player->GetQuestStatus(visionQuest) != QUEST_STATUS_INCOMPLETE))
                return;
            auto visionReceipt = visionQuest ? player->GetQuestCancellationReceipt(visionQuest) : nullptr;
            auto storySummon = (victimEntry == 46467 || victimEntry == 46471) && creature->GetMapId() == 0 &&
                creature->HasQuestObjectScope() ? creature->ToTempSummon() : nullptr;
            auto narrator = storySummon ? storySummon->GetSummoner() : nullptr;
            bool const theldurinEnemy = narrator && narrator->GetEntry() == 46466;
            if (theldurinEnemy && (_killer != player || !creature->CanTargetQuestObject(player)))
                return;
            auto theldurinReceipt = theldurinEnemy ? player->GetQuestCancellationReceipt(TheldurinStory) : nullptr;
            CreatureData const* placement = creature->GetCreatureData();
            bool const offerScrubbingBubbles = victimEntry == AngryBlightSlime && placement &&
                placement->id == AngryBlightSlime && placement->areaId == RuinsOfSouthshore && creature->GetMapId() == 0 &&
                player->GetTeam() == HORDE && player->GetQuestStatus(AngryScrubbingBubbles) == QUEST_STATUS_NONE &&
                player->InSamePhase(creature) && player->IsAtGroupRewardDistance(creature);
            // Vignette 2055 uses native condition 51441, which checks this hidden quest's completion bit.
            bool const trackDeathwarder = victimEntry == ObsidianDeathwarder && creature->GetMapId() == 1220 &&
                creature->GetDBTableGUIDLow() == 25310150 && player->getLevel() >= 110 && player->InSamePhase(creature) &&
                player->IsAtGroupRewardDistance(creature) && !player->GetQuestRewardStatus(ObsidianDeathwarderTracking);
            bool const slitherbladeServant = victimEntry == ServantOfNeptulon && creature->GetMapId() == 1 &&
                placement && placement->id == ServantOfNeptulon && placement->zoneId == 405;
            auto slitherbladeReceipt = slitherbladeServant && player->IsAlive() && player->InSamePhase(creature) &&
                player->GetQuestStatus(WetterThanWet) == QUEST_STATUS_INCOMPLETE && player->HasAura(68121) &&
                (player->HasAura(68086) || player->HasAura(68165)) ? player->GetQuestCancellationReceipt(WetterThanWet) : nullptr;
            namespace Observation = UnGoroObservations;
            auto bloodpetalReceipt = Observation::IsBloodpetal(victimEntry) && placement &&
                creature->GetMapId() == UnGoroPylons::MapId && creature->GetAreaId() == Observation::BloodpetalArea &&
                player->GetAreaId() == Observation::BloodpetalArea && player->InSamePhase(creature) && player->IsAlive() &&
                player->GetQuestStatus(Observation::QuestId) == QUEST_STATUS_INCOMPLETE &&
                !player->GetQuestObjectiveData(Observation::QuestId, Observation::BloodpetalCredit) &&
                player->HasAura(Observation::Bloodpetal) && player->HasAura(Observation::BloodpetalTravel) ?
                player->GetQuestCancellationReceipt(Observation::QuestId) : nullptr;
            bool const shadowRazuun = victimEntry == 72793 && creature->GetMapId() == 1116 && creature->GetDBTableGUIDLow() == 307870;
            auto shadowReceipt = shadowRazuun && player->InSamePhase(creature) &&
                player->GetQuestStatus(33116) == QUEST_STATUS_INCOMPLETE && player->GetQuestObjectiveData(33116, 73857) ?
                player->GetQuestCancellationReceipt(33116) : nullptr;
            bool const vortexTarget = DesolaceVortexFlight::IsTarget(creature, DesolaceVortexFlight::Defender) ||
                DesolaceVortexFlight::IsTarget(creature, DesolaceVortexFlight::Merchant);
            auto vortexReceipt = vortexTarget && player->IsAlive() && player->InSamePhase(creature) &&
                DesolaceVortexFlight::GetRider(_killer->GetVehicleBase()) == _killer &&
                DesolaceVortexFlight::GetRider(player->GetVehicleBase()) == player ?
                player->GetQuestCancellationReceipt(DesolaceVortexFlight::Quest) : nullptr;
            auto sfgReceipt = _killingSpellId == 69743 && victimEntry == 36868 &&
                player->GetQuestStatus(14472) == QUEST_STATUS_INCOMPLETE ? player->GetQuestCancellationReceipt(14472) : nullptr;
            bool ritualDozer = victimEntry == Dozercism::Dozer && Dozercism::IsEncounterActor(creature);
            auto dozerReceipt = ritualDozer && Dozercism::CanParticipate(*creature, player) ?
                player->GetQuestCancellationReceipt(Dozercism::Quest) : nullptr;
            bool const extractionShadow = victimEntry == AgamandExtraction::Shadow && creature->GetMapId() == 0 && creature->HasQuestObjectScope();
            auto extractionReceipt = extractionShadow && AgamandExtraction::IsParticipant(*creature, _killer) &&
                AgamandExtraction::IsParticipant(*creature, player) ? player->GetQuestCancellationReceipt(AgamandExtraction::QuestId) : nullptr;

            bool const rowboat = victimEntry == PirateAccuracy::Rowboat;
            uint32 circleQuest = 0;
            if (rowboat && _killingSpellId == PirateAccuracy::FireImpact && _killer == player)
                if (Unit* cannon = player->GetVehicleBase(); PirateAccuracy::CannonRider(cannon, true) == player &&
                    PirateAccuracy::IsOwnRowboat(*creature, *cannon->GetVehicleBase()))
                    circleQuest = PirateAccuracy::GetCircleQuest(*player);
            auto circleReceipt = circleQuest ? player->GetQuestCancellationReceipt(circleQuest) : nullptr;
            bool const kegDeath = (_killingSpellId == BarrelRoll::Detonation || _killingSpellId == BarrelRoll::FireTrail) &&
                BarrelRoll::IsBattleUnit(*creature);
            auto kegReceipt = kegDeath && player->GetQuestStatus(BarrelRoll::QuestId) == QUEST_STATUS_INCOMPLETE &&
                player->InSamePhase(creature) ? player->GetQuestCancellationReceipt(BarrelRoll::QuestId) : nullptr;
            bool const engineer = victimEntry == ScourgeSiegeEngineer && IsPlaguewoodEngineer(*creature);
            auto interrogationReceipt = engineer && player->GetQuestStatus(InterrogationQuest) == QUEST_STATUS_INCOMPLETE ?
                player->GetQuestCancellationReceipt(InterrogationQuest) : nullptr;

            namespace SwordQuest = DraenorTormmok::SwordQuest;
            uint32 const swordQuest = player->GetTeam() == ALLIANCE ? SwordQuest::AllianceQuest : SwordQuest::HordeQuest;
            bool const killedVizier = victimEntry == SwordQuest::Vizier && creature->GetMapId() == MAP_DRAENOR &&
                creature->GetDBTableGUIDLow() == SwordQuest::VizierSpawn && player->InSamePhase(creature);
            auto swordAttempt = killedVizier && player->GetQuestStatus(swordQuest) == QUEST_STATUS_INCOMPLETE &&
                !player->GetQuestObjectiveData(swordQuest, SwordQuest::Vizier) ? player->GetQuestCancellationReceipt(swordQuest) : nullptr;
            bool const tormmokReputation = earnedXP && creature->GetMapId() == MAP_DRAENOR && !creature->IsReputationGainDisabled();
            ObjectGuid tormmok;
            if ((tormmokReputation || swordAttempt) && player->IsAlive() &&
                player->GetQuestRewardStatus(DraenorTormmok::TrackingQuest))
                if (auto* bodyguard = DraenorTormmok::FindFieldActor(*player); bodyguard && bodyguard->IsWithinDistInMap(creature, 60.f))
                    tormmok = bodyguard->GetGUID();

            player->AddDelayedEvent(50, [=]() -> void
            {
                if (confinementReceipt && !confinementReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(VashjirConfinement::Quest) == confinementReceipt)
                    player->KilledMonsterCredit(VashjirConfinement::Capture);
                if (wilhaiReceipt && !wilhaiReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(VashjirWilhai::QuestId) == wilhaiReceipt)
                {
                    if (auto* progress = player->getQuestStatus(VashjirWilhai::QuestId);
                        progress && progress->Status == QUEST_STATUS_INCOMPLETE && !(progress->SavedScriptData & wilhaiTentacle))
                    {
                        progress->SavedScriptData |= wilhaiTentacle;
                        player->SetQuestStatus(VashjirWilhai::QuestId, QUEST_STATUS_INCOMPLETE);
                        if ((progress->SavedScriptData & VashjirWilhai::AllTentacles) == VashjirWilhai::AllTentacles)
                            if (auto* captive = player->FindNearestCreature(VashjirWilhai::Wilhai, VashjirWilhai::ReleaseRange);
                                captive && captive->GetDBTableGUIDLow() == VashjirWilhai::WilhaiSpawn && captive->IsAIEnabled)
                                captive->AI()->SetGUID(player->GetGUID(), VashjirWilhai::ReleaseRequest);
                    }
                }
                if (vermillionDeath && (!vermillionReceipt || vermillionReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(VermillionBattle::QuestId) != vermillionReceipt))
                    return;
                if (garrisonBattle && (!garrisonBattleReceipt || garrisonBattleReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(garrisonBattle) != garrisonBattleReceipt))
                    return;
                if (primalBoss && (!primalReceipt || primalReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(primalQuest) != primalReceipt))
                    return;
                if (ritualEye && (!ritualReceipt || ritualReceipt->load(std::memory_order_acquire) ||
                    !TanaanEyeOfKilrogg::HasEye(*player) || player->GetQuestCancellationReceipt(TanaanEyeOfKilrogg::QuestId) != ritualReceipt))
                    return;
                if (dreamwayBlight && (!dreamwayReceipt || dreamwayReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(DreamgroveJourney::QuestId) != dreamwayReceipt))
                    return;
                if (klaxxiTarget && (!klaxxiReceipt || klaxxiReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(klaxxiQuest) != klaxxiReceipt || !player->GetVehicleBase() ||
                    player->GetVehicleBase()->GetGUID() != klaxxiVehicle))
                    return;
                if (personalQuest && (!personalReceipt || personalReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(personalQuest) != personalReceipt))
                    return;
                if (burlapTarget && (!BurlapGrind::IsRide(player->GetVehicleCreatureBase()) ||
                    player->GetVehicleCreatureBase()->GetCustomData() != personalQuest))
                    return;
                if (visionQuest && (!visionReceipt || visionReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(visionQuest) != visionReceipt))
                    return;
                if (theldurinEnemy && (!theldurinReceipt || theldurinReceipt->load(std::memory_order_acquire) ||
                    player->GetQuestCancellationReceipt(TheldurinStory) != theldurinReceipt))
                    return;
                if (ritualDozer && (!dozerReceipt || dozerReceipt->load(std::memory_order_acquire)))
                    return;
                if (extractionShadow && (!extractionReceipt || extractionReceipt->load(std::memory_order_acquire)))
                    return;
                bool const sunkByCannon = circleReceipt && !circleReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(circleQuest) == circleReceipt;
                bool const interrogationPending = engineer && player->GetQuestStatus(InterrogationQuest) == QUEST_STATUS_INCOMPLETE;
                bool const sameInterrogation = interrogationPending && interrogationReceipt &&
                    !interrogationReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(InterrogationQuest) == interrogationReceipt;
                int32 const previousEngineerKills = sameInterrogation ?
                    player->GetQuestObjectiveData(InterrogationQuest, ScourgeSiegeEngineer) : 0;
                // Death credit belongs to this confirmed kill. Its corpse may
                // already have left the map before the player queue is pumped.
                bool const eligibleVortexDeath = !vortexTarget || (vortexReceipt && !vortexReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(DesolaceVortexFlight::Quest) == vortexReceipt);
                // Razuun's native group reward follows each recipient's trap on the same accepted quest.
                bool const eligibleShadowDeath = !shadowRazuun || (shadowReceipt && !shadowReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(33116) == shadowReceipt);
                bool const eligibleKegDeath = !kegDeath || (kegReceipt && !kegReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(BarrelRoll::QuestId) == kegReceipt);
                bool const awaitingSwordCredit = tormmok && swordAttempt && !swordAttempt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(swordQuest) == swordAttempt &&
                    !player->GetQuestObjectiveData(swordQuest, SwordQuest::Vizier);
                if ((!interrogationPending || sameInterrogation) && eligibleVortexDeath && eligibleShadowDeath && eligibleKegDeath)
                    if (CreatureTemplate const* victimTemplate = sObjectMgr->GetCreatureTemplate(victimEntry))
                        player->KilledMonster(victimTemplate, victimGuid,
                            sunkByCannon ? PirateAccuracy::FireImpact :
                            (sfgReceipt && !sfgReceipt->load(std::memory_order_acquire) ? 69743 : 0));

                // This quest also requires a terminal event. Consume it only after the native kill objective.
                if (aldorSocrethar && !aldorSocrethar->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(AldorSocrethar::Quest) == aldorSocrethar &&
                    player->GetQuestStatus(AldorSocrethar::Quest) == QUEST_STATUS_INCOMPLETE &&
                    player->GetQuestObjectiveData(AldorSocrethar::Quest, AldorSocrethar::Socrethar) == 1)
                {
                    player->CompleteQuest(AldorSocrethar::Quest);
                    if (player->GetQuestStatus(AldorSocrethar::Quest) == QUEST_STATUS_COMPLETE)
                        if (Quest const* quest = sQuestDataStore->GetQuestTemplate(AldorSocrethar::Quest))
                            player->SendQuestComplete(quest);
                }

                if (awaitingSwordCredit && player->IsAlive() && player->GetQuestObjectiveData(swordQuest, SwordQuest::Vizier))
                    if (auto* bodyguard = DraenorTormmok::FindFieldActor(*player); bodyguard && bodyguard->GetGUID() == tormmok)
                        sCreatureTextMgr->SendChat(bodyguard, SwordQuest::RecoverSwordText, player->GetGUID(),
                            CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);

                // The first eligible kill opens the quest. Only subsequent kills are objectives.
                if (offerScrubbingBubbles && player->GetMapId() == 0 && player->GetAreaId() == RuinsOfSouthshore)
                    OfferAngryScrubbingBubbles(*player);

                if (sameInterrogation)
                    RewardInterrogation(*player, victimGuid, previousEngineerKills);

                // This is the native loot-eligible player/group dispatch. The
                // disguise belongs to each recipient at the time of the death.
                if (slitherbladeReceipt && !slitherbladeReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestStatus(WetterThanWet) == QUEST_STATUS_INCOMPLETE &&
                    player->GetQuestCancellationReceipt(WetterThanWet) == slitherbladeReceipt)
                    player->KilledMonsterCredit(ServantCredit);

                if (bloodpetalReceipt && !bloodpetalReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(Observation::QuestId) == bloodpetalReceipt &&
                    !player->GetQuestObjectiveData(Observation::QuestId, Observation::BloodpetalCredit))
                {
                    player->KilledMonsterCredit(Observation::BloodpetalCredit, ObjectGuid::Empty, Observation::BloodpetalCompleteEffect);
                    if (player->GetQuestObjectiveData(Observation::QuestId, Observation::BloodpetalCredit) && player->HasAura(Observation::Bloodpetal))
                        player->CastSpell(player, Observation::BloodpetalCompleteEffect, true);
                }

                if (trackDeathwarder && !player->GetQuestRewardStatus(ObsidianDeathwarderTracking))
                    player->CompleteQuest(ObsidianDeathwarderTracking);

                if (Creature* target = ObjectAccessor::GetCreature(*player, victimGuid))
                {
                    if (tormmokReputation && tormmok && !target->IsAlive() && !target->IsPlayerRewarded(player->GetGUID()))
                        if (auto* bodyguard = DraenorTormmok::FindFieldActor(*player); bodyguard && bodyguard->GetGUID() == tormmok)
                            if (auto const* faction = sFactionStore.LookupEntry(DraenorTormmok::ReputationFaction))
                            {
                                int32 const standing = player->GetReputationMgr().GetReputation(faction);
                                if (standing < DraenorTormmok::MaximumReputation)
                                    player->GetReputationMgr().SetReputation(faction,
                                        std::min(DraenorTormmok::MaximumReputation, standing + DraenorTormmok::ReputationPerKill));
                            }
                    if (drumReceipt && !drumReceipt->load(std::memory_order_acquire) &&
                        CeremonialDrums::NeedsSmallDrum(*player) && player->InSamePhase(target) &&
                        player->GetQuestCancellationReceipt(CeremonialDrums::QuestId) == drumReceipt && !target->IsAlive())
                        player->CastSpell(target, CeremonialDrums::SummonDrum, true);
                    target->AddRewardPlayer(player->GetGUID());
                }
            });
        }
}

void KillRewarder::_RewardPlayer(Player* player, bool isDungeon)
{
    // 4. Reward player.
    bool earnedHonor = false;
    if (!_isBattleGround)
    {
        // 4.1. Give honor (player must be alive and not on BG).
        earnedHonor = _RewardHonor(player);
        // 4.1.1 Send player killcredit for quests with PlayerSlain
        if (_victim->IsPlayer())
            player->KilledPlayerCredit();
    }

    // Give XP only in PvE or in battlegrounds. Give reputation and kill credit only in PvE.
    bool canRewardXP = !_isPvP || _isBattleGround;
    float rate = canRewardXP && _group ? _groupRate * float(player->getLevel()) / _sumLevel : 1.0f;
    bool earnedXP = canRewardXP && _xp && _RewardXP(player, rate);
    if (earnedXP || earnedHonor)
        _RewardDarkmoonTrophy(player);

    if (canRewardXP && !_isBattleGround)
    {
        if (Creature* creature = _victim->ToCreature())
            if (creature->IsPlayerRewarded(player->GetGUID()))
                return;

        _RewardReputation(player, isDungeon ? 1.0f : rate);
        _RewardKillCredit(player, earnedXP);

        if (Creature const* boss = _victim->ToCreature(); boss && boss->IsDungeonBoss() && boss->GetMapId() == HellfireCitadelAttunements::MapId)
            player->RewardHellfireCitadelQuestItem(*boss);
    }
}

void KillRewarder::_RewardGroup()
{
    if (_maxLevel)
    {
        if (_maxNotGrayMember)
            // 3.1.1. Initialize initial XP amount based on maximum level of group member, for whom victim is not gray.
            _InitXP(_maxNotGrayMember);

        // To avoid unnecessary calculations and calls, proceed only if XP is not ZERO or player is not on battleground (battleground rewards only XP, that's why).
        if (!_isBattleGround || _xp)
        {
            const bool isDungeon = !_isPvP && sMapStore.LookupEntry(_killer->GetMapId())->IsDungeon();
            if (!_isBattleGround)
                // 3.1.2. Alter group rate if group is in raid (not for battlegrounds).
                _groupRate = Trinity::XP::xp_in_group_rate(_countForRep, !_isPvP && sMapStore.LookupEntry(_killer->GetMapId())->IsRaid() && _group->isRaidGroup());

            // 3.1.3. Reward each group member (even dead or corpse) within reward distance.
            for (GroupReference* itr = _group->GetFirstMember(); itr != nullptr; itr = itr->next())
                if (Player* member = itr->getSource())
                    if (member->IsAtGroupRewardDistance(_victim) && member->CanContact())
                        _RewardPlayer(member, isDungeon);
        }
    }
}

void KillRewarder::Reward()
{
    // 3. Reward killer (and group, if necessary).
    if (_group)
        _RewardGroup(); // 3.1. If killer is in group, reward group.
    else
    {
        // 3.2. Reward single killer (not group case).
        // 3.2.1. Initialize initial XP amount based on killer's level.
        _InitXP(_killer);
        // To avoid unnecessary calculations and calls,
        // proceed only if XP is not ZERO or player is not on battleground
        // (battleground rewards only XP, that's why).
        if (!_isBattleGround || _xp)
            _RewardPlayer(_killer, false); // 3.2.2. Reward killer.
    }

    // 5. Credit instance encounter.
    // 6. Update guild achievements.
    if (Creature* victim = _victim->ToCreature())
    {
        if (victim->IsDungeonBoss())
            if (Map* instance = _victim->GetMap())
                instance->UpdateEncounterState(ENCOUNTER_CREDIT_KILL_CREATURE, _victim->GetEntry(), _victim, _killer);

        if (Guild* guild = sGuildMgr->GetGuildById(_killer->GetGuildId()))
            guild->UpdateAchievementCriteria(CRITERIA_TYPE_KILL_CREATURE, victim->GetEntry(), 1, 0, victim, _killer);

        if (Map* instance = _victim->GetMap())
            if (uint32 instanceId =  instance->GetInstanceId())
                if (Scenario* progress = sScenarioMgr->GetScenario(instanceId))
                    progress->UpdateAchievementCriteria(CRITERIA_TYPE_KILL_CREATURE, victim->GetEntry(), 1, 0, victim, _killer);
    }
}

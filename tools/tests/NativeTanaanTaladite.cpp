#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipDef.h"
#include "Group.h"
#include "TemporarySummon.h"

void AddSC_wod_tanaan_jungle();

struct TaladiteGroupFlags
{
    using Type = GroupFlags Group::*;
    friend Type Access(TaladiteGroupFlags);
};
template struct FixtureAccess<TaladiteGroupFlags, &Group::m_groupFlags>;

namespace
{
constexpr uint32 Tanaan = 1464, Mastery = 39176, Repair = 39177;
constexpr uint32 Chakkis = 94686, Ruined = 94605, Repaired = 94690, Credit = 94689;
constexpr uint32 RepairSpell = 187666, Crystals = 823;
constexpr uint64 ChakkisSpawn = 297761, RuinedSpawn = 910970;

void LoadTaladite(bool baseline)
{
    LoadBarrensQuests(
#include "NativeTanaanTaladite.inc"
        , 4);
    auto addons = WorldDatabase.Query("SELECT ID, MaxLevel, AllowableClasses, SourceSpellID, PrevQuestID, NextQuestID, "
        "ExclusiveGroup, RewardMailTemplateID, RewardMailDelay, RequiredSkillID, RequiredSkillPoints, RequiredMinRepFaction, "
        "RequiredMaxRepFaction, RequiredMinRepValue, RequiredMaxRepValue, ProvidedItemCount, SpecialFlags, RewardMailTitle "
        "FROM quest_template_addon WHERE ID IN(39176,39177)");
    Require(addons && addons->GetRowCount() == 2, "Taladite quest addons are missing");
    do
    {
        auto fields = addons->Fetch();
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (quest->Id == Repair)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(297761,910970)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39175,39176,39177,39195)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(39175,39176,39177,39195)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(39175,39176,39177,39195)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=187666");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original NPC text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (!baseline)
        sScriptDataStore->LoadSpellScriptNames();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Tanaan,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tanaan,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_tanaan_jungle();
    sScriptMgr->SwapScriptContext(true);
    if (!baseline)
        sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == Tanaan, "The expected quest actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, entry, spawn));
    Require(actor && actor->IsAlive(), "The expected quest actor did not publish");
    return *actor;
}

void Open(LootPlayer& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(LootPlayer& player, Creature const& actor)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 200);
}

void StartRepair(LootPlayer& player, Creature& chakkis, Creature& ruined)
{
    Accept(player, chakkis, Mastery);
    Require(player.IsActiveQuest(Mastery) && ruined.hasInvolvedQuest(Mastery) && player.canSeeOrDetect(&ruined),
        "The Mastery quest did not lead to the original construct");
    Move(player, ruined.GetPosition());
    Reward(player, ruined, Mastery);
    Require(player.GetQuestRewardStatus(Mastery), "The Mastery quest could not be turned in at the construct");
    if (player.GetQuestStatus(Repair) == QUEST_STATUS_NONE)
        Accept(player, ruined, Repair);
    Require(player.GetQuestStatus(Repair) == QUEST_STATUS_INCOMPLETE, "The ruined construct did not offer the repair");
}

void CheckTaladite()
{
    bool const baseline = std::getenv("TANAAN_TALADITE_BASELINE") != nullptr;
    LoadTaladite(baseline);
    Map map(Tanaan, 961, 0, DIFFICULTY_NONE);
    auto& chakkis = Actor(map, Chakkis, ChakkisSpawn);
    if (baseline)
    {
        Require(!chakkis.hasQuest(Mastery) && !sObjectMgr->GetCreatureData(RuinedSpawn),
            "The missing offer and construct were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Chakkis could not offer Mastery and the ruined construct was absent\n";
        return;
    }
    auto& ruined = Actor(map, Ruined, RuinedSpawn);
    auto repairSpell = sSpellMgr->GetSpellInfo(RepairSpell);
    Require(repairSpell && repairSpell->Reagents.CurrencyID == Crystals && repairSpell->Reagents.CurrencyCount == 1000,
        "The native spell no longer specifies a 1,000-crystal reagent cost");
    float z = map.GetHeight(ruined.GetPositionX(), ruined.GetPositionY(), ruined.GetPositionZ() + 3.f, true, 6.f);
    Require(std::abs(z - ruined.GetPositionZ()) < 2.f, "The restored construct is outside the ground surface");

    LootPlayer horde(KeepSession(map, "Taladite Horde"), map, 2804451, chakkis.GetPosition());
    LootPlayer alliance(KeepSession(map, "Taladite Alliance"), map, 2804452, chakkis.GetPosition());
    LootPlayer observer(KeepSession(map, "Taladite outsider"), map, 2804453, chakkis.GetPosition());
    for (auto player : {&horde, &alliance, &observer})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
    }
    auto const quest = sQuestDataStore->GetQuestTemplate(Mastery);
    Require(quest && chakkis.hasQuest(Mastery), "Chakkis did not publish the restored offer");
    const_cast<RewardedQuestSet&>(observer.getRewardedQuests()).insert(39195);
    Require(!observer.CanTakeQuest(quest, false), "A non-jewelcrafter could start Mastery");
    Require(!observer.canSeeOrDetect(&ruined), "A non-jewelcrafter could see the construct");
    for (auto player : {&horde, &alliance})
    {
        player->SetSkill(SKILL_JEWELCRAFTING, 6, 650, 700);
        Require(!player->CanTakeQuest(quest, false), "Mastery skipped the Gems of the Apexis breadcrumb");
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(player == &horde ? 39175 : 39195);
        StartRepair(*player, chakkis, ruined);
    }

    Group group;
    auto& flags = group.*Access(TaladiteGroupFlags{});
    auto detach = [&group, &alliance](LootPlayer* player)
    {
        player->SetGroup(nullptr);
        alliance.SetGroup(nullptr);
    };
    auto grouped = std::unique_ptr<LootPlayer, decltype(detach)>(&horde, detach);
    horde.SetGroup(&group, 0);
    alliance.SetGroup(&group, 0);
    horde.ModifyCurrency(Crystals, 999, false, true);
    alliance.ModifyCurrency(Crystals, 1500, false, true);
    Open(horde, ruined);
    Select(horde, ruined);
    Require(horde.GetCurrency(Crystals) == 999 && !horde.GetQuestObjectiveData(Repair, Credit),
        "A player with insufficient crystals received repair credit or lost crystals");
    horde.ModifyCurrency(Crystals, 1, false, true);

    flags = GROUP_FLAG_RAID;
    Open(horde, ruined);
    Select(horde, ruined);
    Require(horde.CastSpell(&horde, RepairSpell, false) != SPELL_CAST_OK && horde.GetCurrency(Crystals) == 1000,
        "A raid member could purchase the repair");
    flags = GROUP_FLAG_NONE;

    Open(horde, ruined);
    Require(horde.PlayerTalkClass->GetGossipOptionAction(0) == RepairSpell, "The construct did not offer payment");
    Move(horde, Position(ruined.GetPositionX() + 40.f, ruined.GetPositionY(), ruined.GetPositionZ()));
    Select(horde, ruined);
    Require(horde.GetCurrency(Crystals) == 1000 && !horde.GetQuestObjectiveData(Repair, Credit), "The repair could be paid remotely");

    Move(horde, ruined.GetPosition());
    Open(horde, ruined);
    Select(horde, ruined);
    Require(horde.GetQuestStatus(Repair) == QUEST_STATUS_COMPLETE && !horde.GetCurrency(Crystals) &&
        !alliance.GetQuestObjectiveData(Repair, Credit) && alliance.GetCurrency(Crystals) == 1500,
        "One real payment did not give exactly one personal repair credit");
    auto& repaired = *horde.GetSummonList(Repaired);
    Require(repaired.size() == 1, "The native spell did not summon the repaired construct");
    auto actor = map.GetCreature(repaired.front());
    Require(actor && actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == horde.GetGUID() &&
        !alliance.canSeeOrDetect(actor), "The repaired construct was not personal to its payer");
    Select(horde, ruined);
    Require(horde.CastSpell(&horde, RepairSpell, false) != SPELL_CAST_OK && repaired.size() == 1,
        "The completed repair accepted another payment or summoned a duplicate");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = alliance.FindQuestSlot(Repair);
    alliance.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(alliance.GetQuestStatus(Repair) == QUEST_STATUS_NONE && alliance.GetCurrency(Crystals) == 1500 &&
        alliance.CastSpell(&alliance, RepairSpell, false) != SPELL_CAST_OK,
        "An abandoned repair changed the balance or still accepted a cast");
    Accept(alliance, ruined, Repair);
    Open(alliance, ruined);
    Require(alliance.PlayerTalkClass->GetGossipOptionAction(0) == RepairSpell,
        "The ruined construct stopped offering a private repair after someone else paid");
    Select(alliance, ruined);
    Require(alliance.GetCurrency(Crystals) == 500,
        ("The second payment was not deducted: " + std::to_string(alliance.GetCurrency(Crystals))).c_str());
    Require(alliance.GetQuestStatus(Repair) == QUEST_STATUS_COMPLETE, "The second repair did not complete the quest");

    auto const repairedGuid = repaired.front();
    for (uint32 elapsed = 0; elapsed < 180000 && map.GetCreature(repairedGuid); elapsed += 1000)
    {
        map.GetCreature(repairedGuid)->Update(1000);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    Require(!map.GetCreature(repairedGuid) && repaired.empty(), "The repaired construct did not clean up");
    for (auto player : {&horde, &alliance})
    {
        Move(*player, chakkis.GetPosition());
        Reward(*player, chakkis, Repair);
        Require(player->GetQuestRewardStatus(Repair), "The completed repair could not be turned in to Chakkis");
    }
    std::cout << "PASS Horde and Alliance breadcrumbs, native quest acceptance and turn-in, personal 1,000-crystal repairs and summons\n";
    std::cout << "PASS non-jewelcrafter, raid, remote, insufficient-currency and repeat-payment rejection, abandonment and summon cleanup\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTaladite, false); }

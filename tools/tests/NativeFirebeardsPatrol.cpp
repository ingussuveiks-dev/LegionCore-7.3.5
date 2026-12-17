#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ConditionMgr.h"
#include "ItemEnchantmentMgr.h"
#include "ScriptsData.h"
#include <fstream>

void AddSC_firebeards_patrol();

namespace
{
constexpr uint32 Story = 27804;
constexpr uint32 Next = 27806;
constexpr uint32 Keegan = 46804;
constexpr uint32 Fire = 46849;
constexpr uint32 Bucket = 62508;
constexpr uint32 Douse = 87250;
constexpr uint32 Burning = 87252;
constexpr uint32 BucketQuest = 88269;
constexpr uint32 KeeganSpawn = 153679;
constexpr uint32 FirstFire = 14620800;
constexpr uint32 FireCount = 129;
std::string UpdateFile;

void LoadLocalInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(27804,27806)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(27804,27806)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND zoneId=4922 AND id IN(46804,46807,46831,46849,46922)");
    WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY (guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(87250,87272,88269)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=87250");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27804,27806)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(27804,27806)");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Firebeard database update");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The test did not consume the full staged update");
    auto placement = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=0 AND id=46849");
    Require(placement && placement->Fetch()[0].GetUInt32() == FireCount, "The 129 village fires were not restored");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string questQuery =
#include "NativeAshranReportingQuests.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27804,27806) ORDER BY ID");
    LoadBarrensQuests(questQuery.c_str(), 2);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=27804");
    Require(bool(addon), "The original quest add-on is missing");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Story));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, FirstFire + FireCount + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    sScriptDataStore->LoadSpellScriptNames();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_firebeards_patrol();
    sScriptMgr->SwapScriptContext(true);
}

void ThrowBucket(LootPlayer& player, Position const& target)
{
    auto* item = player.GetItemByEntry(Bucket);
    Require(item && player.CanUseItem(item) == EQUIP_ERR_OK, "The issued water bucket was not usable");
    player.RemoveSpellCooldown(Douse);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Douse));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Douse;
    use.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    use.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1000);
}

void AdvanceRefills(LootPlayer& player, uint32 duration)
{
    std::list<Creature*> helpers;
    for (uint32 entry : {46804u,46807u,46831u,46922u})
        player.GetCreatureListWithEntryInGrid(helpers, entry, 30.0f);
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto* helper : helpers)
            helper->Unit::Update(100);
    }
}

Creature* Actor(Map& map, uint32 entry, uint32 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "The route placement did not load");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
}

void CheckFirebeardsPatrol()
{
    LoadLocalInputs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 330, 0, DIFFICULTY_NONE);
    auto* giver = Actor(map, Keegan, KeeganSpawn);
    Require(giver, "The original Keegan did not load");
    LootPlayer player(KeepSession(map, "Firebeard's Patrol"), map, 28040, giver->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(85);
    Accept(player, *giver, Story);
    Require(player.GetQuestStatus(Story) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Bucket, 1) && player.HasAura(BucketQuest),
        "Keegan did not offer the quest with the native bucket and aura");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Story);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(player, 2200);
    Require(player.GetQuestStatus(Story) == QUEST_STATUS_NONE && !player.HasItemCount(Bucket, 1) && !player.HasAura(BucketQuest),
        "Abandoning left the bucket or the refill aura active");
    Accept(player, *giver, Story);
    Require(player.HasItemCount(Bucket, 1) && player.HasAura(BucketQuest), "Reaccepting could not restore the bucket");

    uint32 throws = 0;
    bool sawSplash = false;
    for (uint32 guid = FirstFire; guid < FirstFire + FireCount && player.GetQuestStatus(Story) == QUEST_STATUS_INCOMPLETE; ++guid)
    {
        auto* fire = Actor(map, Fire, guid);
        if (!fire || !fire->HasAura(Burning))
            continue;
        Position const destination = fire->GetPosition();
        bool hasApproach = false;
        for (auto offset : {std::pair{9.0f,0.0f}, std::pair{-9.0f,0.0f}, std::pair{0.0f,9.0f}, std::pair{0.0f,-9.0f}})
        {
            float x = destination.GetPositionX() + offset.first;
            float y = destination.GetPositionY() + offset.second;
            float z = map.GetHeight(player.GetPhases(), x, y, destination.GetPositionZ() + 2.0f, true, 30.0f);
            if (z <= INVALID_HEIGHT || std::abs(z - destination.GetPositionZ()) > 22.0f)
                continue;
            Move(player, {x,y,z + 0.1f,0.0f});
            if (!player.IsWithinLOSInMap(fire))
                continue;
            AdvanceRefills(player, 3400);
            if (!player.HasItemCount(Bucket, 1))
                continue;
            hasApproach = true;
            break;
        }
        if (!hasApproach)
            continue;
        auto before = player.GetQuestObjectiveData(Story, Fire);
        if (!throws)
        {
            player.CastSpell(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), Douse, false);
            Tick(player, 1000);
            Require(player.GetQuestObjectiveData(Story, Fire) == before && fire->HasAura(Burning),
                "A cast without the actual bucket extinguished a fire");
        }
        ThrowBucket(player, destination);
        auto after = player.GetQuestObjectiveData(Story, Fire);
        if (after > before)
        {
            Require(!fire->HasAura(Burning), "Credit was given without extinguishing the targeted fire");
            if (after > before + 1)
                sawSplash = true;
        }
        if (!throws && after > before)
        {
            Position approach = player.GetPosition();
            Move(player, giver->GetPosition());
            AdvanceRefills(player, 4000);
            Require(player.HasItemCount(Bucket, 1), "A nearby helper did not issue a replacement bucket");
            Move(player, approach);
            ThrowBucket(player, destination);
            Require(player.GetQuestObjectiveData(Story, Fire) == after, "The same extinguished fires counted twice");
        }
        if (++throws <= 4)
            std::cout << "SITE throw " << guid << " credit=" << before << " to " << after
                << " bucket=" << player.HasItemCount(Bucket, 1) << '\n';
    }
    std::cout << "SITE finish throws=" << throws << " fires=" << player.GetQuestObjectiveData(Story, Fire) << '\n';
    Require(sawSplash && player.GetQuestStatus(Story) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Story, Fire) == 50,
        "The real water bucket throws did not extinguish fifty fires including a splash");
    Move(player, giver->GetPosition());
    Reward(player, *giver, Story);
    Require(player.GetQuestRewardStatus(Story) && !player.HasItemCount(Bucket, 1), "Keegan did not award the finished quest");
    Tick(player, 2200);
    Require(!player.HasAura(BucketQuest), "The rewarded player was still receiving bucket refills");
    std::cout << "PASS Firebeard's Patrol acceptance, native item, refills, area extinguish and Keegan reward\n";
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckFirebeardsPatrol, false);
}

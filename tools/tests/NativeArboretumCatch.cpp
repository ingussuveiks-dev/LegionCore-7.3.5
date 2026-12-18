#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Item.h"
#include "SpellPackets.h"
#include <fstream>

void AddSC_arboretum_pen_quests();

namespace
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 30151;
constexpr uint32 BouncyBall = 79043;
constexpr uint32 Throw = 110557;
constexpr uint32 Juggler = 110562;
constexpr uint32 BallBackImpact = 110576;
constexpr uint32 Credit = 58395;
constexpr uint32 Reputation = 1271;
std::string UpdateFile;

void LoadCatchQuest()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(30139,30140,30141,30142,30151)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(30139,30140,30141,30142,30151)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(226427,400820,400821,400822)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30139,30140,30141,30142,30151)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30139,30140,30141,30142,30151)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(110557,110559,110562,110576)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Arboretum Catch migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete Arboretum Catch migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30139,30140,30141,30142,30151)");
    LoadBarrensQuests(sql.c_str(), 5);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(30139,30140,30141,30142,30151)");
    Require(addons && addons->GetRowCount() == 5, "The Arboretum Catch quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_arboretum_pen_quests();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadCreatureTemplateAddons();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400823);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void TickCatch(LootPlayer& player, uint32 duration)
{
    auto* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto entry : {58383u,58384u,58385u,58386u,58398u})
        {
            auto const actors = *player.GetSummonList(entry);
            for (auto const& guid : actors)
                if (auto* creature = map->GetCreature(guid); creature && creature->IsInWorld() && !creature->IsPreDelete())
                    creature->Update(100);
        }
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void ThrowItem(LootPlayer& player)
{
    auto* ball = player.GetItemByEntry(BouncyBall);
    Require(ball && ball->IsInWorld(), "The accepted quest did not provide the native Bouncy Ball");
    player.RemoveSpellCooldown(Throw);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Throw));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = ball->GetGUID();
    use.bagIndex = ball->GetBagSlot();
    use.slot = ball->GetSlot();
    use.Cast.SpellID = Throw;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    TickCatch(player, 900);
}

Creature* CatchActor(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() && !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

Creature* WaitForReturn(LootPlayer& player)
{
    for (uint32 elapsed = 0; elapsed < 10000; elapsed += 100)
    {
        TickCatch(player, 100);
        if (auto* marker = CatchActor(player, 58398))
            return marker;
        if (!player.HasAura(Juggler))
            return nullptr;
    }
    return nullptr;
}

void PrepareHatchlingOwner(LootPlayer& player, uint8 color, bool olderSave)
{
    PrepareVisitor(player, color == 1 ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(90);
    auto& completed = const_cast<RewardedQuestSet&>(player.getRewardedQuests());
    completed.insert(30142);
    if (!olderSave)
        completed.insert(30139 + color);
}

void CheckColor(uint8 color)
{
    Map map(MapId, 340 + color, 0, DIFFICULTY_NONE);
    auto* hatchling = Spawn(map, 65669 + color, 400820 + color);
    auto* anli = Spawn(map, 58564, 226427);
    Position const yard{1537.42f, -2562.74f, 151.2f, 0.9f};
    LootPlayer player(KeepSession(map, "Arboretum Catch"), map, 3015100 + color, hatchling->GetPosition());
    PrepareHatchlingOwner(player, color, color == 2);
    Accept(player, *hatchling, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(BouncyBall) == 1,
        "The correct pen hatchling did not give the Catch quest and item");

    Move(player, yard);
    player.CastSpell(&player, Throw, true);
    TickCatch(player, 900);
    Require(!player.HasAura(Juggler) && !CatchActor(player, 58384 + color) && !CatchActor(player, 58383),
        "A direct cast launched a ball without using the quest item");
    ThrowItem(player);
    auto* actor = CatchActor(player, 58384 + color);
    Require(actor && actor->HasQuestObjectScope() && player.HasAura(Juggler) && CatchActor(player, 58383) &&
        !player.GetQuestObjectiveData(QuestId, Credit), "The item failed to start the matching hatchling's first throw");

    if (color == 0)
    {
        LootPlayer visitor(KeepSession(map, "Catch without owner receipt"), map, 3015110, hatchling->GetPosition());
        PrepareHatchlingOwner(visitor, 1, false);
        Require(!visitor.canSeeOrDetect(actor), "Another player saw the private catch hatchling");
        auto* missed = WaitForReturn(player);
        Require(missed, "The hatchling did not return the first native projectile");
        std::cout << "SITE miss range " << player.GetExactDist(missed) << '\n';
        Move(visitor, missed->GetPosition());
        player.CastSpell(missed->GetPosition(), BallBackImpact, true);
        Require(!player.GetQuestObjectiveData(QuestId, Credit), "A direct impact cast credited a catch");
        TickCatch(player, 11500);
        std::cout << "SITE miss result " << (CatchActor(player, 58398) != nullptr) << ' ' << (CatchActor(player, 58384) != nullptr)
            << ' ' << player.HasAura(Juggler) << ' ' << player.GetQuestObjectiveData(QuestId, Credit) << '\n';
        Require(!CatchActor(player, 58398) && !CatchActor(player, 58384) && !player.HasAura(Juggler) &&
            !player.GetQuestObjectiveData(QuestId, Credit), "Missing a ball counted it or left a stale round");
        Move(player, yard);
        ThrowItem(player);
    }
    else if (color == 1)
    {
        auto const guid = actor->GetGUID();
        WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        remove.Entry = player.FindQuestSlot(QuestId);
        player.GetSession()->HandleQuestLogRemoveQuest(remove);
        TickCatch(player, 1000);
        Require(!player.HasAura(Juggler) && !map.GetCreature(guid), "Abandoning left the catch scene active");
        Move(player, hatchling->GetPosition());
        Accept(player, *hatchling, QuestId);
        Move(player, yard);
        ThrowItem(player);
    }
    else
    {
        auto const guid = actor->GetGUID();
        player.RemoveAurasDueToSpell(Juggler, player.GetGUID());
        TickCatch(player, 1000);
        Require(!player.HasAura(Juggler) && !map.GetCreature(guid) && !player.GetQuestObjectiveData(QuestId, Credit),
            "Canceling Juggler retained a flight or advanced the quest");
        ThrowItem(player);
    }

    for (uint32 count = 1; count <= 8; ++count)
    {
        auto* destination = WaitForReturn(player);
        Require(destination && player.GetQuestObjectiveData(QuestId, Credit) == count - 1,
            "The item or outward throw gave early credit, or the real return did not appear");
        Position const position = destination->GetPosition();
        Move(player, position);
        for (uint32 elapsed = 0; elapsed < 11000 && player.GetQuestObjectiveData(QuestId, Credit) < count; elapsed += 100)
            TickCatch(player, 100);
        std::cout << "SITE catch " << unsigned(color) << ' ' << count << ' ' << player.GetQuestObjectiveData(QuestId, Credit)
            << ' ' << position.GetPositionX() << ' ' << position.GetPositionY() << '\n';
        Require(player.GetQuestObjectiveData(QuestId, Credit) == count, "The genuine catch was not credited once");
    }

    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "Eight returned balls did not complete Catch");
    Move(player, hatchling->GetPosition());
    Reward(player, *hatchling, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The pen hatchling accepted Elder Anli's turn-in");
    Move(player, anli->GetPosition());
    auto const reputation = player.GetReputationMgr().GetReputation(Reputation);
    Reward(player, *anli, QuestId);
    TickCatch(player, 1000);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_REWARDED && player.GetReputationMgr().GetReputation(Reputation) > reputation &&
        !player.HasItemCount(BouncyBall) && !player.HasAura(Juggler) && !CatchActor(player, 58384 + color),
        "Elder Anli did not reward the daily and clean up its item, aura and hatchling");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(QuestId), false),
        "Completing Catch did not lock out another reward on the same day");
    std::cout << "PASS Arboretum color " << unsigned(color) << " counted eight native catches and rewarded the daily\n";
}

void Validate()
{
    LoadCatchQuest();
    for (uint8 color = 0; color < 3; ++color)
        CheckColor(color);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, Validate, false);
}

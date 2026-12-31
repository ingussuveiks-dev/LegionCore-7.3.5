#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();
void AddSC_twilight_shores();

namespace
{
constexpr uint32 NightTerrors = 28170, SpiritRealm = 88981, SpiritPhase = 395;
constexpr uint32 LightOfSouls = 67537, PurifyingLight = 88983, UchekMenu = 47826;
constexpr Material Shrines[] = {{47838, 260981, 0, 0}, {47839, 260982, 0, 0}, {47840, 260983, 0, 0}};

void LoadNightTerrors(char const* migration)
{
    std::string const quests = "(28166,28170,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Night Terrors needs isolated data");
    };

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest=28170");
    shadow("creature_questender", "quest=28170");
    shadow("creature", "guid IN(152819,260980,260981,260982,260983) OR guid BETWEEN 540900 AND 540916");
    shadow("creature_template", "1=1");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=15 AND SourceGroup=47826) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(88981,88983))");
    shadow("gossip_menu", "MenuID IN(12090,47826)");
    shadow("gossip_menu_option", "MenuID=47826");
    shadow("npc_text", "ID IN(68,16959,16974)");
    shadow("smart_scripts", "source_type=0 AND entryorguid IN(47826,47838,47839,47840)");
    shadow("spell_script_names", "spell_id IN(88983,91976)");
    if (migration)
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_highbank_parting_package' WHERE entry=49384");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 91976,'spell_highbank_plant_parting_package' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=91976 AND ScriptName='spell_highbank_plant_parting_package')");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Night Terrors migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto const spirits = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE guid BETWEEN 540900 AND 540916 AND PhaseId='395'");
    Require(spirits && spirits->Fetch()[0].GetUInt32() == (migration ? 17 : 0), "All historical spirits must be restored exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 13, 50242);
    LoadMulgoreActors(false);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 541100);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(541100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration)
        AddSC_twilight_shores();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

bool TalkToUchek(LootPlayer& player, Creature& uchek)
{
    VisitMulgore(player, uchek);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = uchek.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    if (menu.GetMenuId() != UchekMenu || !menu.GetMenuItems().count(0))
        return false;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = uchek.GetGUID();
    select.GossipID = UchekMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 200);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    return player.HasAura(SpiritRealm) && player.GetPhases().count(SpiritPhase);
}

void UseLight(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(LightOfSouls);
    Require(item, "Buunu must supply the original Light of Souls");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = PurifyingLight;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 200);
}

void CheckNightTerrors()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadNightTerrors(migration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& buunu = *Spawn(map, 47751, 152819);
    auto& uchek = *Spawn(map, 47826, 260980);
    LootPlayer player(KeepSession(map, "Gullet quester"), map, 361449, buunu.GetPosition());
    LootPlayer observer(KeepSession(map, "Gullet visitor"), map, 361450, buunu.GetPosition());
    for (auto* visitor : {&player, &observer})
    {
        PrepareVisitor(*visitor, RACE_ORC);
        visitor->SetLevel(85);
        visitor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        visitor->GetSession()->SetServerControlledPlayer();
        visitor->SetRewardedQuest(28166);
    }

    Require(!TalkToUchek(observer, uchek), "Uchek must refuse the phase without the quest");
    VisitMulgore(player, buunu);
    Accept(player, buunu, NightTerrors);
    auto& first = *Spawn(map, Shrines[0].CreatureEntry, Shrines[0].Spawn);
    bool const entered = TalkToUchek(player, uchek);
    if (!migration)
    {
        Require(!entered || !player.InSamePhase(&first), "The baseline must fail to reach the original shrine in the spirit realm");
        std::cout << "PASS expected counterfactual: native Uchek path cannot reach a legacy phase-mask shrine" << std::endl;
        return;
    }
    Require(entered && player.InSamePhase(&first) && !observer.InSamePhase(&first), "Uchek must enter the shrine phase only for the quester");

    auto& spirit = *Spawn(map, 47824, 540908);
    VisitMulgore(player, spirit);
    Require(spirit.IsAlive() && player.InSamePhase(&spirit), "The quester must find a living Gullet spirit");
    UseLight(player);
    Require(!spirit.IsAlive(), "The real Light of Souls must purify a nearby Gullet spirit");

    VisitMulgore(player, first);
    first.AI()->MoveInLineOfSight_Safe(&player);
    first.AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetQuestObjectiveData(NightTerrors, 47838) == 1, "The first native shrine must count once");
    Abandon(player, NightTerrors);
    sScriptMgr->OnUpdate(&player, 200);
    Require(!player.HasAura(SpiritRealm) && !player.HasAura(PurifyingLight), "Abandonment must remove both spirit effects");

    VisitMulgore(player, buunu);
    Accept(player, buunu, NightTerrors);
    Require(TalkToUchek(player, uchek), "A new accepted attempt must be able to re-enter");
    for (auto const& shrine : Shrines)
    {
        auto& actor = *Spawn(map, shrine.CreatureEntry, shrine.Spawn);
        VisitMulgore(observer, actor);
        actor.AI()->MoveInLineOfSight_Safe(&observer);
        VisitMulgore(player, actor);
        actor.AI()->MoveInLineOfSight_Safe(&player);
        Require(player.GetQuestObjectiveData(NightTerrors, shrine.CreatureEntry) == 1, "Each actual shrine must award its own credit");
        Require(!observer.GetQuestObjectiveData(NightTerrors, shrine.CreatureEntry), "A bystander must receive no shrine credit");
    }
    Require(player.GetQuestStatus(NightTerrors) == QUEST_STATUS_COMPLETE && !player.HasAura(SpiritRealm), "The third shrine must end the spirit realm");
    VisitMulgore(player, buunu);
    Reward(player, buunu, NightTerrors);
    Require(player.GetQuestRewardStatus(NightTerrors) && !player.GetItemCount(LightOfSouls), "Buunu must reward the actual quest and remove the Light");
    std::cout << "PASS repaired native gossip, spirit phase, quest item, three shrines, re-entry and Buunu reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNightTerrors, false); }

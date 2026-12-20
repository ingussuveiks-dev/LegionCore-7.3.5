#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

void AddSC_mulgore();

struct FuneralSpeechHistory
{
    using Type = CreatureTextRepeatIds (CreatureTextMgr::*)(Creature*, uint8);
    friend Type Access(FuneralSpeechHistory);
};
template struct FixtureAccess<FuneralSpeechHistory, &CreatureTextMgr::GetRepeatGroup>;

namespace
{
constexpr uint32 Honor = 14460, LastRites = 24861, Earthmother = 23733, Winds = 24215;
constexpr uint32 Pitcher = 50465, FuneralOffering = 71898, OfferingCredit = 38438;

void LoadOpeningRites(char const* migration)
{
    std::string const quests = "(14460,24861,23733,24215,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(169374,169375,169378)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(51372,63400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(202112,202138,202139,301041)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry=71898) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14460,24861,23733,24215))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(2940,2956)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(2981,298100,36803,38438)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scripts SELECT * FROM legion_world.spell_scripts WHERE id=71898");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(42222,71898)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=2981");
    for (auto const* name : {"creature_template", "gameobject_template", "smart_scripts", "conditions", "creature_text", "spell_script_names"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The funeral regression requires isolated world tables");
    }
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='' WHERE entry=2981 AND ScriptName='npc_mulgore_chief_hawkwind'");
    WorldDatabase.DirectExecute("UPDATE creature_text SET GroupID=3 WHERE CreatureID=2981 AND ID=0 AND BroadcastTextID BETWEEN 38303 AND 38305");
    WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id=71898 AND ScriptName='spell_mulgore_funeral_offering'");
    WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=2 AND SourceEntry=71898 AND Comment='Last Rites, First Rites - placed offering credit target'");
    if (migration)
    {
        // The private snapshot predates some existing bindings in AddSC_mulgore.
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_mulgore_captured_brave' WHERE entry=38345 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_mulgore_orno_war_dance' WHERE entry=36931 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_mulgore_quilboar_cage' WHERE entry=202112 AND ScriptName=''");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 42222,'spell_kyle_lunch' WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=42222 AND ScriptName='spell_kyle_lunch')");
        std::ifstream input(migration);
        Require(bool(input), "The staged funeral offering migration is missing");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScripts();
    if (migration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_mulgore();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

GameObject& RiteObject(Map& map, uint32 entry, uint32 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "The original rite object is not placed");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object, "The original rite object did not load");
    return *object;
}

void UseRiteItem(LootPlayer& player, uint32 entry, uint32 spell)
{
    auto item = player.GetItemByEntry(entry);
    Require(item, "The original rite must supply its item");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 4000);
}

void CheckOpeningRites()
{
    char const* migration = std::getenv("LEGION_MULGORE_FUNERAL_UPDATE");
    LoadOpeningRites(migration);
    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* chief = Spawn(map, 2981, 169374);
    auto* dyami = Spawn(map, 36803, 169378);
    Spawn(map, OfferingCredit, 169375);
    auto& grave = RiteObject(map, 301041, 63400);

    LootPlayer player(KeepSession(map, "Mulgore opening rites"), map, 361410, chief->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(6);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(Honor);
    VisitMulgore(player, *chief);
    Accept(player, *chief, LastRites);
    Require(player.GetQuestStatus(LastRites) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Pitcher) == 1, "Chief Hawkwind must offer the original pitcher after Rite of Honor");

    auto heard = [chief](uint8 group)
    {
        return !(sCreatureTextMgr->*Access(FuneralSpeechHistory{}))(chief, group).empty();
    };
    chief->Update(3000);
    if (migration)
    {
        Require(heard(0) && !heard(1), "The Chief must begin the actual eulogy with its first line");
        LootPlayer listener(KeepSession(map, "Second Mulgore opening rite"), map, 361411, chief->GetPosition());
        PrepareVisitor(listener, RACE_TAUREN);
        listener.SetLevel(6);
        listener.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        listener.GetSession()->SetServerControlledPlayer();
        listener.SetRewardedQuest(Honor);
        VisitMulgore(listener, *chief);
        Accept(listener, *chief, LastRites);
        chief->Update(4200);
        Require(heard(1) && !heard(2), "A second acceptance must preserve the ongoing shared speech");
        chief->Update(8100);
        Require(heard(2) && !heard(3), "The third authored line must come before the final blessing");
        chief->Update(7000);
        Require(heard(3) && player.GetQuestStatus(LastRites) == QUEST_STATUS_INCOMPLETE && listener.GetQuestStatus(LastRites) == QUEST_STATUS_INCOMPLETE,
            "The four original lines must play without crediting either player's offering");
        Abandon(listener, LastRites);
        std::cout << "PASS shared eulogy plays its four authored lines without awarding offering credit" << std::endl;
    }
    else
    {
        Require(!heard(0) && !heard(3), "The earlier Chief did not start the authored speech");
        std::cout << "EXPECTED COUNTERFACTUAL the Chief did not deliver the eulogy on acceptance" << std::endl;
    }

    VisitMulgore(player, *dyami);
    UseRiteItem(player, Pitcher, FuneralOffering);
    Require(player.GetItemCount(Pitcher) == 1, "The remote attempt must preserve the pitcher");
    Require(player.GetQuestStatus(LastRites) == (migration ? QUEST_STATUS_INCOMPLETE : QUEST_STATUS_COMPLETE),
        "Remote offering behavior must match the installed admission guard");
    if (!migration)
    {
        std::cout << "EXPECTED COUNTERFACTUAL the remote offering credited Greatmother's grave from " << player.GetDistance(&grave) << " yards" << std::endl;
        Abandon(player, LastRites);
        VisitMulgore(player, *chief);
        Accept(player, *chief, LastRites);
    }
    VisitMulgore(player, grave);
    UseRiteItem(player, Pitcher, FuneralOffering);
    Require(player.GetQuestStatus(LastRites) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(LastRites, OfferingCredit) == 1,
        "The real offering must give the original grave credit exactly once");
    if (migration)
    {
        UseRiteItem(player, Pitcher, FuneralOffering);
        Require(player.GetQuestObjectiveData(LastRites, OfferingCredit) == 1, "A second use must not increase the actual offering credit");
    }
    VisitMulgore(player, *chief);
    Reward(player, *chief, LastRites);
    Require(player.GetQuestRewardStatus(LastRites) && !player.GetItemCount(Pitcher), "Chief Hawkwind must remove the pitcher at the proper hand-in");
    Accept(player, *chief, Earthmother);
    VisitMulgore(player, *dyami);
    Reward(player, *dyami, Earthmother);
    Require(player.GetQuestRewardStatus(Earthmother), "Dyami must accept the offered journey from Chief Hawkwind");
    Accept(player, *dyami, Winds);
    Require(player.IsActiveQuest(Winds) && player.GetItemCount(49652) == 1, "The original transition must offer Rite of the Winds");
    std::cout << "PASS original ceremonial offering and Fargaze Mesa handoff" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOpeningRites, false); }

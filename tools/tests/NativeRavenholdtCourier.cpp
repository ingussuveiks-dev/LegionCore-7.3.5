#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

#include <fstream>

namespace
{
constexpr uint32 Courier = 102018, Summon = 201208, CallOfTheUncrowned = 40832;
constexpr uint32 DalaranMap = 1220;
Position const Dalaran{ -835.56f, 4507.53f, 736.17f, 1.57f };

void CheckCourier()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=40832");
    LoadBarrensQuests(query.c_str(), 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=102018 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=102018");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40832");
    if (!baseline)
    {
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "The courier migration is missing");
        std::string sql;
        for (std::string line; std::getline(input, line);)
            if (line.rfind("--", 0) != 0)
                sql += line + '\n';
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream commands(sql);
            for (std::string command; std::getline(commands, command, ';');)
                if (command.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(command.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto acceptance = WorldDatabase.PQuery("SELECT COUNT(*) FROM smart_scripts WHERE id=3 AND link=%u AND "
        "event_type=19 AND event_param1=40832 AND action_type=1 AND action_param1=0 AND action_param2=3000", baseline ? 4u : 0u);
    auto farewell = WorldDatabase.PQuery("SELECT COUNT(*) FROM smart_scripts WHERE id=4 AND link=5 AND event_type=52 "
        "AND action_type=1 AND action_param1=2 AND ((event_param1=0 AND event_param2=102018) OR "
        "(%u=1 AND event_param1=102018 AND event_param2=1))", baseline ? 1u : 0u);
    Require(bool(acceptance) && acceptance->Fetch()[0].GetUInt64() == 1 && bool(farewell) &&
        farewell->Fetch()[0].GetUInt64() == 1, "Courier rows do not represent the expected old or repaired event");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: acceptance incorrectly links directly to the independent TEXT_OVER event.\n";
        return;
    }

    Require(sObjectMgr->LoadTrinityStrings(), "The client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTriggered();
    sQuestDataStore->LoadCreatureQuestRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 150000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DalaranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DalaranMap,{}}});
    Map map(DalaranMap, 404, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(map, "Ravenholdt courier recipient"), map, 787, Dalaran);
    player.SetClass(CLASS_ROGUE);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(100);
    auto result = player.CastSpell(&player, Summon, true);
    Require(result == SPELL_CAST_OK, "The original Ravenholdt Courier summoning spell was not accepted");
    Tick(player, 400);
    auto courier = Owned(player, Courier);
    Require(courier && courier->hasQuest(CallOfTheUncrowned), "The original courier and his offer did not spawn");
    auto ai = dynamic_cast<SmartAI*>(courier->AI());
    Require(ai && ai->GetScript()->IsTextPending(1, Courier), "The courier lost his original greeting");
    Move(player, courier->GetPosition());
    Accept(player, *courier, CallOfTheUncrowned);
    Require(player.GetQuestStatus(CallOfTheUncrowned) == QUEST_STATUS_INCOMPLETE &&
        ai->GetScript()->IsTextPending(0, Courier), "Acceptance did not play the confidential message");
    ai->UpdateAI(2999);
    Require(ai->GetScript()->IsTextPending(0, Courier) && !courier->IsDespawn(), "The message was cut short");
    ai->UpdateAI(2);
    Require(ai->GetScript()->IsTextPending(2, Courier), "The original farewell did not follow message completion");
    ai->UpdateAI(1100);
    Require(!courier->IsVisible(), "The courier remained visible after delivering the farewell");
    ai->UpdateAI(5100);
    Require(courier->IsDespawn(), "The courier remained after delivering the farewell");
    std::cout << "PASS native courier summon, greeting, acceptance, three-second confidential message, farewell and despawn\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckCourier);
}

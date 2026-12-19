#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "SmartScriptMgr.h"
#include "Spell.h"

namespace
{
constexpr uint32 Reclaiming = 26446;
constexpr uint32 Closure = 13766;
constexpr uint32 Shadewalker = 13792;
constexpr uint32 Bough = 45545;
constexpr uint32 CloseGate = 63578;
constexpr uint32 GateActor = 33767;
constexpr uint32 GateObject = 194493;

void LoadGateClosure()
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(13766,13792,26446)");
    LoadBarrensQuests(query.c_str(), 3);
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=13766");
    Require(provided && provided->Fetch()[0].GetUInt32() == 1, "The original bough receipt is missing");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Closure))->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=111469 OR guid BETWEEN 111977 AND 112004");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=194493 AND guid BETWEEN 36285 AND 36312");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=33767 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceEntry IN(63578,63579,33767,13766) AND SourceTypeOrReferenceId IN(13,17,19,20,22)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13766,13792)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=13766");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
}

void UseBough(LootPlayer& player, Creature& nearGate)
{
    auto item = player.GetItemByEntry(Bough);
    Require(item && item->IsInWorld(), "Gnarl's actual item is not in the player's bag");
    for (uint32 waited = 0; player.HasSpellCooldown(CloseGate) && waited < 5500; waited += 50)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        nearGate.Update(50);
    }
    Require(!player.HasSpellCooldown(CloseGate), "Gnarl's original item cooldown did not expire");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = CloseGate;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, CloseGate, nearGate.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_NONE;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 1000);
    nearGate.Unit::Update(1000);
    nearGate.AI()->UpdateAI(1000);
}

void CheckClosure()
{
    LoadGateClosure();
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto& gnarl = Actor(map, 17310, 111469);
    LootPlayer player(KeepSession(map, "Ashenvale gate closer"), map, 6601996, gnarl.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(30);
    Accept(player, gnarl, Closure);
    Require(!player.IsActiveQuest(Closure), "Closure accepted without Reclaiming Felfire Hill");
    player.SetRewardedQuest(Reclaiming);
    Accept(player, gnarl, Closure);
    Require(player.GetQuestStatus(Closure) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Bough),
        "The original Gnarl did not provide the accepted quest and its bough");
    Reward(player, gnarl, Closure);
    Require(!player.GetQuestRewardStatus(Closure), "Gnarl rewarded the quest before the gates closed");

    for (uint32 count = 0; count < 10; ++count)
    {
        auto& gate = Actor(map, GateActor, 111977 + count);
        auto placement = sObjectMgr->GetGOData(36285 + count);
        Require(placement && placement->id == GateObject &&
            gate.IsWithinDist3d(placement->posX, placement->posY, placement->posZ, 1.0f), "The gate actor lost its matching physical gate");
        Move(player, gate.GetPosition());
        UseBough(player, gate);
        std::cout << "POINT gate " << gate.GetDBTableGUIDLow() << " progress=" << player.GetQuestObjectiveData(Closure, GateActor)
            << " aura=" << gate.HasAura(CloseGate) << '\n';
        Require(player.GetQuestObjectiveData(Closure, GateActor) == int32(count + 1), "The original nearby Demon Gate failed to credit exactly once");
        if (count == 0)
        {
            UseBough(player, gate);
            Require(player.GetQuestObjectiveData(Closure, GateActor) == 1, "Repeated use on the same closing gate credited twice");
        }
    }

    Require(player.GetQuestStatus(Closure) == QUEST_STATUS_COMPLETE, "Ten closed gates did not complete the quest");
    Move(player, gnarl.GetPosition());
    Reward(player, gnarl, Closure);
    Require(player.GetQuestRewardStatus(Closure) && !player.HasItemCount(Bough), "Gnarl did not reward completion and reclaim the bough");
    Accept(player, gnarl, Shadewalker);
    Require(player.IsActiveQuest(Shadewalker), "The Shadewalker was not offered after the real gate closure reward");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Closure is Only Natural, original bough, ten original gates and reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckClosure, false); }

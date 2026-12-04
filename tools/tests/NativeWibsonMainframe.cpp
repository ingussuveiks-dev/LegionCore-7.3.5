#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectPackets.h"
#include "LootPackets.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_zone_uldum();

namespace
{
constexpr uint32 Uldum = 1, Distraction = 27761, AccessCodes = 27777, Hacking = 27778, Gnomebliteration = 27779;
constexpr uint32 Axe = 62621, Hacked = 47028;

void LoadWibson()
{
    LoadBarrensQuests(
#include "NativeWibsonMainframe.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(118451,118574)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(36998,36999)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27778,27779)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27778,27779)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=27778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=35508");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=46715");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=4 AND SourceGroup=35508) OR (SourceTypeOrReferenceId=18 AND SourceGroup=46715) OR (SourceTypeOrReferenceId=19 AND SourceEntry=27778)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913500);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() > 0, "The original toolbox loot did not load");
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_uldum();
    sScriptMgr->SwapScriptContext(true);
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original M.A.C. Diver actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Uldum, entry, spawn));
    Require(actor && actor->IsAlive(), "An original M.A.C. Diver actor failed to load");
    return *actor;
}

GameObject& Object(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "An original M.A.C. Diver object is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Uldum, entry, spawn));
    auto failure = "M.A.C. Diver object " + std::to_string(entry) + " failed to load";
    Require(object != nullptr, failure.c_str());
    return *object;
}

void Click(LootPlayer& player, Creature& vehicle)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = vehicle.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void Advance(LootPlayer& player, Creature& machine, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time; elapsed += 100)
    {
        player.Unit::Update(100);
        machine.Update(100);
        machine.GetMap()->MoveAllCreaturesInMoveList();
    }
}

void CheckWibson()
{
    LoadWibson();
    Map map(Uldum, 337, 0, DIFFICULTY_NONE);
    Creature& machine = Actor(map, 46715, 118451);
    Creature& core = Actor(map, 46750, 118574);
    GameObject& terminal = Object(map, 206293, 36998);
    GameObject& toolbox = Object(map, 206532, 36999);
    auto kit = machine.GetVehicleKit();
    Require(kit != nullptr, "The real mainframe was not a native vehicle");
    LootPlayer player(KeepSession(map, "Wibson operator"), map, 794, terminal.GetPosition());
    LootPlayer visitor(KeepSession(map, "Wibson unqualified observer"), map, 795, toolbox.GetPosition());
    bool const horde = sConfigMgr->GetBoolDefault("NativeWibsonMainframe.Horde", false);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    PrepareVisitor(visitor, horde ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(85);
    visitor.SetLevel(85);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Distraction);
    Accept(player, terminal, Hacking);
    Require(player.GetQuestStatus(Hacking) == QUEST_STATUS_NONE, "Core Access Codes failed to gate the terminal offer");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(AccessCodes);
    Accept(player, terminal, Hacking);
    Require(player.GetQuestStatus(Hacking) == QUEST_STATUS_INCOMPLETE, "The original terminal failed to offer the prepared quest");
    Move(player, machine.GetPosition());
    Click(player, machine);
    Advance(player, machine, 1000);
    Require(!kit->GetPassenger(0) && !player.GetQuestObjectiveData(Hacking, Hacked), "A player boarded without the Maintenance Axe");

    Loot outsiderLoot;
    outsiderLoot.FillLoot(35508, LootTemplates_Gameobject, &visitor, true, true, &toolbox);
    Require(std::none_of(outsiderLoot.items.begin(), outsiderLoot.items.end(), [&](LootItem const& item)
    {
        return item.item.ItemID == Axe && item.AllowedForPlayer(&visitor);
    }), "The Maintenance Tools gave quest loot to a nearby nonparticipant");

    Move(player, toolbox.GetPosition());
    for (uint8 tick = 0; tick < 30 && toolbox.getLootState() == GO_NOT_READY; ++tick)
        toolbox.Update(1000);
    Require(toolbox.getLootState() == GO_READY, "The original toolbox did not become ready");
    Require(toolbox.GetGOInfo()->GetLockId() == 1691 && player.CastSpell(&toolbox, 3365, false) == SPELL_CAST_OK,
        "The original toolbox opening spell failed");
    Advance(player, machine, 9000);
    auto loot = toolbox.IsPersonal() ? player.GetPersonalLoot(toolbox.GetGUID()) : &toolbox.loot;
    Require(loot, "The original toolbox did not create its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Axe,
        "The native toolbox did not offer the Maintenance Axe");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = toolbox.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.HasItemCount(Axe), "The native tool loot did not enter the actual bag");

    Move(player, machine.GetPosition());
    Click(player, machine);
    Advance(player, machine, 1800);
    Require(kit->GetPassenger(0) == &player && !player.GetQuestObjectiveData(Hacking, Hacked), "The actual seat failed or credited too early");
    player.ExitVehicle();
    Advance(player, machine, 7000);
    Require(!player.GetQuestObjectiveData(Hacking, Hacked) && !player.HasAura(87032), "Exiting left an active visual or completed the hack");
    Click(player, machine);
    Advance(player, machine, 8000);
    Require(!kit->GetPassenger(0) && player.GetQuestStatus(Hacking) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(Hacking, Hacked) == 1, "The native hacking sequence failed or repeated its completion");
    Move(player, core.GetPosition());
    Reward(player, core, Hacking);
    Require(player.GetQuestRewardStatus(Hacking), "The original Fusion Core failed to reward the hack");
    Accept(player, core, Gnomebliteration);
    Require(player.GetQuestStatus(Gnomebliteration) == QUEST_STATUS_INCOMPLETE, "The original Fusion Core failed to offer the next quest");
    std::cout << "PASS native Hacking the Wibson terminal, toolbox, seated effects, retry and Fusion Core reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckWibson, false);
}

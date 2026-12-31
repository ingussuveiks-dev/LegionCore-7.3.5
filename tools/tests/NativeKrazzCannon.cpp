#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_krazz_cannon();

namespace
{
constexpr uint32 KitchenSink = 28589, Board = 49831, Stormtalon = 49683, Cannon = 49680, FireStuff = 92733;
constexpr uint64 CannonSpawn = 540920, StormtalonSpawn = 152625;

void LoadCannon(char const* migration)
{
    std::string const quests = "(28584,28586,28588,28589,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Krazz Cannon checks require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest=28589");
    shadow("creature_questender", "quest=28589");
    shadow("creature", "guid IN(153270,152625,540919,540920)");
    shadow("creature_template", "1=1");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("npc_spellclick_spells", "npc_entry=49680");
    shadow("spell_script_names", "spell_id=92793");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry=92734)");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    if (migration)
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Krazz Cannon migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 15, 50242);
    LoadMulgoreActors(false);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 541100);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(541100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    sObjectMgr->LoadNPCSpellClickSpells();
    sConditionMgr->LoadConditions();
    if (migration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_krazz_cannon();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void ClickCannon(LootPlayer& player, Creature& cannon)
{
    VisitMulgore(player, cannon);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = cannon.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 elapsed = 0; elapsed < 1500; elapsed += 100)
    {
        player.Unit::Update(100);
        cannon.Update(100);
    }
    std::cout << "SITE click cannon area " << cannon.GetAreaId() << " player area " << player.GetAreaId()
              << " dist " << player.GetExactDist(&cannon) << " seen " << player.canSeeOrDetect(&cannon)
              << " LOS " << player.IsWithinLOSInMap(&cannon) << " quest " << unsigned(player.GetQuestStatus(KitchenSink))
              << " seat " << bool(player.GetVehicle()) << " credit " << player.GetQuestObjectiveData(KitchenSink, Board) << std::endl;
}

void Fire(Creature& cannon, Creature& target, LootPlayer& player)
{
    SpellCastTargets targets;
    cannon.SetOrientation(cannon.GetAngle(&target));
    targets.SetSrc(cannon);
    targets.SetDst(target);
    targets.SetPitch(0.05f);
    targets.SetSpeed(70.0f);
    auto const* spell = sSpellMgr->GetSpellInfo(FireStuff);
    Require(spell && cannon.HasSpell(FireStuff), "The original Krazz Cannon must offer native Fire Stuff");
    Require(cannon.CastSpell(targets, spell, nullptr) == SPELL_CAST_OK, "The original cannon shot must launch");
    for (uint32 elapsed = 0; elapsed < 6000; elapsed += 50)
    {
        cannon.Unit::Update(50);
        player.Unit::Update(50);
        target.Update(50);
    }
}

void CheckKrazzCannon()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadCannon(migration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& captain = *Spawn(map, 48993, 153270);
    auto& target = *Spawn(map, Stormtalon, StormtalonSpawn);
    if (!migration)
    {
        Require(!sObjectMgr->GetCreatureData(CannonSpawn) && !sObjectMgr->GetCreatureTemplate(Cannon)->VehicleId,
            "The original cannon must lack a usable spawn and vehicle");
        std::cout << "PASS expected counterfactual: native Fire Stuff existed with no usable Krazz Cannon" << std::endl;
        return;
    }

    auto& cannon = *Spawn(map, Cannon, CannonSpawn);
    LootPlayer player(KeepSession(map, "Krazz Cannon gunner"), map, 361477, captain.GetPosition());
    LootPlayer witness(KeepSession(map, "Krazz Cannon witness"), map, 361478, captain.GetPosition());
    for (auto* visitor : {&player, &witness})
    {
        PrepareVisitor(*visitor, RACE_ORC);
        visitor->SetLevel(85);
        visitor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        visitor->GetSession()->SetServerControlledPlayer();
        for (uint32 quest : {28584u, 28586u, 28588u})
            visitor->SetRewardedQuest(quest);
    }
    ClickCannon(witness, cannon);
    Require(!witness.GetVehicle(), "A player without the quest cannot board the actual cannon");
    VisitMulgore(player, captain);
    Accept(player, captain, KitchenSink);
    ClickCannon(player, cannon);
    Require(cannon.GetVehicleKit() && cannon.GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetQuestObjectiveData(KitchenSink, Board) == 1, "The real boarding callback must award one objective");
    VisitMulgore(witness, captain);
    Accept(witness, captain, KitchenSink);
    ClickCannon(witness, cannon);
    Require(!witness.GetVehicle() && !witness.GetQuestObjectiveData(KitchenSink, Board), "The occupied seat must not award a second player boarding credit");
    Abandon(player, KitchenSink);
    sScriptMgr->OnUpdate(&player, 100);
    Require(!player.GetVehicle() && !cannon.GetVehicleKit()->GetPassenger(0), "Abandonment must release the original vehicle seat");

    VisitMulgore(player, captain);
    Accept(player, captain, KitchenSink);
    ClickCannon(player, cannon);
    for (uint32 count = 1; count <= 15; ++count)
    {
        if (!target.IsAlive())
        {
            target.Respawn(true, 0);
            target.Respawn();
            target.Update(100);
        }
        cannon.RemoveCreatureSpellCooldown(FireStuff);
        cannon.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(FireStuff));
        Fire(cannon, target, player);
        std::cout << "SITE shot " << count << " range " << cannon.GetExactDist(&target) << " target alive " << target.IsAlive()
                  << " kill credits " << player.GetQuestObjectiveData(KitchenSink, Stormtalon) << std::endl;
        Require(!target.IsAlive() && player.GetQuestObjectiveData(KitchenSink, Stormtalon) == count &&
            !witness.GetQuestObjectiveData(KitchenSink, Stormtalon), "Native Fire Stuff must kill and credit only the actual rider");
    }
    Require(player.GetQuestStatus(KitchenSink) == QUEST_STATUS_COMPLETE, "The original boarding and 15 kills must complete the quest");
    player.ExitVehicle();
    VisitMulgore(player, captain);
    Reward(player, captain, KitchenSink);
    Require(player.GetQuestRewardStatus(KitchenSink), "Captain Krazz must take the actual cannon quest reward");
    std::cout << "PASS repaired native Krazz Cannon seat, occupied-seat exclusion, retry, native ammunition and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKrazzCannon, false); }

#define ASHRAN_DOMINATION_NATIVE_SUPPORT_ONLY
#include "NativeAshranDomination.cpp"
#include "AshranSideEvents.hpp"
#include "Spell.h"
#include "SpellAuras.h"
#include "Packets/WorldStatePackets.h"

namespace
{
constexpr uint32 Capture = 177584;
constexpr uint32 Button = 177583;
constexpr uint32 SpiritAura = 177585;
constexpr uint32 OreAura = 166579;
constexpr uint32 Marks = 186312;

void At(LootPlayer& player, Position const& location, uint32 expectedArea = 0)
{
    uint32 const previous = player.GetAreaId();
    Move(player, location);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    if (expectedArea && area != expectedArea && !(expectedArea == 7548 && area >= 7549 && area <= 7553))
        throw std::runtime_error("Ashran nav point resolved to area " + std::to_string(area));
    player.UpdateZone(zone, area);
    if (previous != area)
        if (auto* controller = dynamic_cast<OutdoorPvPAshran*>(player.GetOutdoorPvP()))
            controller->HandlePlayerLeaveArea(player.GetGUID(), previous);
}

uint32 WorldState(AshranSideEvents const& events, uint32 id)
{
    WorldPackets::WorldState::InitWorldStates states;
    events.FillWorldStates(states);
    for (auto const& state : states.Worldstates)
        if (state.VariableID == id)
            return state.Value;
    throw std::runtime_error("Missing field " + std::to_string(id));
}

Creature& FindActor(LootPlayer& player, uint32 entry, Position const& location, uint32 expectedArea = 0)
{
    At(player, location, expectedArea);
    std::list<Creature*> found;
    player.GetCreatureListWithEntryInGrid(found, entry, 5.f);
    auto alive = std::find_if(found.begin(), found.end(), [](Creature* actor) { return actor->IsAlive() && !actor->IsDespawn(); });
    if (alive == found.end())
        throw std::runtime_error("Missing live Ashran actor " + std::to_string(entry));
    At(player, (*alive)->GetPosition(), expectedArea);
    return **alive;
}

GameObject& FindOre(LootPlayer& player, uint32 entry, Position const& location)
{
    At(player, location, 7275);
    std::list<GameObject*> found;
    player.GetGameObjectListWithEntryInGrid(found, entry, 4.f);
    Require(!found.empty(), "Missing mine ore");
    return *found.front();
}

void WinFourEvents(uint8 race)
{
    bool const alliance = race == RACE_HUMAN;
    uint32 const quest = alliance ? 38925 : 38923;
    MapInstanced parent(AshranMapID, 300);
    InstanceMap map(AshranMapID, 300, 29000 + race, DIFFICULTY_WORLD_PVP_SCENARIO, &parent);
    TestAshran battle;
    battle.SetMap(&map);
    std::set<OutdoorPvP*> controllers{&battle};
    map.OutdoorPvPList = &controllers;
    auto& events = battle.SideEvents();
    auto& roster = battle.*Access(AshranRosterTag{});
    Position const oreSite{4109.16f, -4394.93f, 36.53f};
    Position const cart = alliance ? Position(4046.31f, -4379.47f, 56.71f) : Position(4191.20f, -4509.92f, 63.89f);
    Position const wrongCart = alliance ? Position(4191.20f, -4509.92f, 63.89f) : Position(4046.31f, -4379.47f, 56.71f);
    LootPlayer player(KeepSession(map, "Ashran side events"), map, 12, oreSite);
    LootPlayer rival(KeepSession(map, "Ashran rival"), map, 13, oreSite);
    PrepareVisitor(player, race);
    PrepareVisitor(rival, alliance ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(PlayerMinLevel);
    rival.SetLevel(PlayerMinLevel);
    roster[player.GetTeamId()].insert(player.GetGUID());
    roster[rival.GetTeamId()].insert(rival.GetGUID());
    OfferAshranQuests(&player);
    OfferAshranQuests(&rival);
    Require(player.IsActiveQuest(quest) && rival.IsActiveQuest(alliance ? 38923 : 38925), "Live Ashran offers did not populate both logs");

    auto credit = [&] { return player.GetQuestObjectiveData(quest, 95099); };
    auto rivalCredit = [&] { return rival.GetQuestObjectiveData(alliance ? 38923 : 38925, 95099); };
    auto pulse = [&](uint32 diff) { events.Update(diff); map.RemoveAllObjectsInRemoveList(); };

    battle.StartEvent(EventCollectEmpoweredOre);
    Require(WorldState(events, 9274) == 1, "Quarry enable state missing");
    GameObject& source = FindOre(player, 233143, oreSite);
    Position const pickup = source.GetPosition();
    source.Use(&player);
    Require(player.HasAura(OreAura) && !player.GetAura(OreAura)->CanBeSaved(), "Native ore use or transient carry aura failed");
    source.Use(&rival);
    Require(!rival.HasAura(OreAura), "Already consumed ore admitted another player");
    At(player, wrongCart, 7275);
    pulse(1000);
    Require(player.HasAura(OreAura) && credit() == 0, "Opponent cart admitted ore");

    At(player, pickup, 7275);
    player.setDeathState(JUST_DIED);
    battle.HandlePlayerKilled(&player);
    battle.HandlePlayerKilled(&player);
    Require(!player.HasAura(OreAura), "Death retained carried ore");
    GameObject& drop = FindOre(rival, 233168, pickup);
    drop.Use(&rival);
    Require(rival.HasAura(OreAura), "Enemy could not collect the ore dropped by death");
    battle.HandlePlayerLeaveMap(rival.GetGUID(), AshranMapID);
    Require(!rival.HasAura(OreAura), "Map departure retained ore");
    roster[rival.GetTeamId()].insert(rival.GetGUID());
    player.setDeathState(ALIVE);
    player.SetHealth(player.GetMaxHealth());
    battle.HandlePlayerResurrects(&player, AshranZoneID);

    for (uint32 i = 0; i < 20; ++i)
    {
        pulse(21000);
        GameObject& ore = FindOre(player, 233143, oreSite);
        ore.Use(&player);
        Require(player.HasAura(OreAura), "Fresh ore could not be collected");
        At(player, cart, 7275);
        pulse(1000);
        Require(!player.HasAura(OreAura) && credit() == (i == 19), "Cart deposit had early, missing or double victory credit");
    }
    Require(WorldState(events, 9274) == 0 && rivalCredit() == 0, "Quarry cleanup or faction gate failed");
    std::cout << "PASS Ashran " << (alliance ? "Alliance" : "Horde") << " ore use, wrong cart, death drop, enemy recovery and 20 deliveries\n";

    Position const burial{4332.13f, -3907.53f, 14.86f};
    battle.StartEvent(EventRisenSpirits);
    At(rival, burial, 7311);
    auto capture = [&](bool interrupt)
    {
        Creature& spirit = FindActor(player, 81225, burial, 7311);
        Position approach = spirit.GetNearPosition(2.f, 0.f);
        approach.SetOrientation(approach.GetAngle(&spirit));
        At(player, approach, 7311);
        pulse(1000);
        Require(player.HasAura(Button), "The native extra action aura was missing");
        Require(events.CanCaptureSpirit(player, spirit), "The live spirit failed capture admission");
        // The probe advances timers directly, while cooldown expiry is based
        // on the wall clock. Simulate the wait between ordinary client casts.
        player.RemoveSpellCooldown(Capture);
        player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Capture));
        SpellCastResult const cast = player.CastSpell(&spirit, Capture, false);
        if (cast != SPELL_CAST_OK)
            throw std::runtime_error("Native capture cast failed with result " + std::to_string(cast));
        bool sawChannel = false;
        for (uint32 ms = 0; ms < 15000; ms += 100)
        {
            player.Unit::Update(100);
            spirit.Unit::Update(100);
            if (spirit.HasAura(Capture, player.GetGUID()))
            {
                sawChannel = true;
                if (interrupt)
                {
                    player.CastStop();
                    Require(!player.HasAura(SpiritAura), "Interrupted channel awarded a spirit");
                    break;
                }
            }
            else if (sawChannel)
                break;
        }
        Require(sawChannel, "The native spirit never received its channel aura");
        map.RemoveAllObjectsInRemoveList();
    };
    capture(true);
    capture(false);
    Require(player.HasAura(SpiritAura) && WorldState(events, alliance ? 9200 : 9201) == 1, "Completed channel did not capture one spirit");
    At(player, cart, 7275);
    pulse(21000);
    Require(!player.HasAura(SpiritAura) && !player.HasAura(Button) && WorldState(events, alliance ? 9200 : 9201) == 0,
        "Leaving the Burial Grounds retained a carried spirit or action bar");
    for (uint32 i = 0; i < 20; ++i)
    {
        capture(false);
        Require(credit() == (i == 19 ? 2 : 1), "Spirit event had early, missing or duplicate credit");
        pulse(21000);
    }
    Require(rivalCredit() == 0 && WorldState(events, 9199) == 0 && !player.HasAura(SpiritAura) && !rival.HasAura(Button),
        "Spirit victory cleanup or faction gate failed");
    std::cout << "PASS Ashran " << (alliance ? "Alliance" : "Horde") << " native spirit channel, interruption, area loss and 20 captures\n";

    Position const fire{4833.08f, -4378.59f, 47.13f};
    Position const secondFire{4918.15f, -4406.06f, 49.61f};
    battle.StartEvent(EventOgreFires);
    At(player, fire, 7201);
    At(rival, fire, 7201);
    for (uint32 i = 0; i < 25; ++i)
        pulse(1000);
    Require(WorldState(events, alliance ? 9782 : 9783) == 0, "A tied fire was captured");
    At(rival, cart, 7275);
    for (uint32 i = 0; i < 20; ++i)
        pulse(1000);
    Require(WorldState(events, alliance ? 9782 : 9783) == 1 && credit() == 2, "Capturing a single fire gave an immediate win");
    At(player, secondFire, 7201);
    for (uint32 i = 0; i < 20; ++i)
        pulse(1000);
    Require(WorldState(events, alliance ? 9782 : 9783) == 2, "The second native fire did not count");
    for (uint32 i = 0; i < 310 && credit() == 2; ++i)
        pulse(1000);
    Require(credit() == 3 && rivalCredit() == 0 && WorldState(events, 9414) == 0, "Fires did not award one faction victory");
    std::cout << "PASS Ashran " << (alliance ? "Alliance" : "Horde") << " contested bonfires, passive scoring and 1500-point victory\n";

    Position const vault{4640.f, -3956.33f, -61.61f};
    Position const windwraith{4682.67f, -3978.67f, -61.41f};
    battle.StartEvent(EventAshranExcavation);
    FindActor(player, 94113, vault, 7548);
    Require(WorldState(events, 10287) && WorldState(events, 10292) == 30, "Excavation world states missing");
    for (uint32 i = 0; i < 30; ++i)
    {
        Creature& ghost = FindActor(player, 91919, windwraith, 7548);
        if (i % 2)
        {
            LootPet pet(player, map);
            pet.Kill(&ghost, false);
        }
        else
            player.Kill(&ghost, false);
        Require(player.HasAura(Marks), "Actual Windwraith death did not mark the eligible player or pet owner");
        battle.HandleKill(&player, &ghost);
        Require(player.GetAura(Marks)->GetStackAmount() == i % 10 + 1, "Duplicate kill callback or lost mark stack");
        if (i % 10 == 9)
        {
            At(player, vault, 7548);
            pulse(1000);
            Require(!player.HasAura(Marks) && credit() == (i == 29 ? 4 : 3), "Rukmaz deposit had early, missing or duplicate credit");
        }
        ghost.Unit::Update(3200);
        pulse(21000);
    }
    Require(rivalCredit() == 0 && WorldState(events, 10287) == 0, "Marks victory cleanup or faction gate failed");

    battle.StartEvent(EventRisenSpirits);
    battle.EndEvent(EventRisenSpirits);
    Require(credit() == 4 && rivalCredit() == 0 && WorldState(events, 9199) == 0, "Cancellation granted quest progress");
    map.RemoveAllObjectsInRemoveList();
    map.OutdoorPvPList = nullptr;
    std::cout << "PASS Ashran " << (alliance ? "Alliance" : "Horde")
        << " Windwraith final blows by player and pet, Rukmaz 30, and four actual quest credits\n";
}

void LoadBothFactions()
{
    LoadDominationData();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=177584");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(233143,233168,233517,233518)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_AshranSideEvents();
    sScriptMgr->SwapScriptContext(true);
    WinFourEvents(RACE_HUMAN);
    WinFourEvents(RACE_ORC);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, LoadBothFactions, false); }

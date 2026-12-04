#define MOONGLADE_DREAMWAY_NATIVE_SUPPORT_ONLY
#include "NativeMoongladeDreamway.cpp"
#include "ConversationData.h"
#include "TemporarySummon.h"

void AddSC_valsharah_quest_support();

namespace
{
constexpr uint32 Legion = 1220, Arrived = 73451, Followed = 103489, Blight = 103246, Reached = 101215, Met = 101246;

struct DreamgrovePet : LootPet
{
    DreamgrovePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetPhaseId(owner.GetPhases(), false);
        setFaction(owner.getFaction());
    }
};

void LoadJourney()
{
    LoadInputs(true);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_valsharah_quest_support();
    sScriptMgr->SwapScriptContext(true);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=40645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN (101091,103240,103742)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN (199599,200083,204983)");
    for (char const* table : {"conversation_data", "conversation_creature", "conversation_actor"})
        WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE entry=937", table, table).c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConversationDataStore->LoadConversationData();
    sObjectMgr->LoadTrinityStrings();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Nightmare creatures did not load corpse loot");
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Moonglade,{}},{Dreamway,{}},{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Moonglade,{}},{Dreamway,{}},{Legion,{}}});
}

Creature* PersonalActor(LootPlayer& player, uint32 entry)
{
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, 100.f);
    for (auto actor : actors)
        if (actor->IsAlive() && !actor->IsDespawn() && actor->HasQuestObjectScope() && actor->CanTargetQuestObject(&player))
            return actor;
    return nullptr;
}

void TickJourney(LootPlayer& player, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        sScriptMgr->OnUpdate(&player, 100);
        Advance(player, 100);
        if (player.IsBeingTeleportedFar())
            return;
        for (auto entry : {Followed, 101091u, 103240u, 103742u, Blight})
            if (auto actor = PersonalActor(player, entry))
                actor->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void FollowRemulos(LootPlayer& player)
{
    auto map = player.GetMap();
    for (Position place : {Position{1548.13f,1547.37f,21.2085f}, Position{1633.01f,1582.1f,5.75579f}, Position{1695.53f,1540.60f,2.32462f}})
        map->LoadGrid(place);

    for (uint32 ms = 0; ms < 330000 && !player.GetQuestObjectiveData(Journey, Followed); ms += 100)
    {
        auto guide = PersonalActor(player, Followed);
        Require(guide, "The accepted journey lost Remulos");
        Move(player, guide->GetPosition());
        TickJourney(player, 100);
    }
    Require(player.GetQuestObjectiveData(Journey, Followed) == 1, "Following the actual private Remulos movement did not earn its objective");
}

void CheckJourney()
{
    LoadJourney();
    for (uint8 race : {RACE_NIGHTELF, RACE_TAUREN})
    {
        Map moonglade(Moonglade, 0, 0, DIFFICULTY_NONE);
        moonglade.LoadGrid(7559.42f, -2921.38f);
        moonglade.LoadGrid(7564.84f, -2948.61f);
        auto malfurion = moonglade.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Moonglade, Malfurion, MalfurionSpawn));
        auto entrance = moonglade.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(Moonglade, Entrance, EntranceSpawn));
        Require(malfurion && entrance, "The original offer or restored portal did not load");
        LootPlayer player(KeepSession(moonglade, "Moonglade journey"), moonglade, 406480 + race, malfurion->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        PrepareVisitor(player, race);
        player.SetLevel(race == RACE_NIGHTELF ? 98 : 110);
        player.SetRewardedQuest(TheDreamway);
        PositionAt(player, *malfurion);
        Accept(player, *malfurion, Journey);
        Require(player.GetQuestStatus(Journey) == QUEST_STATUS_INCOMPLETE, "Five genuine objectives were not required on acceptance");
        player.SetQuestStatus(Journey, QUEST_STATUS_COMPLETE);
        sScriptMgr->OnPlayerLogin(&player);
        Require(player.GetQuestStatus(Journey) == QUEST_STATUS_INCOMPLETE, "Login retained a premature completion from the old zero-count data");
        PositionAt(player, *entrance);
        Travel(player, *entrance);
        // Keep the native combat route deterministic for mock player stats.
        player.SetMaxHealth(1000000);
        player.SetHealth(1000000);
        TickJourney(player, 500);
        std::cout << "Journey arrival credit=" << player.GetQuestObjectiveData(Journey, Arrived)
                  << " guide=" << bool(PersonalActor(player, Followed)) << '\n';
        Require(player.GetQuestObjectiveData(Journey, Arrived) == 1, "Actual presence in Emerald Dreamway did not register the native entry");
        auto& dreamway = *player.GetMap();
        dreamway.LoadGrid(1781.87f,1503.74f);
        auto portal = dreamway.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(Dreamway, 43, 43));
        Require(portal, "The unmodified Dreamgrove portal placement did not load");
        Require(!sScriptMgr->IsEOMeetConditions(&player, portal), "Dreamgrove was accessible with the Nightmare Blight still alive");
        if (race == RACE_NIGHTELF)
        {
            auto guide = PersonalActor(player, Followed);
            Require(guide && guide->ToTempSummon(), "The real escort had no accepted quest owner");
            guide->ToTempSummon()->UnSummon();
            TickJourney(player, 400);
            Require(!player.GetQuestObjectiveData(Journey, Followed), "Recovering the escort granted credit from a timer");
        }
        FollowRemulos(player);

        for (auto const& target : std::array<std::pair<uint32, Position>, 4>{{
            {101091, {1696.52f, 1411.3f, 2.29713f}}, {103240, {1677.76f, 1373.92f, 3.10197f}},
            {103742, {1710.48f, 1353.f, 2.0635f}}, {Blight, {1745.15f, 1332.82f, 2.45128f}}}})
        {
            Move(player, target.second);
            dreamway.LoadGrid(target.second.GetPositionX(), target.second.GetPositionY());
            TickJourney(player, 400);
            auto victim = PersonalActor(player, target.first);
            Require(victim && victim->GetHealth() > 0, "The native scoped encounter actor did not publish with health");
            if (target.first == Blight)
            {
                LootPlayer stranger(KeepSession(dreamway, "Unrelated druid"), dreamway, 406550 + race, player.GetPosition());
                stranger.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
                PrepareVisitor(stranger, race);
                stranger.SetLevel(player.getLevel());
                stranger.SetPhaseId(player.GetPhases(), false);
                auto const health = victim->GetHealth();
                stranger.DealDamage(victim, health);
                Require(victim->IsAlive() && victim->GetHealth() == health, "Another player could damage an unrelated personal Nightmare Blight");
            }
            if (target.first == Blight && race == RACE_TAUREN)
            {
                auto guardian = dreamway.SummonCreature(299, player.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 10000, &player);
                Require(guardian && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The test guardian did not have a real player owner");
                guardian->setFaction(player.getFaction());
                guardian->DealDamage(victim, std::max(victim->GetHealth(), victim->GetHealth(guardian)));
                guardian->UnSummon();
            }
            else if (target.first == 101091 && race == RACE_NIGHTELF)
            {
                DreamgrovePet pet(player, dreamway);
                pet.DealDamage(victim, std::max(victim->GetHealth(), victim->GetHealth(&pet)));
            }
            else
                player.DealDamage(victim, std::max(victim->GetHealth(), victim->GetHealth(&player)));
            TickJourney(player, 300);
        }
        Require(player.GetQuestObjectiveData(Journey, Blight) == 1 && player.GetQuestStatus(Journey) == QUEST_STATUS_INCOMPLETE,
            "The native final blow failed its credit or jumped ahead to the reward");
        PositionAt(player, *portal);
        {
            TravelSession transfer(*player.GetSession(), dreamway, Legion);
            Require(player.IsAlive() && sScriptMgr->IsEOMeetConditions(&player, portal),
                "The surviving druid did not qualify for the unlocked portal");
            portal->Update(100);
            Advance(player, 200);
            Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Legion,
                "Winning the encounter did not open the normal Dreamgrove portal");
            player.GetSession()->HandleWorldPortAck();
            Require(player.IsInWorld() && player.GetMapId() == Legion, "The real Dreamgrove worldport failed");
        }
        TickJourney(player, 200);
        Require(player.GetQuestObjectiveData(Journey, Reached) == 1 && !player.GetQuestObjectiveData(Journey, Met),
            "The actual arrival did not receive only its own objective");
        auto map = player.GetMap();
        map->LoadGrid(3969.63f,7393.94f);
        Move(player, {3969.63f,7393.94f,24.023f});
        auto rensar = player.FindNearestCreature(101195, 12.f);
        Require(rensar && rensar->GetDBTableGUIDLow() == 340039, "The original Rensar spawn for the Dreamgrove quest did not publish");
        PositionAt(player, *rensar);
        TickJourney(player, 200);
        Require(player.GetQuestObjectiveData(Journey, Met) == 1 && player.GetQuestStatus(Journey) == QUEST_STATUS_COMPLETE,
            "The actual Circle of Spirits meeting did not finish the quest");
        Reward(player, *rensar, Journey);
        Require(player.GetQuestRewardStatus(Journey) && player.HasSpell(193753) &&
            player.GetNextQuest(rensar->GetGUID(), sQuestDataStore->GetQuestTemplate(Journey)) == sQuestDataStore->GetQuestTemplate(40646),
            "Rensar did not award the original Dreamgrove quest and offer Weapons of Legend");
    }
    std::cout << "PASS To The Dreamgrove: five native objectives, guided movement, real combat, two worldports and both faction rewards\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckJourney, false); }

#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#include "GameEventMgr.h"
#include "GameObjectPackets.h"

void AddSC_item_spell_scripts();

namespace
{
constexpr uint32 Outland = 530, Opening = 3365;
constexpr uint32 Helboar = 9361, Mixture = 23268, Purified = 23248, Tainted = 23270, Purify = 29200;

struct Actor
{
    uint32 Entry;
    uint32 Spawn;
};

struct Collection
{
    uint32 Quest;
    Actor Giver;
    Material Loot;
};

constexpr Actor Legassi{19344, 22678}, Leesa{17831, 17291}, Haalrun{18005, 17484}, Ironridge{21133, 27819};
constexpr Actor AllianceWorgGiver{18387, 19563}, HordeWorgGiver{18384, 19560};
constexpr Collection Eggs{9349, Legassi, {16933, 12751, 23217, 12}};
constexpr Collection Fungi{9708, Leesa, {18117, 17914, 24238, 15}};
constexpr Collection Mushrooms{9709, Leesa, {18121, 18021, 24240, 10}};
constexpr Collection HordeWings{9769, {18016, 17495}, {18132, 18445, 24372, 8}};
constexpr Collection AllianceWings{9790, Haalrun, {18133, 18501, 24372, 8}};
constexpr Collection AllianceIronjaw{10022, AllianceWorgGiver, {18670, 20711, 25837, 1}};
constexpr Collection HordeIronjaw{10023, HordeWorgGiver, {18670, 20711, 25837, 1}};
constexpr Collection Talismans{10484, Ironridge, {16871, 12084, 30157, 12}};
constexpr Collection Warlord{10485, Ironridge, {16964, 13057, 30158, 1}};

void ShadowEarlyOutlandTable(std::string const& table, std::string const& filter)
{
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
    auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
    Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The test requires private world table shadows");
}

void ApplyEarlyOutlandMigration(char const* path)
{
    Require(path && *path, "A quest migration path is missing");
    std::ifstream input(path);
    Require(bool(input), "A quest migration is missing");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void ApplyReleasedOutlandUpdate(char const* name)
{
    char const* updatesDirectory = std::getenv("LEGION_RELEASED_WORLD_UPDATES");
    Require(updatesDirectory, "The previously deployed world updates are required in both modes");
    ApplyEarlyOutlandMigration((std::string(updatesDirectory) + '/' + name).c_str());
}

void LoadEarlyOutlandItemBindings()
{
    // The isolated snapshot predates these released bindings in the shared item script registry.
    for (auto const* name : {"2026_12_12_20_gordal_smoke_grenade_artillery.sql", "2026_12_28_02_draenor_damage_ring_spells.sql",
        "2026_12_28_03_draenor_etheralus.sql", "2026_12_28_04_draenor_sanctus.sql"})
        ApplyReleasedOutlandUpdate(name);
}

void RegisterEarlyOutlandItemScripts()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_item_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
}

void LoadTavernCrawlConditionEvent()
{
    auto tavernCrawl = WorldDatabase.Query("SELECT UNIX_TIMESTAMP(start_time),UNIX_TIMESTAMP(end_time),occurence,length,holiday,description,world_event "
        "FROM game_event WHERE eventEntry=86");
    Require(bool(tavernCrawl), "The Zangarmarsh phase conditions require the real Tavern Crawl event");
    auto& events = const_cast<GameEventMgr::GameEventDataMap&>(sGameEventMgr->GetEventMap());
    events.resize(87);
    auto& event = events[86];
    Field* fields = tavernCrawl->Fetch();
    event.start = time_t(fields[0].GetUInt64());
    event.end = time_t(fields[1].GetUInt64());
    event.occurence = fields[2].GetUInt32();
    event.length = fields[3].GetUInt32();
    event.holiday_id = HolidayIds(fields[4].GetUInt32());
    event.description = fields[5].GetString();
    event.state = GameEventState(fields[6].GetUInt8());
}

void LoadEarlyOutland(bool fixed)
{
    std::string const quests = "(9349,9356,9361,9701,9702,9708,9709,9769,9781,9790,10016,10018,10022,10023,10482,10483,10484,10485,10791,10903,"
        "38807,40579,40705,41105,42120,45415,45843,46089,48066,48067,48079,49756,50242)";
    std::string const corpses = "(1554,16863,16871,16879,16880,16933,16964,16972,18117,18121,18132,18133,18213,18476,18477,18670)";
    std::string const objects = "(181385,182050,182256)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(11744,11917,12084,12167,12231,12751,13057,17291,17484,17495,17914,18021,18445,18501,"
        "19166,19560,19563,20253,20295,20711,22678,27819,32323)");
    shadow("gameobject", "map=530 AND zoneId IN(3483,3521) AND phaseMask=1 AND id IN" + objects);
    shadow("gameobject_template", "entry IN" + objects);
    shadow("gameobject_loot_template", "Entry IN(18236,182050,182256)");
    shadow("creature_loot_template", "Entry IN" + corpses);
    shadow("phase_definitions", "zoneId IN(3483,3519,3521)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(3483,3519,3521)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + corpses +
        ") OR (SourceTypeOrReferenceId=4 AND SourceGroup IN(18236,182050,182256))");
    shadow("spell_script_names", "spell_id=29200");

    LoadEarlyOutlandItemBindings();
    ApplyReleasedOutlandUpdate("2027_01_01_01_blades_edge_terokkar_quest_items.sql");
    if (fixed)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            ApplyEarlyOutlandMigration(std::getenv("LEGION_OUTLAND_COLLECTION_MIGRATION"));
            ApplyEarlyOutlandMigration(std::getenv("LEGION_HELBOAR_MEAT_MIGRATION"));
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 33, 50242);
    LoadMulgoreActors(false, Outland);
    LootIdSet used;
    Require(LootTemplates_Gameobject.LoadAndCollectLootIds(used) > 0, "The original object loot must load");

    LoadTavernCrawlConditionEvent();
    sConditionMgr->LoadConditions();
    RegisterEarlyOutlandItemScripts();
}

Creature& FindOutlandActor(Map& map, Actor const& actor)
{
    auto const* placement = sObjectMgr->GetCreatureData(actor.Spawn);
    Require(placement && placement->id == actor.Entry && placement->mapid == map.GetId(), "The original actor placement must exist");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), actor.Entry, actor.Spawn));
    Require(creature, "The original Outland creature must load");
    return *creature;
}

void AcceptAt(LootPlayer& player, Creature& giver, uint32 quest)
{
    VisitMulgore(player, giver);
    Require(player.InSamePhase(&giver), "The original questgiver must share the player's phase");
    Accept(player, giver, quest);
}

void Locked(LootPlayer& player, Creature& giver, uint32 quest)
{
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(quest), false), "This quest must remain ineligible before its prerequisite or for the wrong faction");
    AcceptAt(player, giver, quest);
    Require(!player.IsActiveQuest(quest), "The native accept packet must enforce quest admission");
}

void FinishAt(LootPlayer& player, Creature& receiver, uint32 quest)
{
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The required objectives must complete the original quest");
    VisitMulgore(player, receiver);
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest), "The native receiver must record the quest reward");
}

void LootCorpse(LootPlayer& player, Map& map, Material const& material, uint32 count, LootPet* pet)
{
    auto& creature = FindOutlandActor(map, {material.CreatureEntry, material.Spawn});
    VisitMulgore(player, creature);
    Require(player.InSamePhase(&creature), "The original loot source must share the player's phase");
    LootMaterial(player, map, material, count, pet, 250);
}

void LootPlacedObjects(LootPlayer& player, Map& map, uint32 entry, uint32 item, uint32 count, uint32 openingSpell = Opening)
{
    auto rows = WorldDatabase.Query(("SELECT guid FROM gameobject WHERE id=" + std::to_string(entry) + " ORDER BY guid").c_str());
    Require(bool(rows), "The original quest object placements must be loaded");
    do
    {
        uint32 const spawn = rows->Fetch()[0].GetUInt32();
        auto const* placement = sObjectMgr->GetGOData(spawn);
        Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original object placement must match its map");
        map.LoadGrid(placement->posX, placement->posY);
        auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
        if (!object || !object->isSpawned())
            continue;
        VisitMulgore(player, *object);
        Require(player.InSamePhase(object) && object->ActivateToQuest(&player), "The original quest object must be visible and eligible");
        for (uint32 tick = 0; tick < 40 && object->getLootState() == GO_NOT_READY; ++tick)
            object->Update(250);
        if (object->getLootState() != GO_READY)
            continue;
        Require(player.CastSpell(object, openingSpell, false) == SPELL_CAST_OK, "The client opening spell must accept the live object lock");
        Advance(player, 6000);
        Require(player.GetLootGUID() == object->GetGUID(), "The native opening spell must publish the original loot window");
        auto* loot = object->IsPersonal() ? player.GetPersonalLoot(object->GetGUID()) : &object->loot;
        Require(loot, "The original object must allocate its loot");
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& slot : response.Items)
            if (slot.Loot.ItemID == item)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot->GetGUID(), slot.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = object->GetGUID();
        player.GetSession()->HandleLootRelease(close);
        if (player.GetItemCount(item) == count)
            return;
    } while (rows->NextRow());
    Require(false, "The original placed objects must award the required item count");
}

void CheckCollection(LootPlayer& player, Map& map, LootPet* pet, Collection const& route, bool fixed, uint32 object = 0, Material const* retryLoot = nullptr)
{
    std::cout << "SITE Outland collection " << route.Quest << std::endl;
    auto& giver = FindOutlandActor(map, route.Giver);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest->ItemDrop[0] == (fixed ? route.Loot.Item : 0u) && quest->ItemDropQuantity[0] == (fixed ? route.Loot.Count : 0u),
        "The quest must load the expected collection cleanup metadata");
    Require(!player.HasQuestForItem(route.Loot.Item), "Inactive quests must not enable collection loot");
    AcceptAt(player, giver, route.Quest);
    Require(player.HasQuestForItem(route.Loot.Item), "The native offer must admit material loot");
    LootCorpse(player, map, route.Loot, 1, pet);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Loot.Item) == (fixed ? 0u : 1u) && !player.HasQuestForItem(route.Loot.Item),
        "The native abandon packet must produce the expected bag and eligibility state");
    if (!fixed)
        player.DestroyItemCount(route.Loot.Item, 1, true);
    AcceptAt(player, giver, route.Quest);
    Require(!player.GetItemCount(route.Loot.Item) && player.HasQuestForItem(route.Loot.Item), "The fresh attempt must begin at zero");
    if (object)
        LootPlacedObjects(player, map, object, route.Loot.Item, route.Loot.Count);
    else
        LootCorpse(player, map, retryLoot ? *retryLoot : route.Loot, route.Loot.Count, pet);
    Require(!player.HasQuestForItem(route.Loot.Item), "A complete quest must stop admitting more quest loot");
    FinishAt(player, giver, route.Quest);
    Require(!player.GetItemCount(route.Loot.Item), "The original turn-in must consume the material");
    std::cout << (fixed ? "PASS repaired abandonment and reward " : "PASS expected counterfactual retained quest loot ") << route.Quest << std::endl;
}

void CheckFollowUp(LootPlayer& player, Creature& giver, uint32 previous, uint32 next, uint32 item = 0)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(previous);
    auto const* followUp = sQuestDataStore->GetQuestTemplate(next);
    Require(player.GetNextQuest(giver.GetGUID(), quest) == followUp, "The original turn-in must point to its native follow-up");
    AcceptAt(player, giver, next);
    Require(player.IsActiveQuest(next), "The original giver must admit the follow-up");
    if (item)
        Require(player.GetItemCount(item) == 1, "The follow-up must supply its real item");
    Abandon(player, next);
    if (item)
        Require(!player.GetItemCount(item), "Abandonment must remove the follow-up item");
    std::cout << "PASS follow-up acceptance and abandon " << next << std::endl;
}

void CheckHelboar(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    std::cout << "SITE Outland quest " << Helboar << std::endl;
    auto& giver = FindOutlandActor(map, Legassi);
    CheckFollowUp(player, giver, Eggs.Quest, Helboar, Mixture);
    Require(!player.HasQuestForItem(Tainted), "An abandoned quest must not admit tainted meat");
    AcceptAt(player, giver, Helboar);
    Require(player.GetItemCount(Mixture) == 1, "A new attempt must supply exactly one mixture");
    auto const* spell = sSpellMgr->GetSpellInfo(Purify);
    Require(spell && spell->Reagents.Reagent[0] == Tainted && spell->Reagents.ReagentCount[0] == 1,
        "The original purification spell must consume one tainted meat");
    Material const sources[] = {{16863, 11917, Tainted, 8}, {16879, 12167, Tainted, 8}, {16880, 12231, Tainted, 8}};
    Locked(player, giver, 9356);
    if (!fixed)
    {
        Require(!player.HasQuestForItem(Tainted), "The original missing drop slot must block the ingredient despite the active quest");
        for (auto const& source : sources)
        {
            auto& boar = FindOutlandActor(map, {source.CreatureEntry, source.Spawn});
            VisitMulgore(player, boar);
            KillQuestLootSource(player, boar, player);
            TakeQuestCorpseLoot(player, boar, Tainted);
            Require(!player.GetItemCount(Tainted), "Original helboar corpses must reproduce the unavailable ingredient");
        }
        Abandon(player, Helboar);
        std::cout << "PASS expected counterfactual blocked native ingredient " << Helboar << std::endl;
        return;
    }

    auto purify = [&](uint32 count)
    {
        for (uint32 use = 0; use < 80 && player.GetItemCount(Purified) < count; ++use)
        {
            LootCorpse(player, map, sources[use % std::size(sources)], 1, pet);
            auto* item = player.GetItemByEntry(Mixture);
            Require(item, "The original mixture must remain available for retry");
            WorldPackets::Spells::ItemUse request{WorldPacket(CMSG_USE_ITEM)};
            request.itemGUID = item->GetGUID();
            request.bagIndex = item->GetBagSlot();
            request.slot = item->GetSlot();
            request.Cast.SpellID = Purify;
            player.GetSession()->HandleUseItemOpcode(request);
            Advance(player, 6000);
            Require(!player.GetItemCount(Tainted), "Each native purification attempt must consume exactly one real reagent");
        }
        Require(player.GetItemCount(Purified) == count, "Native purification must supply the required meat through its ordinary outcomes");
    };
    purify(1);
    LootCorpse(player, map, sources[0], 1, pet);
    Abandon(player, Helboar);
    Require(!player.GetItemCount(Tainted) && !player.GetItemCount(Purified) && !player.GetItemCount(Mixture),
        "Abandonment must remove both forms of meat and the provided mixture");
    AcceptAt(player, giver, Helboar);
    purify(8);
    Require(!player.HasQuestForItem(Tainted), "A complete quest must stop admitting the ingredient");
    Locked(player, giver, 9356);
    FinishAt(player, giver, Helboar);
    Require(!player.GetItemCount(Purified) && !player.GetItemCount(Mixture), "The original turn-in must consume the mixture and purified meat");
    CheckFollowUp(player, giver, Helboar, 9356);
    std::cout << "PASS repaired helboar loot, purification, abandonment and reward " << Helboar << std::endl;
}

void CheckEarlyOutland()
{
    bool const fixed = std::getenv("LEGION_OUTLAND_COLLECTION_MIGRATION") != nullptr;
    LoadEarlyOutland(fixed);
    uint32 guid = fixed ? 361382 : 361378;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Outland, 322, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, Legassi);
        LootPlayer player(KeepSession(map, "Early Outland collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(65);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        if (petFinisher)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            checks(player, map, &pet);
            player.SetMinion(&pet, false);
        }
        else
            checks(player, map, nullptr);
    };
    run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        Locked(player, FindOutlandActor(map, Legassi), Helboar);
        CheckCollection(player, map, pet, Eggs, fixed, 181385);
        CheckHelboar(player, map, pet, fixed);
        auto& starter = FindOutlandActor(map, {16820, 11744});
        auto& receiver = FindOutlandActor(map, Ironridge);
        Locked(player, receiver, Talismans.Quest);
        Locked(player, receiver, Warlord.Quest);
        Locked(player, starter, 10483);
        player.SetRewardedQuest(10482);
        AcceptAt(player, starter, 10483);
        LootCorpse(player, map, Talismans.Loot, 1, pet);
        Locked(player, receiver, Talismans.Quest);
        FinishAt(player, receiver, 10483);
        Require(!player.GetItemCount(Talismans.Loot.Item), "Ill Omens must consume its one shared talisman");
        CheckCollection(player, map, pet, Talismans, fixed);
        CheckCollection(player, map, pet, Warlord, fixed);
        CheckFollowUp(player, receiver, Warlord.Quest, 10903);
    });
    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        auto& giver = FindOutlandActor(map, Leesa);
        Locked(player, giver, Fungi.Quest);
        Locked(player, giver, Mushrooms.Quest);
        player.SetRewardedQuest(9701);
        AcceptAt(player, giver, 9702);
        LootPlacedObjects(player, map, 182256, 24233, 10);
        Locked(player, giver, Fungi.Quest);
        FinishAt(player, giver, 9702);
        CheckCollection(player, map, pet, Fungi, fixed);
        CheckCollection(player, map, pet, Mushrooms, fixed, 182050);
        Locked(player, FindOutlandActor(map, Haalrun), AllianceWings.Quest);
        CheckCollection(player, map, pet, HordeWings, fixed);
    });
    auto ironjaw = [&](LootPlayer& player, Map& map, LootPet* pet, Collection const& route, uint32 previous, Material tails)
    {
        auto& giver = FindOutlandActor(map, route.Giver);
        Locked(player, giver, route.Quest);
        AcceptAt(player, giver, previous);
        LootCorpse(player, map, tails, tails.Count, pet);
        Locked(player, giver, route.Quest);
        FinishAt(player, giver, previous);
        CheckCollection(player, map, pet, route, fixed);
    };
    run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        auto& giver = FindOutlandActor(map, Haalrun);
        Locked(player, FindOutlandActor(map, HordeWings.Giver), HordeWings.Quest);
        Locked(player, giver, AllianceWings.Quest);
        AcceptAt(player, giver, 9781);
        Require(player.GetItemCount(25539) == 1, "Haalrun must issue his original item");
        auto& hydra = FindOutlandActor(map, {18213, 19166});
        VisitMulgore(player, hydra);
        for (int32 kill = 1; kill <= 10; ++kill)
        {
            if (!hydra.IsAlive())
            {
                hydra.Respawn(true, 0);
                hydra.Respawn();
                hydra.Update(2000);
            }
            KillQuestLootSource(player, hydra, player);
            Require(player.GetQuestObjectiveData(9781, 18213) == kill, "Each actual hydra death must count once");
        }
        Locked(player, giver, AllianceWings.Quest);
        FinishAt(player, giver, 9781);
        CheckCollection(player, map, pet, AllianceWings, fixed);
        ironjaw(player, map, pet, AllianceIronjaw, 10016, {18476, 20253, 25807, 12});
    });
    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        ironjaw(player, map, pet, HordeIronjaw, 10018, {18477, 20295, 25812, 12});
        CheckFollowUp(player, FindOutlandActor(map, HordeWorgGiver), HordeIronjaw.Quest, 10791, 31344);
    });
}
}

#ifndef EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEarlyOutland, false); }
#endif

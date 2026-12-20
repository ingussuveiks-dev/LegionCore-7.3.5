#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Introduction = 24459, InspectCrate = 749, LegacyVenture = 764, CurrentVenture = 26179, Documents = 4834;
constexpr uint32 SupplyCrate = 2908, CrateSpawn = 32689;
constexpr uint32 WorkerSpawns[] = {94067, 94611, 94612, 94613, 94614, 94615, 94616, 94617, 94618, 94620, 94621, 94622, 94623, 94624};
constexpr uint32 SupervisorSpawns[] = {94619, 94632, 94635, 94640, 94641, 94644};

void ApplyCaravanMigration(char const* migration)
{
    std::ifstream input(migration);
    Require(bool(input), "The staged Mulgore caravan migration is missing");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadCaravan(char const* migration, bool replayVentureBaseline = false, char const* ventureMigration = nullptr)
{
    std::string const quests = "(749,751,764,24459,26179,26180,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender", "gameobject_queststarter", "gameobject_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(749,751,764,24459,26180))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND zoneId=215 AND id IN(2978,2979,2988,3051,36644)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(2978,2979,3051) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(2978,2979,3051)");
    for (auto const* name : {"quest_template_addon", "conditions", "creature_queststarter"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The caravan regression requires local temporary tables");
    }
    // Replay the original admission for both comparisons even after deployment.
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=749 WHERE ID=24459 AND NextQuestID=0");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=24459 WHERE ID=749 AND PrevQuestID=0");
    WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry IN(749,24459) AND Comment IN('Morin Cloudstalker - only before The Ravaged Caravan','The Ravaged Caravan - direct offer','The Ravaged Caravan - after the accepted introduction')");
    if (migration)
        ApplyCaravanMigration(migration);
    if (replayVentureBaseline)
    {
        WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=26179 AND PrevQuestID=751");
        WorldDatabase.DirectExecute("INSERT INTO creature_queststarter (id,quest) SELECT 2988,764 WHERE NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE id=2988 AND quest=764)");
        if (ventureMigration)
            ApplyCaravanMigration(ventureMigration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    HashMapHolder<Pet>::SetSize(400);
}

void OfferDocuments(LootPlayer& player, GameObject& crate)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = crate.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = crate.GetGUID();
    accept.QuestID = Caravan;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

class CaravanPet : public LootPet
{
public:
    CaravanPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void HuntVentureCompany(LootPlayer& player, Map& map, Unit& finisher, uint32 entry, std::span<uint32 const> spawns)
{
    for (uint32 guid : spawns)
    {
        auto const* placement = sObjectMgr->GetCreatureData(guid);
        Require(placement && placement->id == entry, "The selected worker or supervisor must have its original placement");
        map.LoadGrid(placement->posX, placement->posY);
        auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, guid));
        Require(creature, "The selected worker or supervisor must load");
        if (!creature->IsAlive())
        {
            creature->Respawn(true, 0);
            creature->Respawn();
            creature->Update(2000);
        }
        VisitMulgore(player, *creature);
        if (&finisher != &player)
            finisher.NearTeleportTo(player.GetPosition());
        double const health = double(creature->GetHealth(&finisher));
        uint32 const damage = uint32(std::ceil(health * std::max(1.0f, creature->GetHealthMultiplierForTarget(&finisher)))) + 1;
        finisher.DealDamage(creature, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!creature->IsAlive(), "The selected worker or supervisor must die from the real finishing blow");
        Advance(player, 200);
    }
}

void CheckCaravanRoute(Map& map, bool fixed, bool withIntroduction)
{
    auto* morin = Spawn(map, 2988, 93809);
    auto* ahmo = Spawn(map, 36644, 93439);
    auto const* placement = sObjectMgr->GetGOData(CrateSpawn);
    Require(placement && placement->id == SupplyCrate, "The original Sealed Supply Crate must be placed");
    map.LoadGrid(placement->posX, placement->posY);
    auto* crate = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, SupplyCrate, CrateSpawn));
    Require(crate && crate->isSpawned() && crate->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER, "The original crate must be available as a questgiver");

    LootPlayer player(KeepSession(map, "Mulgore caravan"), map, withIntroduction ? 361413 : 361412, morin->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    uint32 const ventureQuest = morin->hasQuest(LegacyVenture) ? LegacyVenture : CurrentVenture;
    VisitMulgore(player, *morin);
    Accept(player, *morin, ventureQuest);
    Accept(player, *morin, Fizsprocket);
    Require(!player.IsActiveQuest(ventureQuest) && !player.IsActiveQuest(Fizsprocket), "Both mine offers must wait for the real documents reward");

    if (withIntroduction)
    {
        VisitMulgore(player, *ahmo);
        Accept(player, *ahmo, Introduction);
        Require(player.GetQuestStatus(Introduction) == QUEST_STATUS_COMPLETE, "Ahmo's original introduction must remain available");
        VisitMulgore(player, *morin);
        Accept(player, *morin, InspectCrate);
        Require(!player.IsActiveQuest(InspectCrate), "An accepted introduction must be delivered to Morin first");
        Reward(player, *morin, Introduction);
        Require(player.GetQuestRewardStatus(Introduction), "Morin must issue the accepted introduction reward");
        Accept(player, *morin, InspectCrate);
    }
    else
    {
        Accept(player, *morin, InspectCrate);
        Require(player.IsActiveQuest(InspectCrate) == fixed, "The direct Morin offer must agree with the staged optional introduction");
        if (!fixed)
        {
            std::cout << "EXPECTED COUNTERFACTUAL Morin blocked the direct caravan quest until Ahmo's reward" << std::endl;
            return;
        }
        Abandon(player, InspectCrate);
        VisitMulgore(player, *ahmo);
        Accept(player, *ahmo, Introduction);
        Require(player.IsActiveQuest(Introduction), "Ahmo may still offer the introduction after the uncompleted direct attempt is abandoned");
        Abandon(player, Introduction);
        VisitMulgore(player, *morin);
        Accept(player, *morin, InspectCrate);
        VisitMulgore(player, *ahmo);
        Accept(player, *ahmo, Introduction);
        Require(!player.IsActiveQuest(Introduction), "Ahmo must not send a player back to the work already accepted from Morin");
    }

    Require(player.GetQuestStatus(InspectCrate) == QUEST_STATUS_COMPLETE, "Morin must offer the original crate investigation");
    VisitMulgore(player, *crate);
    OfferDocuments(player, *crate);
    Require(!player.IsActiveQuest(Caravan) && !player.GetItemCount(Documents), "The crate must not grant documents before the inspection reward");
    WorldPackets::Quest::QuestGiverChooseReward investigate{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    investigate.QuestID = InspectCrate;
    investigate.QuestGiverGUID = crate->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(investigate);
    Require(player.GetQuestRewardStatus(InspectCrate), "The original supply crate must reward its investigation");

    if (withIntroduction)
    {
        FillCoinBags(player);
        OfferDocuments(player, *crate);
        Require(!player.IsActiveQuest(Caravan) && !player.GetItemCount(Documents), "A full inventory must leave the documents with the crate");
        player.DestroyItemCount(25, 1, true);
    }
    OfferDocuments(player, *crate);
    Require(player.GetQuestStatus(Caravan) == QUEST_STATUS_COMPLETE && player.GetItemCount(Documents) == 1,
        "The crate must provide exactly one real set of documents");
    Abandon(player, Caravan);
    Require(!player.GetItemCount(Documents), "Abandoning the delivery must remove the original documents");
    OfferDocuments(player, *crate);
    Require(player.GetItemCount(Documents) == 1, "A retry must supply the documents once");
    VisitMulgore(player, *morin);
    Reward(player, *morin, Caravan);
    Require(player.GetQuestRewardStatus(Caravan) && !player.GetItemCount(Documents), "Morin must accept and consume the real documents");
    if (!withIntroduction)
    {
        VisitMulgore(player, *ahmo);
        Accept(player, *ahmo, Introduction);
        Require(!player.IsActiveQuest(Introduction), "The obsolete introduction must also stay closed after the entire delivery");
        VisitMulgore(player, *morin);
    }

    Accept(player, *morin, ventureQuest);
    Accept(player, *morin, Fizsprocket);
    Require(player.IsActiveQuest(ventureQuest) && player.IsActiveQuest(Fizsprocket), "The real documents reward must open both original mine offers");
    std::unique_ptr<CaravanPet> pet;
    if (withIntroduction)
        pet = std::make_unique<CaravanPet>(player, map);
    Unit& finisher = pet ? static_cast<Unit&>(*pet) : player;
    std::span<uint32 const> workers(WorkerSpawns);
    HuntVentureCompany(player, map, finisher, 2978, ventureQuest == LegacyVenture ? workers : workers.first(7));
    if (ventureQuest == LegacyVenture)
    {
        Require(player.GetQuestStatus(ventureQuest) == QUEST_STATUS_INCOMPLETE, "Worker deaths alone must not satisfy the historical supervisor objective");
        HuntVentureCompany(player, map, finisher, 2979, SupervisorSpawns);
    }
    Require(player.GetQuestStatus(ventureQuest) == QUEST_STATUS_COMPLETE, "Mine deaths must credit their actual owner");
    LootMaterial(player, map, FizsprocketMaterials[0], 1);
    VisitMulgore(player, *morin);
    Reward(player, *morin, ventureQuest);
    Reward(player, *morin, Fizsprocket);
    Require(player.GetQuestRewardStatus(ventureQuest) && player.GetQuestRewardStatus(Fizsprocket) && !player.GetItemCount(4819), "Both mine rewards must remain available after genuine kills and loot");
    std::cout << "PASS " << (withIntroduction ? "guided" : "direct") << " caravan, real documents, mine kills and Morin rewards" << std::endl;
}

void CheckCaravan()
{
    char const* migration = std::getenv("LEGION_MULGORE_CARAVAN_UPDATE");
    LoadCaravan(migration);
    Map map(1, 320, 0, DIFFICULTY_NONE);
    CheckCaravanRoute(map, bool(migration), false);
    CheckCaravanRoute(map, bool(migration), true);
}
}

#ifndef MULGORE_CARAVAN_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCaravan, false); }
#endif

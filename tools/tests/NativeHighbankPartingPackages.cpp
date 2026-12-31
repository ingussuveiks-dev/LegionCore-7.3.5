#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#undef TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();
void AddSC_twilight_shores();

namespace
{
constexpr uint32 Packages = 28592, Explosives = 64669, Plant = 91976, Package = 49384;
constexpr uint32 Sites[] = {107397, 107398, 107399};
constexpr uint32 Credits[] = {49381, 49380, 49144};

void LoadPackages(char const* migration)
{
    std::string const quests = "(28592,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Highbank checks require private table shadows");
    };

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest=28592");
    shadow("creature_questender", "quest=28592");
    shadow("creature", "guid IN(154114,260979)");
    shadow("creature_template", "1=1");
    shadow("smart_scripts", "entryorguid=49384 AND source_type=0");
    shadow("spell_script_names", "spell_id=91976");
    shadow("gameobject", "guid IN(107397,107398,107399) AND map=0 AND zoneId=4922");
    shadow("gameobject_template", "entry IN(301320,301321,301322)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR (SourceTypeOrReferenceId=22 AND SourceEntry=49384)");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    if (migration)
    {
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Highbank package migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=49384");
    Require(rows && rows->Fetch()[0].GetUInt64() == (migration ? 0u : 3u), "The old or repaired Highbank timers must match the test variant");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 12, 50242);
    LoadMulgoreActors(false);
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (migration)
        AddSC_twilight_shores();
    else
        AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    if (!migration)
        sSmartScriptMgr->LoadSmartAIFromDB();
}

void ActivatePackages(LootPlayer& player, Creature& ticker)
{
    VisitMulgore(player, ticker);
    Accept(player, ticker, Packages);
    Require(player.IsActiveQuest(Packages) && player.GetItemCount(Explosives) == 1, "Ticker must give the real quest item");
}

void UsePackages(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Explosives);
    Require(item, "The original item is required for the native spell");
    auto const* spell = sSpellMgr->GetSpellInfo(Plant);
    Require(spell && spell->CastingReq.RequiresSpellFocus == 1706, "The original focus requirement must be retained");
    player.RemoveSpellCooldown(Plant);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Plant;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, spell->CalcCastTime(&player) + 100);
}

Creature* PlantedPackage(LootPlayer& player)
{
    auto* map = player.GetMap();
    for (auto const& guid : *player.GetSummonList(Package))
        if (auto* package = map->GetCreature(guid); package && package->IsInWorld() && !package->IsDespawn() && !package->IsQuestObjectExpired())
            return package;
    return nullptr;
}

void RequireCredits(LootPlayer const& player, uint8 count)
{
    for (uint8 index = 0; index < 3; ++index)
        Require(player.GetQuestObjectiveData(Packages, Credits[index]) == (index < count ? 1 : 0), "Highbank site or duplicate credit differs");
}

void CheckPackages()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadPackages(migration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* ticker = Spawn(map, 49379, 154114);
    auto* receiver = Spawn(map, 49002, 260979);
    LootPlayer planter(KeepSession(map, "Highbank planter"), map, 361447, ticker->GetPosition());
    LootPlayer visitor(KeepSession(map, "Highbank bystander"), map, 361448, ticker->GetPosition());
    for (auto* player : {&planter, &visitor})
    {
        PrepareVisitor(*player, RACE_ORC);
        player->SetLevel(85);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->GetSession()->SetServerControlledPlayer();
    }

    ActivatePackages(planter, *ticker);
    ActivatePackages(visitor, *ticker);
    UsePackages(planter);
    Require(!PlantedPackage(planter), "The item cannot plant away from a Highbank focus");
    auto& boat = CollectionSource(map, Sites[0]);
    VisitMulgore(planter, boat);
    VisitMulgore(visitor, boat);
    Require(planter.GetAreaId() == 5140 && boat.GetAreaId() == 5140, "The original boat focus must resolve to Highbank");
    UsePackages(planter);
    auto* package = PlantedPackage(planter);
    Require(package && package->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Plant && package->IsWithinDistInMap(&boat, 3.0f),
        "The original spell must publish an actual package at the selected focus");
    RequireCredits(planter, 0);
    RequireCredits(visitor, 0);
    if (!migration)
    {
        package->Update(1100);
        RequireCredits(planter, 1);
        RequireCredits(visitor, 1);
        std::cout << "PASS expected counterfactual: one boat cast granted boat credit to the planter and an unrelated nearby player" << std::endl;
        return;
    }

    Require(package->HasQuestObjectScope() && !visitor.canSeeOrDetect(package), "The planted package must be private to the accepted quest owner");
    UsePackages(planter);
    Require(planter.GetSummonList(Package)->size() == 1, "The same focus cannot publish two pending packages for the planter");
    RequireCredits(planter, 0);
    Abandon(planter, Packages);
    package->Update(1100);
    RequireCredits(planter, 0);
    RequireCredits(visitor, 0);
    Require(!PlantedPackage(planter), "Abandonment must cancel the pending owned package");

    ActivatePackages(planter, *ticker);
    for (uint8 index = 0; index < 3; ++index)
    {
        auto& focus = CollectionSource(map, Sites[index]);
        VisitMulgore(planter, focus);
        VisitMulgore(visitor, focus);
        UsePackages(planter);
        std::list<Creature*> packages;
        focus.GetCreatureListWithEntryInGrid(packages, Package, 3.0f);
        auto found = std::find_if(packages.begin(), packages.end(), [&](Creature const* actor)
        {
            auto const* summon = actor->ToTempSummon();
            return summon && summon->GetSummonerGUID() == planter.GetGUID() && !summon->IsDespawn() &&
                !summon->IsQuestObjectExpired() && summon->IsWithinDistInMap(&focus, 3.0f);
        });
        Require(found != packages.end(), "A distinct original focus must publish the next package");
        RequireCredits(planter, index);
        (*found)->Update(1100);
        RequireCredits(planter, index + 1);
        RequireCredits(visitor, 0);
        UsePackages(planter);
        RequireCredits(planter, index + 1);
    }
    Require(planter.GetQuestStatus(Packages) == QUEST_STATUS_COMPLETE, "Only the three separate placements must complete the original quest");
    VisitMulgore(planter, *receiver);
    Reward(planter, *receiver, Packages);
    Require(planter.GetQuestRewardStatus(Packages) && !planter.GetItemCount(Explosives), "Ticker must reward the completed planting and collect the item");
    std::cout << "PASS repaired native focus selection, private placement, abandonment, three site credits and Ticker reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPackages, false); }

#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "SpellPackets.h"

void AddSC_twilight_mortar();

namespace
{
constexpr uint32 BlastHim = 27606, BloodInTheSurf = 27584, Shells = 27586;
constexpr uint32 Conch = 61928, UseConchSpell = 85784, HethJatar = 46009, OriginalBoss = 250639;
Position const Encounter{-3608.64f, -6238.02f, 1.17154f, 1.99376f};

void LoadBlastHim(char const* migration, char const* mortarMigration)
{
    std::string const quests = "(27584,27586,27606,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Blast Him! requires private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest=27606");
    shadow("creature_questender", "quest=27606");
    shadow("creature", "guid IN(152904,250639)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry=27606) OR (SourceTypeOrReferenceId=17 AND SourceEntry=85784)");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    shadow("event_scripts", "id=26466");
    if (mortarMigration)
    {
        shadow("creature_template", "1=1");
        shadow("spell_script_names", "spell_id=85774");
    }
    for (auto file : {migration, mortarMigration})
    {
        if (!file)
            continue;
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(file);
            Require(bool(input), "The staged conch migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto const event = WorldDatabase.Query("SELECT COUNT(*) FROM event_scripts WHERE id=26466 AND command=10 AND datalong=46009");
    Require(event && event->Fetch()[0].GetUInt32() == (migration ? 1 : 0), "The shared native conch encounter must have one event");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14, 50242);
    LoadMulgoreActors(false);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    sConditionMgr->LoadConditions();
    if (migration)
        sScriptDataStore->LoadEventScripts();
    if (mortarMigration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_twilight_mortar();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void BlowConch(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Conch);
    auto const* spell = sSpellMgr->GetSpellInfo(UseConchSpell);
    Require(item && spell && spell->CastingReq.RequiresSpellFocus == 1689, "The original conch and original banner spell are required");
    player.RemoveSpellCooldown(UseConchSpell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = UseConchSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, spell->CalcCastTime(&player) + 100);
}

std::vector<Creature*> EncounterCreatures(GameObject& banner)
{
    std::list<Creature*> actors;
    banner.GetCreatureListWithEntryInGrid(actors, HethJatar, 120.0f);
    std::vector<Creature*> result;
    for (auto* actor : actors)
        if (actor->IsAlive() && !actor->IsDespawn())
            result.push_back(actor);
    return result;
}

void CheckMortar(Creature& boss, LootPlayer& player, LootPlayer& witness)
{
    player.DealDamage(&boss, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    boss.AI()->AttackStart(&player);
    boss.AI()->UpdateAI(4000);
    auto* marker = boss.FindNearestCreature(46015, 50.0f, true);
    Require(marker && marker->ToTempSummon() && marker->ToTempSummon()->GetSummonerGUID() == boss.GetGUID() &&
        marker->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 85778, "Combat must publish the original mortar warning actor");
    auto const initialHealth = boss.GetHealth();
    auto const witnessHealth = witness.GetHealth();
    Position outside = marker->GetPosition();
    outside.m_positionX += 25.0f;
    boss.NearTeleportTo(outside);
    boss.GetMap()->MoveAllCreaturesInMoveList();
    boss.AI()->UpdateAI(2500);
    marker->Unit::Update(1500);
    Require(boss.GetHealth() == initialHealth, "A boss outside the marked radius must avoid the real shell");
    marker->Update(2000);

    boss.NearTeleportTo(Encounter);
    boss.GetMap()->MoveAllCreaturesInMoveList();
    boss.AI()->UpdateAI(5500);
    auto* next = boss.FindNearestCreature(46015, 50.0f, true);
    Require(next && next != marker, "The next shell must have a fresh distinct warning");
    boss.NearTeleportTo(next->GetPosition());
    boss.GetMap()->MoveAllCreaturesInMoveList();
    boss.AI()->UpdateAI(2500);
    next->Unit::Update(1500);
    Require(boss.GetHealth() < initialHealth && boss.IsAlive() && witness.GetHealth() == witnessHealth &&
        !player.GetQuestObjectiveData(BlastHim, HethJatar) && !witness.GetQuestObjectiveData(BlastHim, HethJatar),
        "The original barrage must only harm the lured boss and leave its kill objective in progress");
    std::cout << "PASS original mortar warning, missed shell and damage to the lured boss inside the blast" << std::endl;
}

void CheckBlastHim()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    char const* mortarMigration = std::getenv("LEGION_TWILIGHT_MORTAR_MIGRATION");
    LoadBlastHim(migration, mortarMigration);
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& questgiver = *Spawn(map, 45983, 152904);
    auto& banner = CollectionSource(map, 103588);
    map.LoadGrid(Encounter.GetPositionX(), Encounter.GetPositionY());
    LootPlayer player(KeepSession(map, "Conch user"), map, 361459, questgiver.GetPosition());
    LootPlayer witness(KeepSession(map, "Conch witness"), map, 361460, questgiver.GetPosition());
    for (auto* visitor : {&player, &witness})
    {
        PrepareVisitor(*visitor, RACE_ORC);
        visitor->SetLevel(85);
        visitor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        visitor->GetSession()->SetServerControlledPlayer();
    }

    auto const* quest = sQuestDataStore->GetQuestTemplate(BlastHim);
    Require(quest, "The original conch quest must load");
    if (!migration)
    {
        Require(player.CanTakeQuest(quest, false) && EncounterCreatures(banner).size() == 1 &&
            EncounterCreatures(banner).front()->GetDBTableGUIDLow() == OriginalBoss,
            "The original quest must show premature admission and an already standing boss");
        std::cout << "PASS expected counterfactual: Blast Him! offered early and its boss spawned before the conch" << std::endl;
        return;
    }
    Require(!player.CanTakeQuest(quest, false) && EncounterCreatures(banner).empty(), "The boss and the offer must both wait");
    player.SetRewardedQuest(BloodInTheSurf);
    witness.SetRewardedQuest(Shells);
    Require(!player.CanTakeQuest(quest, false) && !witness.CanTakeQuest(quest, false), "Neither beach quest alone may unlock the conch");
    player.SetRewardedQuest(Shells);
    VisitMulgore(player, questgiver);
    Accept(player, questgiver, BlastHim);
    BlowConch(player);
    Require(EncounterCreatures(banner).empty(), "The actual item used away from the banner must do nothing");

    VisitMulgore(player, banner);
    BlowConch(player);
    auto bosses = EncounterCreatures(banner);
    Require(bosses.size() == 1 && bosses.front()->ToTempSummon() && bosses.front()->GetExactDist(&Encounter) < 1.f,
        "The original item and focus must publish one shared boss at the original position");
    auto& boss = *bosses.front();
    Require(!player.GetQuestObjectiveData(BlastHim, HethJatar), "Summoning the boss must award no kill credit");
    witness.SetRewardedQuest(BloodInTheSurf);
    VisitMulgore(witness, questgiver);
    Accept(witness, questgiver, BlastHim);
    VisitMulgore(witness, banner);
    BlowConch(witness);
    Require(EncounterCreatures(banner).size() == 1, "A second eligible player must join the shared encounter without duplicating the boss");

    VisitMulgore(player, boss);
    if (mortarMigration)
        CheckMortar(boss, player, witness);
    LootPet pet(player, map);
    pet.SetOwnerGUID(ObjectGuid::Empty);
    player.SetMinion(&pet, true);
    pet.SetOwnerGUID(player.GetGUID());
    pet.setFaction(player.getFaction());
    Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The native pet must be registered to its owner");
    auto scaledHealth = double(boss.GetHealth(&pet)) * std::max(1.0f, boss.GetHealthMultiplierForTarget(&pet));
    pet.DealDamage(&boss, uint32(std::ceil(scaledHealth)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    player.SetMinion(&pet, false);
    Advance(player, 200);
    Advance(witness, 200);
    std::cout << "SITE pet final blow alive " << boss.IsAlive() << " owner credit " << player.GetQuestObjectiveData(BlastHim, HethJatar)
              << " witness credit " << witness.GetQuestObjectiveData(BlastHim, HethJatar) << std::endl;
    Require(!boss.IsAlive() && player.GetQuestStatus(BlastHim) == QUEST_STATUS_COMPLETE && !witness.GetQuestObjectiveData(BlastHim, HethJatar),
        "A real pet final blow must advance its questing owner and leave the uninvolved witness alone");
    VisitMulgore(player, questgiver);
    Reward(player, questgiver, BlastHim);
    Require(player.GetQuestRewardStatus(BlastHim) && !player.GetItemCount(Conch), "Return must reward the kill and collect the conch");
    std::cout << "PASS repaired native conch, both prerequisites, shared spawn deduplication, pet final blow and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBlastHim, false); }

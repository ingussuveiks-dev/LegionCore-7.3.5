#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 CoreDelivery = 14310;
constexpr uint32 Samples = 14370;
constexpr uint32 Snack = 14371;
constexpr uint32 Giants = 14377;
constexpr uint32 Sample = 49207;
constexpr uint32 Carcass = 49208;
constexpr uint32 Meal = 49211;
constexpr uint32 Formation = 152620;
constexpr uint32 LegacyAzsharite = 3602;
constexpr uint32 LegacySample = 10714;

void LoadGreelyCollections(char const* migration)
{
    std::string const quests = "(3602,14310,14370,14371,14377,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(98680,98290,98698)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=16 AND id=152620");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=152620");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=9819");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36304)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14370,14371,14377)) OR (SourceTypeOrReferenceId=4 AND SourceGroup=9819)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    if (migration)
    {
        for (auto const* name : {"quest_template", "conditions"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migrations require isolated quest and conditions tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Greely migrations are required");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 12);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

GameObject& FindFormation(Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Formation && placement->zoneId == 16, "The original Azsharite formation placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Formation, spawn));
    Require(source && source->IsInWorld(), "The placed Azsharite formation must be present");
    return *source;
}

bool LootRequestedItem(LootPlayer& player, Loot& loot, uint32 item)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& row) { return row.Loot.ItemID == item; });
    if (slot == response.Items.end())
        return false;

    auto const count = player.GetItemCount(item);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), slot->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(item) == count + 1, "A real quest loot slot must grant one item");
    return true;
}

bool GatherFormation(LootPlayer& player, GameObject& source, uint32 item)
{
    VisitMulgore(player, source);
    source.Update(10000);
    Require(source.GetGOInfo()->GetLockId() == 43 && source.isSpawned(), "The spawned formation with its original lock is required");
    player.CastSpell(&source, 6478, false);
    Tick(player, 6000);
    Require(player.GetLootGUID() == source.GetGUID(), "The original shared formation must allow ordinary opening");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native formation loot is missing");
    bool const gathered = LootRequestedItem(player, *loot, item);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return gathered;
}

class GreelyHuntingPet : public LootPet
{
public:
    GreelyHuntingPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        m_ControlledByPlayer = true;
    }
};

void HuntMistwing(LootPlayer& player, Unit& finisher, Creature& mistwing)
{
    VisitMulgore(player, mistwing);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    Require(finisher.IsValidAttackTarget(&mistwing), "The placed Mistwing must be attackable");
    auto const damage = uint32(std::ceil(double(mistwing.GetHealth(&finisher)) * std::max(1.0f, mistwing.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&mistwing, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!mistwing.IsAlive(), "The original Mistwing must die to the real final hit");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = mistwing.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    for (auto* loot : {&mistwing.loot, player.GetPersonalLoot(mistwing.GetGUID())})
        if (loot && LootRequestedItem(player, *loot, Carcass))
            break;
    player.GetSession()->DoLootRelease(mistwing.GetGUID());
    mistwing.RemoveCorpse(false);
    mistwing.Respawn();
    mistwing.Update(500);
    Require(mistwing.IsAlive(), "The original Mistwing must respawn for the next kill");
}

void CheckGreelyCollections()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_GREELY_MIGRATION");
    bool const gates = std::getenv("LEGION_AZSHARA_GREELY_REQUIRE_GATES");
    LoadGreelyCollections(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& greely = *Spawn(map, 36077, 98680);
    auto& mistwing = *Spawn(map, 36304, 98290);
    auto& secondMistwing = *Spawn(map, 36304, 98698);
    std::vector<GameObject*> formations;
    for (uint32 spawn : {34703,34749,34894,34901,34917,103646,103647,103648,103660})
        formations.push_back(&FindFormation(map, spawn));
    LootPlayer player(KeepSession(map, "Greely collection worker"), map, 361447, greely.GetPosition());
    LootPlayer other(KeepSession(map, "Greely alternate route"), map, 361448, greely.GetPosition());
    for (auto* actor : {&player, &other})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(22);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    VisitMulgore(player, greely);
    auto const* samples = sQuestDataStore->GetQuestTemplate(Samples);
    auto const* snack = sQuestDataStore->GetQuestTemplate(Snack);
    auto const* giants = sQuestDataStore->GetQuestTemplate(Giants);
    Require(player.CanTakeQuest(samples, false) == !gates && player.CanTakeQuest(snack, false) == !gates &&
        player.CanTakeQuest(giants, false) == !gates, "Greely's offers must reflect the actual progression gates");

    other.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(LegacyAzsharite), nullptr);
    Require(!GatherFormation(other, *formations[0], Sample), "The shared formation cannot give the modern sample to the legacy quest");
    Require(GatherFormation(other, *formations[1], LegacySample), "The formation must retain its genuine loot for the separate legacy objective");
    HuntMistwing(player, player, mistwing);
    Require(!player.GetItemCount(Carcass), "A Mistwing must not yield the quest carcass before acceptance");

    // The core escort and turn-in have a separate native regression.
    player.SetRewardedQuest(CoreDelivery);
    VisitMulgore(player, greely);
    if (gates)
    {
        Accept(player, greely, Giants);
        Require(!player.IsActiveQuest(Giants) && !player.GetItemCount(Meal), "The core reward alone must not issue the giant's meal");
    }
    Accept(player, greely, Samples);
    Accept(player, greely, Snack);
    Require(player.GetQuestStatus(Samples) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Snack) == QUEST_STATUS_INCOMPLETE,
        "The existing Greely offers must be reachable after the core reward");
    Require(GatherFormation(player, *formations[2], Sample), "An eligible player must collect the Azsharite Sample from the actual formation");
    VisitMulgore(player, mistwing);
    {
        GreelyHuntingPet pet(player, map);
        for (uint32 kill = 0; kill < 30 && !player.GetItemCount(Carcass); ++kill)
            HuntMistwing(player, pet, mistwing);
    }
    Require(player.GetItemCount(Carcass) == 1, "The actual pet kill must give the eligible hunter the original carcass");
    Abandon(player, Samples);
    Require(player.GetItemCount(Carcass) == 1 && player.IsActiveQuest(Snack), "Abandoning the samples must preserve the separate snack attempt and its carcass");
    Abandon(player, Snack);
    auto const samplesAfter = player.GetItemCount(Sample);
    auto const carcassesAfter = player.GetItemCount(Carcass);
    std::cout << "POINT Greely quest items after abandon samples=" << samplesAfter << " carcasses=" << carcassesAfter << std::endl;
    if (!migration)
    {
        Require(samplesAfter == 1 && carcassesAfter == 1, "Starting data must reproduce both abandoned quest items");
        std::cout << "EXPECTED COUNTERFACTUAL Original Greely collection quests retain a sample and a carcass after abandonment\n";
        return;
    }
    Require(!samplesAfter && !carcassesAfter, "Each abandoned attempt must remove its own collected item");
    VisitMulgore(player, greely);
    Accept(player, greely, Samples);
    Accept(player, greely, Snack);
    for (auto* source : std::span(formations).subspan(3,5))
        Require(GatherFormation(player, *source, Sample), "Every eligible retry formation must yield its sample");
    Require(player.GetQuestStatus(Samples) == QUEST_STATUS_COMPLETE && !GatherFormation(player, *formations[8], Sample),
        "Five actual samples must complete the original quest and stop further sample loot");
    VisitMulgore(player, greely);
    Reward(player, greely, Samples);
    Require(player.GetQuestRewardStatus(Samples) && !player.GetItemCount(Sample), "Greely's original reward must consume the five samples");
    if (gates)
    {
        Accept(player, greely, Giants);
        Require(!player.IsActiveQuest(Giants) && !player.GetItemCount(Meal), "Samples alone must not issue the giant's meal");
        other.SetRewardedQuest(CoreDelivery);
        other.SetRewardedQuest(Snack);
        VisitMulgore(other, greely);
        Accept(other, greely, Giants);
        Require(!other.IsActiveQuest(Giants) && !other.GetItemCount(Meal), "Carcasses alone must not issue the giant's meal");
    }
    for (uint32 kill = 0; kill < 50 && player.GetQuestStatus(Snack) == QUEST_STATUS_INCOMPLETE; ++kill)
        HuntMistwing(player, player, secondMistwing);
    Require(player.GetQuestStatus(Snack) == QUEST_STATUS_COMPLETE && player.GetItemCount(Carcass) == 8,
        "Eight carcasses from direct kills must fulfill the ordinary quest");
    HuntMistwing(player, player, secondMistwing);
    Require(player.GetItemCount(Carcass) == 8, "Completed owners must not loot a ninth carcass");
    VisitMulgore(player, greely);
    Reward(player, greely, Snack);
    Require(player.GetQuestRewardStatus(Snack) && !player.GetItemCount(Carcass), "Greely's original reward must consume the eight carcasses");
    Accept(player, greely, Giants);
    Require(player.IsActiveQuest(Giants) && player.GetItemCount(Meal) == 1, "Both genuine hand-ins must lead to Greely's original giant meal");
    Abandon(player, Giants);
    Require(!player.GetItemCount(Meal), "The giant's native provided item must still be removed on abandon");
    std::cout << "PASS Greely formations, shared legacy loot, Mistwing drops, abandonment, retry, both rewards and the giant's meal; gates=" << gates << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGreelyCollections, false); }

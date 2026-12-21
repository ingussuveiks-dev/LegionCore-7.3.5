#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "Vehicle.h"

void AddSC_lost_isles_weed_whacker();

namespace
{
constexpr uint32 ViciousVale = 14235, WeedWhacker = 14236, BackToAggra = 14303, TheEnemyOfMyEnemy = 14234;
constexpr uint32 Tool = 49108, Activate = 68211, Mower = 68212, Buff = 68824, Damage = 68213;
constexpr uint32 PoisonSpitter = 35896, Freezya = 35897, StrangleVine = 35995, ChannelActor = 35903;
constexpr uint32 RewardScout = 35918;

class ValePet : public LootPet
{
public:
    ValePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseMask(owner.GetPhaseMask(), false);
        NearTeleportTo(owner.GetPosition());
    }
};

void LoadWeedWhacker(bool baseline)
{
    std::string const quests = "(14014,14234,14235,14236,14237,14245,14303,14474,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template_addon", "creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + (std::string_view(name).starts_with("quest_") ? "ID" : "quest") + " IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND (guid IN(190057,240128,190475,190100,190101,190102) OR (areaId=4780 AND id IN(35896,35897,35995)))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35875,35893,35894,35918)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35893,35896,35897,35903,35918,35995)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(35896,35897,35904,35995)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=195201 AND map=648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195201");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35904)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14235,14236,14303)) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(68211,68212,68213,68214,68215,68216,68217,68286,68287,68289,68824))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE (spell=67851 AND quest_start=14014) OR quest_start=14236");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68211,68212,68213,68214,68215,68216,68217,68286,68287,68289,68824)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(68286,68287)");
    for (auto const* name : {"spell_area", "spell_script_names", "creature_template"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Weed Whacker fixtures must use isolated data");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE spell=67851 AND quest_start=14014 AND quest_end=14237 AND quest_end_status=74");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        char const* migration = std::getenv("LEGION_LOST_ISLES_WEED_WHACKER_MIGRATION");
        Require(migration, "The isolated native route needs the staged migration");
        std::ifstream input(migration);
        Require(bool(input), "The staged migration must be readable");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                statements.push_back(std::move(statement));
        for (unsigned pass = 0; pass < 2; ++pass)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto rows = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM spell_script_names WHERE spell_id IN(68212,68213)),"
        "(SELECT COUNT(*) FROM spell_area WHERE spell IN(68212,68824) AND area=4780 AND quest_start=14236 AND quest_start_status=10)");
    Require(rows && rows->Fetch()[0].GetUInt64() == (baseline ? 0 : 2) && rows->Fetch()[1].GetUInt64() == (baseline ? 0 : 2),
        "Two applications must retain one set of script bindings and both area rows");

    LoadMulgoreQuestTemplates(quests, 10);
    LoadMulgoreActors();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 13000000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(12950000);
    sObjectMgr->LoadCreatureTemplateAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isles_weed_whacker();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void UseTool(LootPlayer& player)
{
    auto const* use = sSpellMgr->GetSpellInfo(Activate);
    for (unsigned pulse = 0; pulse < 160 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(use) || player.HasSpellCooldown(Activate)); ++pulse)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    Item* item = player.GetItemByEntry(Tool);
    Require(item && item->IsInWorld(), "Kilag must give the carried native mower item");
    WorldPackets::Spells::ItemUse useItem{WorldPacket(CMSG_USE_ITEM)};
    useItem.itemGUID = item->GetGUID();
    useItem.bagIndex = item->GetBagSlot();
    useItem.slot = item->GetSlot();
    useItem.Cast.SpellID = Activate;
    player.GetSession()->HandleUseItemOpcode(useItem);
    Tick(player, 50);
}

bool IsOff(LootPlayer& player)
{
    return !player.HasAura(Mower) && !player.HasAura(Buff) && !player.GetVehicleKit() && !Owned(player, ChannelActor);
}

Creature* FindPlant(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == LostIsles, "The authored Vale plant must exist");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(LostIsles, entry, spawn));
}

void CheckChannel(LootPlayer& player)
{
    auto* bunny = Owned(player, ChannelActor);
    if (bunny)
        for (unsigned tick = 0; tick < 10 && !player.HasAura(68214, bunny->GetGUID()); ++tick)
        {
            // Advance the actual deferred vehicle join and its actor lifecycle.
            bunny->Unit::Update(20);
            bunny->AI()->UpdateLifecycle(20);
        }
    if (!bunny || bunny->GetVehicleBase() != &player || !player.HasAura(68214, bunny->GetGUID()))
        std::cout << "POINT channel actor=" << (bunny != nullptr) << " seat=" << (bunny && bunny->GetVehicleBase() == &player)
            << " beam=" << (bunny && player.HasAura(68214, bunny->GetGUID())) << " ride=" << (bunny && player.HasAura(68217, bunny->GetGUID()))
            << " seat0=" << (player.GetVehicleKit() ? player.GetVehicleKit()->GetVehicleInfo()->SeatID[0] : 0) << std::endl;
    Require(bunny && bunny->GetVehicleBase() == &player && player.HasAura(68214, bunny->GetGUID()),
        "The native actor must ride the player's mower and provide its own beam");
}

void MowVale(LootPlayer& player, Map& map)
{
    for (auto [entry, spawn] : {std::pair{PoisonSpitter, 12924346u}, std::pair{StrangleVine, 240489u}})
    {
        auto* plant = FindPlant(map, entry, spawn);
        if (!plant || !plant->IsAlive())
            std::cout << "POINT expected active plant: entry=" << entry << " spawn=" << spawn << std::endl;
        Require(plant && plant->IsAlive(), "Select an untouched original plant for the alias check");
        VisitMulgore(player, *plant);
        auto const before = player.GetQuestObjectiveData(WeedWhacker, Freezya);
        Tick(player, 4000);
        Require(!plant->IsAlive() && player.GetQuestObjectiveData(WeedWhacker, Freezya) > before,
            "Each original alias species must die and count through native mower damage");
    }

    auto placements = WorldDatabase.Query("SELECT id,guid FROM creature WHERE map=648 AND areaId=4780 AND id IN(35896,35897,35995) ORDER BY guid");
    Require(placements && placements->GetRowCount() == 380, "All three placed plant populations must be available");
    do
    {
        if (player.GetQuestStatus(WeedWhacker) == QUEST_STATUS_COMPLETE)
            break;
        auto const fields = placements->Fetch();
        auto const* placement = sObjectMgr->GetCreatureData(fields[1].GetUInt64());
        if (placement->gameEvent || placement->pool)
            continue;
        auto* plant = FindPlant(map, fields[0].GetUInt32(), fields[1].GetUInt64());
        if (!plant || !plant->IsAlive())
            continue;
        Move(player, plant->GetPosition());
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        player.UpdateZone(zone, area);
        if (area != 4780)
            continue;
        if (!player.HasAura(Mower))
            UseTool(player);
        Tick(player, 4000);
        if (plant->IsAlive())
            std::cout << "POINT plant still alive: spawn=" << placement->guid << " zone=" << zone << " area=" << area
                << " plantArea=" << plant->GetAreaId() << " mower=" << player.HasAura(Mower) << " health=" << plant->GetHealth() << std::endl;
        Require(!plant->IsAlive(), "Every approached live Vale plant must die through actual mower pulses");
    } while (placements->NextRow());
    Require(player.GetQuestStatus(WeedWhacker) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(WeedWhacker, Freezya) == 100,
        "Native Vale deaths must complete the original 100-plant objective");
}

void CheckWeedWhacker()
{
    bool const baseline = std::getenv("LEGION_LOST_ISLES_WEED_WHACKER_BASELINE") != nullptr;
    LoadWeedWhacker(baseline);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& aggra = *Spawn(map, 35875, 190057);
    auto& kilag = *Spawn(map, 35893, 240128);
    LootPlayer player(KeepSession(map, "Vicious Vale Weed Whacker"), map, 361410, aggra.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(8);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(GetOurStuffBack);
    player.SetRewardedQuest(TheEnemyOfMyEnemy);
    player.SetQuestUpdate(GetOurStuffBack);
    VisitMulgore(player, aggra);
    Accept(player, aggra, ViciousVale);
    Require(player.IsActiveQuest(ViciousVale), "Aggra must offer the Vicious Vale after the field journal");
    VisitMulgore(player, kilag);
    Reward(player, kilag, ViciousVale);
    Require(player.GetQuestRewardStatus(ViciousVale), "Kilag must reward the Vicious Vale handoff");
    Accept(player, kilag, WeedWhacker);
    Require(player.GetQuestStatus(WeedWhacker) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Tool, 1), "Kilag must admit Weed Whacker and provide the tool");

    VisitMulgore(player, kilag);
    std::cout << "POINT Kilag area=" << player.GetAreaId() << " phase=" << player.GetPhaseMask() << std::endl;
    UseTool(player);
    Require(player.HasAura(Mower) && player.HasAura(Buff) && player.GetVehicleKit(), "The existing native tool cast must activate the mower and movement kit");
    if (baseline)
        Require(!Owned(player, ChannelActor), "The old cast must reproduce the missing channel actor");
    else
        CheckChannel(player);
    auto& plant = *Spawn(map, Freezya, 12924590);
    VisitMulgore(player, plant);
    auto& cat = *Spawn(map, 35904, 190475);
    map.CreatureRelocation(&cat, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ(), player.GetOrientation());
    auto const catHealth = cat.GetHealth();
    auto const* aura = sSpellMgr->GetSpellInfo(Mower);
    auto const* pulse = sSpellMgr->GetSpellInfo(Damage);
    std::cout << "POINT mower duration=" << aura->GetDuration() << " period=" << aura->Effects[EFFECT_1]->ApplyAuraPeriod
        << " damage radius=" << pulse->Effects[EFFECT_1]->CalcRadius(&player) << " plant health=" << plant.GetHealth() << std::endl;
    Tick(player, 5000);
    Require(!plant.IsAlive() && player.GetQuestObjectiveData(WeedWhacker, Freezya) > 0, "The existing periodic damage must actually kill and count an original plant");
    Require(cat.InSamePhase(&player) && (baseline ? cat.GetHealth() < catHealth : cat.GetHealth() == catHealth),
        "The focused periodic effect must exclude a colocated nonplant hostile");
    VisitMulgore(player, aggra);
    Tick(player, 200);
    std::cout << "POINT returned: zone=" << player.GetZoneId() << " area=" << player.GetAreaId()
        << " mower=" << player.HasAura(Mower) << " buff=" << player.HasAura(Buff)
        << " actor=" << (Owned(player, ChannelActor) != nullptr) << " status=" << player.GetQuestStatus(WeedWhacker) << std::endl;
    Require(player.GetAreaId() != 4780, "Aggra must be outside the Vicious Vale");
    if (baseline)
    {
        Abandon(player, WeedWhacker);
        std::cout << "EXPECTED COUNTERFACTUAL Mower hits an unrelated hostile and lacks its native channel actor" << std::endl;
        return;
    }
    Require(IsOff(player), "Leaving the Vale must stop the mower, remove its buff and release its owned actor");
    UseTool(player);
    Require(IsOff(player), "The tool must refuse activation at the Horde Base Camp");

    VisitMulgore(player, kilag);
    UseTool(player);
    CheckChannel(player);
    LootPlayer other(KeepSession(map, "Second Weed Whacker owner"), map, 361411, kilag.GetPosition());
    PrepareVisitor(other, RACE_GOBLIN);
    other.SetLevel(8);
    other.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    other.GetSession()->SetServerControlledPlayer();
    other.SetRewardedQuest(GetOurStuffBack);
    other.SetRewardedQuest(ViciousVale);
    other.SetQuestUpdate(GetOurStuffBack);
    VisitMulgore(other, kilag);
    Accept(other, kilag, WeedWhacker);
    UseTool(other);
    CheckChannel(other);
    UseTool(player);
    Require(IsOff(player) && other.HasAura(Mower) && Owned(other, ChannelActor),
        "Manual toggling must clear only the opener's mower and occupant");
    UseTool(player);
    CheckChannel(player);
    Abandon(other, WeedWhacker);
    Tick(other, 200);
    Require(IsOff(other) && player.HasAura(Mower) && Owned(player, ChannelActor),
        "Another player's abandonment must leave the owner's actor and mover intact");
    Abandon(player, WeedWhacker);
    Tick(player, 200);
    Require(IsOff(player) && !player.HasItemCount(Tool, 1), "Abandonment must clear the mower, actor and provided item");
    Accept(player, kilag, WeedWhacker);
    Require(player.HasItemCount(Tool, 1) && player.GetQuestStatus(WeedWhacker) == QUEST_STATUS_INCOMPLETE, "Kilag must give a new tool on reacceptance");

    auto& petPlant = *Spawn(map, PoisonSpitter, 12924347);
    VisitMulgore(player, petPlant);
    {
        ValePet pet(player, map);
        auto const before = player.GetQuestObjectiveData(WeedWhacker, Freezya);
        auto const hit = uint32(std::ceil(double(petPlant.GetHealth(&pet)) * std::max(1.0f, petPlant.GetHealthMultiplierForTarget(&pet)))) + 1;
        pet.DealDamage(&petPlant, hit, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Tick(player, 200);
        if (petPlant.IsAlive() || player.GetQuestObjectiveData(WeedWhacker, Freezya) != before + 1)
            std::cout << "POINT pet kill: remaining=" << petPlant.GetHealth() << " alias=" << petPlant.GetCreatureTemplate()->KillCredit[0]
                << " before=" << before << " after=" << player.GetQuestObjectiveData(WeedWhacker, Freezya)
                << " resolvedOwner=" << (pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player) << std::endl;
        Require(!petPlant.IsAlive() && player.GetQuestObjectiveData(WeedWhacker, Freezya) == before + 1,
            "An eligible pet's native final blow must still count the legitimate plant alias for its owner");
    }
    UseTool(player);
    CheckChannel(player);
    MowVale(player, map);

    VisitMulgore(player, kilag);
    Require(player.HasAura(Mower), "The original mower must remain available until toggled off for the hand-in");
    UseTool(player);
    Require(IsOff(player), "Manual toggling after completion must clear the tool effects");
    Reward(player, kilag, WeedWhacker);
    Tick(player, 1000);
    kilag.Update(1000);
    Require(player.GetQuestRewardStatus(WeedWhacker) && !player.HasItemCount(Tool, 1), "Kilag must reward Weed Whacker and remove the provided item");
    std::set<uint32> scoutSpells;
    for (auto const& guid : *player.GetSummonList(RewardScout))
        if (auto* creature = map.GetCreature(guid); creature && creature->IsAlive() && creature->ToTempSummon() &&
            creature->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            scoutSpells.insert(creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL));
    Require(scoutSpells == std::set<uint32>{68286, 68287}, "The native reward must publish one actual scout from each of its two summon effects");
    Accept(player, kilag, BackToAggra);
    Require(player.IsActiveQuest(BackToAggra), "Kilag must give Back to Aggra after the mower quest");
    VisitMulgore(player, aggra);
    Reward(player, aggra, BackToAggra);
    Require(player.GetQuestRewardStatus(BackToAggra), "Aggra must accept the completed scout handoff");
    std::cout << "PASS Weed Whacker native tool, three plant species, pet credit, 100 plants, two owners, boundary cleanup, reward scouts and both turn-ins" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWeedWhacker, false); }

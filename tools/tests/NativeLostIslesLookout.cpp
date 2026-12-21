#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Paratroopers = 25024, MineDisposal = 25058, Pride = 25066;
constexpr uint32 Mine = 202472, Launcher = 52280, LaunchRocket = 73417, Ship = 39074;
constexpr uint32 Sassy = 38387, SassySpawn = 242457, Thrall = 38935, ThrallSpawn = 242408;
constexpr uint32 MineSpawns[] = {101557, 101558, 101559, 101560, 101561, 101562, 101563, 101564, 101565, 101566, 101567};
constexpr uint32 ParatrooperSpawns[] = {242469, 242476, 242496, 242497, 242498, 242500, 242502, 242504, 242506, 242507};
constexpr uint32 FighterSpawns[] = {242423, 242424, 242425, 242426, 242427, 242428, 242429, 242430, 242431, 242432};

class LookoutPet : public LootPet
{
public:
    LookoutPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void LoadLookout()
{
    std::string const quests = "(14245,24864,24958,25023,25024,25058,25066,25093,25098,25184,25213,25265,25266)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND "
        "(guid IN(242457,242408,242458,242434) OR id IN(39039,39042,39069))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(39039,39042,39069)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id IN(202463,202472)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(201938,202463,202472)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720)"
        " OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup=11146) OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(73417,73425,73430,73456,73477))"
        " OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(25024,25058,25066,25093))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=73065");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND "
        "(entryorguid=39069 OR entryorguid=38387 AND id IN(3,4,5,6,9))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=38387");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=11146");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=11146");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"creature_template", "gameobject_template", "conditions", "spell_area", "spell_script_names"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The old lookout fixture data must be shadowed");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=73065");
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_lost_isles_town_plunger' WHERE entry=201938 AND type=22 AND Data0=68938 AND ScriptName=''");
    NormalizeLostIslesFixtureScripts();
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='', ScriptName='npc_lost_isles_mine_assistant' "
        "WHERE entry=39199 AND AIName='SmartAI' AND ScriptName=''");
    if (char const* migration = std::getenv("LEGION_LOST_ISLES_LOOKOUT_MINE_MIGRATION"))
    {
        std::ifstream input(migration);
        Require(bool(input), "The staged mine update must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 13);
    for (uint32 id : {Paratroopers, MineDisposal, 25093u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(quest && quest->ExclusiveGroup == -25024, "The original lookout quests must share their reward group");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

GameObject& FindMine(Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Mine, "The original Land Mine placement must be present");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, Mine, spawn));
    Require(object && object->IsInWorld(), "The original Land Mine must be on the map");
    object->Update(10000);
    return *object;
}

void UseMine(LootPlayer& player, GameObject& mine)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = mine.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void ThrowGrenade(LootPlayer& player, GameObject& mine)
{
    auto const* launcher = player.GetItemByEntry(Launcher);
    Require(launcher, "Sassy must lend the original mine rocket launcher");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = launcher->GetGUID();
    use.bagIndex = launcher->GetBagSlot();
    use.slot = launcher->GetSlot();
    use.Cast.SpellID = LaunchRocket;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(LostIsles, LaunchRocket, mine.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    use.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, mine.GetPosition()};
    player.GetSession()->HandleUseItemOpcode(use);
}

void FireRocket(LootPlayer& player, GameObject& mine)
{
    ThrowGrenade(player, mine);
    Advance(player, 4000);
}

void WaitForGrenades()
{
    // The original satchel's 1.5-second cooldown uses the server clock.
    std::this_thread::sleep_for(std::chrono::milliseconds(1600));
    GameTime::UpdateGameTimers();
}

void CheckMines(LootPlayer& player, Map& map, Creature& sassy)
{
    Accept(player, sassy, MineDisposal);
    Require(player.IsActiveQuest(MineDisposal) && player.GetItemByEntry(Launcher), "Sassy must lend the item on actual acceptance");
    auto& first = FindMine(map, MineSpawns[0]);
    VisitMulgore(player, first);
    std::cout << "POINT mine initial zone=" << player.GetZoneId() << " area=" << player.GetAreaId() << " phase=" << player.GetPhaseMask()
        << " aura=" << player.HasAura(73065) << " object phase=" << first.GetPhaseMask() << " object state=" << first.getLootState()
        << " spawned=" << first.isSpawned() << std::endl;
    Require(first.InSamePhase(&player) && first.getLootState() == GO_READY, "The original Land Mine must be ready in the lookout phase");
    UseMine(player, first);
    uint32 const clickCredit = player.GetQuestObjectiveData(MineDisposal, Mine);
    auto& target = FindMine(map, MineSpawns[1]);
    VisitMulgore(player, target);
    if (!std::getenv("LEGION_LOST_ISLES_LOOKOUT_MINE_BASELINE"))
    {
        Move(player, target.GetNearPosition(12.f, 0.f));
        ThrowGrenade(player, target);
        Advance(player, 100);
        std::cout << "POINT pending grenade distance=" << player.GetDistance(target)
            << " cooldown=" << player.HasSpellCooldown(LaunchRocket) << " target state=" << target.getLootState() << std::endl;
        Require(player.HasSpellCooldown(LaunchRocket) && target.getLootState() == GO_READY,
            "The original grenade must start its cooldown and remain in flight");
        Abandon(player, MineDisposal);
        Require(!player.GetItemCount(Launcher), "Abandonment must remove the original satchel");
        VisitMulgore(player, sassy);
        Accept(player, sassy, MineDisposal);
        VisitMulgore(player, target);
        Advance(player, 4000);
        Require(target.getLootState() == GO_READY && !player.GetQuestObjectiveData(MineDisposal, Mine),
            "An old grenade must neither detonate the mine nor credit the new attempt");
        WaitForGrenades();
        std::cout << "PASS original grenade abandoned in flight and fresh quest acceptance" << std::endl;
    }
    FireRocket(player, target);
    uint32 const rocketCredit = player.GetQuestObjectiveData(MineDisposal, Mine) - clickCredit;
    std::cout << "POINT mine click credit=" << clickCredit << " rocket credit=" << rocketCredit
        << " rocket target state=" << target.getLootState() << std::endl;
    if (std::getenv("LEGION_LOST_ISLES_LOOKOUT_MINE_BASELINE"))
    {
        Require(clickCredit == 1 && rocketCredit == 1, "The old mine must credit both direct use and the actual item");
        std::cout << "EXPECTED COUNTERFACTUAL the raw mine click credits a detonation without throwing a grenade" << std::endl;
        return;
    }
    Require(!clickCredit && rocketCredit == 1, "Only the original rocket should give the mine credit");
    WaitForGrenades();
    FireRocket(player, target);
    Require(player.GetQuestObjectiveData(MineDisposal, Mine) == 1, "A second impact on the same active mine must not grant another credit");
    uint32 expected = 1;
    for (uint32 spawn : std::span(MineSpawns).subspan(2))
    {
        WaitForGrenades();
        auto& next = FindMine(map, spawn);
        VisitMulgore(player, next);
        FireRocket(player, next);
        Require(player.GetQuestObjectiveData(MineDisposal, Mine) == ++expected, "Each original mine must grant one credit from a valid grenade");
    }
    Require(player.GetQuestStatus(MineDisposal) == QUEST_STATUS_COMPLETE, "The tenth distinct mine must complete Mine Disposal");
    VisitMulgore(player, sassy);
    Reward(player, sassy, MineDisposal);
    Require(player.GetQuestRewardStatus(MineDisposal), "Sassy must reward ten actual mine detonations");
    std::cout << "PASS original item and impact, ten distinct mines, duplicate rejection and Sassy turn-in" << std::endl;
}

void CheckPrideFire(LootPlayer& player, Map& map, Creature& ship)
{
    uint32 expected = 0;
    for (uint32 spawn : FighterSpawns)
    {
        if (expected)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5200));
            GameTime::UpdateGameTimers();
        }
        auto& fighter = *Spawn(map, 39039, spawn);
        // Wild Weasel Rockets pick a nearby fighter. Put this fighter closest to the real vessel.
        map.CreatureRelocation(&ship, fighter.GetPositionX() - 3.f, fighter.GetPositionY(), fighter.GetPositionZ(), 0.f);
        map.MoveAllCreaturesInMoveList();
        Require(ship.GetDistance(&fighter) < 20.f && player.GetUnitBeingMoved() == &ship && fighter.IsAlive(),
            "The original Pride of Kezan must give the pilot control in range of the original fighter");
        WorldPackets::Spells::CastSpell fire{WorldPacket(CMSG_CAST_SPELL)};
        fire.Cast.SpellID = 73477;
        fire.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(LostIsles, 73477, fighter.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
        fire.Cast.Target.Flags = TARGET_FLAG_UNIT;
        fire.Cast.Target.Unit = fighter.GetGUID();
        player.GetSession()->HandleCastSpellOpcode(fire);
        for (uint32 elapsed = 0; elapsed < 4000; elapsed += 100)
        {
            Advance(player, 100);
            ship.Update(100);
            map.MoveAllCreaturesInMoveList();
        }
        uint32 const credit = player.GetQuestObjectiveData(Pride, 39039);
        std::cout << "POINT Pride rockets fighter=" << spawn << " alive=" << fighter.IsAlive() << " health=" << fighter.GetHealth()
            << " credit=" << credit << std::endl;
        Require(!fighter.IsAlive() && credit == ++expected, "The original vehicle rockets must kill the fighter and credit the pilot");
    }
    Require(player.GetQuestStatus(Pride) == QUEST_STATUS_COMPLETE, "The tenth distinct fighter must complete Pride of Kezan");
}

void CheckPrideLaunch(LootPlayer& player, Map& map, Creature& sassy)
{
    if (!player.GetQuestRewardStatus(MineDisposal))
        player.SetRewardedQuest(MineDisposal);
    player.SetRewardedQuest(25093);
    Accept(player, sassy, Pride);
    Require(!player.IsActiveQuest(Pride), "Mine Disposal and Heads of the SI:7 must not be enough for the flight");
    auto& thrall = *Spawn(map, Thrall, ThrallSpawn);
    VisitMulgore(player, thrall);
    Accept(player, thrall, Paratroopers);
    Require(player.GetQuestStatus(Paratroopers) == QUEST_STATUS_INCOMPLETE, "Thrall must offer the original paratroopers quest");
    LookoutPet pet(player, map);
    Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The finisher pet must resolve to the quest player");
    for (uint32 spawn : ParatrooperSpawns)
    {
        auto& enemy = *Spawn(map, 39069, spawn);
        VisitMulgore(player, enemy);
        Require(enemy.IsAlive() && enemy.InSamePhase(&player) && player.IsValidAttackTarget(&enemy),
            "The original ground paratrooper must be an attackable target in the lookout phase");
        Unit& finisher = spawn == ParatrooperSpawns[0] ? static_cast<Unit&>(pet) : player;
        if (&finisher == &pet)
        {
            pet.SetPhaseMask(player.GetPhaseMask(), false);
            pet.NearTeleportTo(player.GetPosition());
        }
        uint32 const before = player.GetQuestObjectiveData(Paratroopers, 39042);
        uint32 const damage = uint32(std::ceil(double(enemy.GetHealth(&finisher)) * std::max(1.0f, enemy.GetHealthMultiplierForTarget(&finisher)))) + 1;
        finisher.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Advance(player, 200);
        Require(!enemy.IsAlive() && player.GetQuestObjectiveData(Paratroopers, 39042) == before + 1,
            "Each real paratrooper death must give exactly one original objective count");
    }
    VisitMulgore(player, thrall);
    Reward(player, thrall, Paratroopers);
    Require(player.GetQuestRewardStatus(Paratroopers), "Thrall must reward ten actual paratrooper kills");
    VisitMulgore(player, sassy);
    Accept(player, sassy, Pride);
    Require(player.IsActiveQuest(Pride), "Sassy must offer the flight after all three rewards");
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = sassy.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == 11146 && menu.GetItem(0), "The original Sassy menu must offer the launch");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = sassy.GetGUID();
    select.GossipID = 11146;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 100)
    {
        Advance(player, 100);
        map.Update(100);
    }
    auto* ship = player.GetVehicleCreatureBase();
    std::cout << "POINT Pride launch boarded=" << bool(ship) << " summoned=" << player.GetSummonList(Ship)->size() << std::endl;
    Require(ship && ship->GetEntry() == Ship && ship->ToTempSummon() &&
        ship->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "The original gossip must board the player in the Pride of Kezan");
    if (std::getenv("LEGION_LOST_ISLES_LOOKOUT_PRIDE_FIRE"))
        CheckPrideFire(player, map, *ship);
    player.ExitVehicle();
    std::cout << "PASS ten actual paratrooper kills, including pet credit, original prerequisite group and Pride of Kezan boarding" << std::endl;
    if (std::getenv("LEGION_LOST_ISLES_LOOKOUT_PRIDE_FIRE"))
    {
        VisitMulgore(player, sassy);
        Reward(player, sassy, Pride);
        Require(player.GetQuestRewardStatus(Pride), "Sassy must reward the original ten-fighter quest");
        Accept(player, sassy, 25098);
        Require(player.IsActiveQuest(25098), "Sassy must offer the next quest after the flight");
        std::cout << "PASS ten original fighter kills with native rockets, Sassy reward and next offer" << std::endl;
    }
}

void CheckLookout()
{
    LoadLookout();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, Sassy, SassySpawn);
    LootPlayer player(KeepSession(map, "Lost Isles lookout visitor"), map, 361410, sassy.GetPosition());
    PrepareQuestVisitor(player);
    player.SetRewardedQuest(24958);
    player.SetRewardedQuest(25023);
    VisitMulgore(player, sassy);
    Require(player.HasAura(73065) && sassy.InSamePhase(&player), "The original lookout phase must reveal Sassy");
    if (std::getenv("LEGION_LOST_ISLES_LOOKOUT_PRIDE"))
        CheckPrideLaunch(player, map, sassy);
    else
    {
        CheckMines(player, map, sassy);
        if (player.GetQuestRewardStatus(MineDisposal))
            CheckPrideLaunch(player, map, sassy);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLookout, false); }

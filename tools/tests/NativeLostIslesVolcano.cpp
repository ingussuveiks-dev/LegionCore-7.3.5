#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

#include "MoveSpline.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 UpTheVolcano = 24940, Pygmies = 24945, BootQuest = 24942, BootBoost = 24952;
constexpr uint32 Boots = 52013, BootSpell = 72891, BootVehicle = 38802, BootAura = 72885, Zombie = 38753;
constexpr uint32 InfusedBoots = 52032, BoostSpell = 72971;

struct WitchDoctor
{
    uint32 Entry;
    uint32 Spawn;
};

constexpr WitchDoctor WitchDoctors[] = {{38808, 241990}, {38809, 241999}, {38810, 242157}};

class VolcanoPet : public LootPet
{
public:
    VolcanoPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void LoadVolcano()
{
    std::string const quests = "(14245,24671,24864,24868,24929,24937,24940,24942,24945,24946,24952,24954,24958,25213,27139)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND "
        "(guid IN(240794,240801,240808,241835,241836,241990,241991,241999,242154,242157,242215) OR id=38753)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=101421");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(201938,202330)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(38753,38808,38809,38810)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720)"
        " OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(72886,72887,72889,72891))"
        " OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(24940,24942,24945,24952,27139))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(68750,72157,72676)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36471,38738,38808,38809,38810)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36471,38120,38738,38808,38809,38810)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scripts SELECT * FROM legion_world.spell_scripts WHERE id=72891");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=72971");
    for (auto const* name : {"creature_template", "gameobject_template", "conditions", "spell_area", "spell_script_names"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The old volcano fixture data must be shadowed");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE area=4720 AND spell IN(68750,72157)");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=72676");
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_lost_isles_town_plunger' WHERE entry=201938 AND type=22 AND Data0=68938 AND ScriptName=''");
    NormalizeLostIslesFixtureScripts();
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='', ScriptName='npc_lost_isles_mine_assistant' "
        "WHERE entry=39199 AND AIName='SmartAI' AND ScriptName=''");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 15);
    for (uint32 id : {BootQuest, Pygmies, 24946u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(quest && quest->ExclusiveGroup == -24942, "All three Oostan quests must retain their reward group");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void CheckHobart(LootPlayer& player, Map& map)
{
    auto& dampwick = *Spawn(map, 36471, 240801);
    auto& hobart = *Spawn(map, 38120, 240808);
    player.SetRewardedQuest(14245);
    VisitMulgore(player, dampwick);
    Require(player.HasAura(68750) && dampwick.InSamePhase(&player), "Town-In-A-Box reward must keep coastal Dampwick visible");
    Accept(player, dampwick, 27139);
    Require(player.GetQuestStatus(27139) == QUEST_STATUS_COMPLETE, "Coastal Dampwick must offer Hobart Needs You");
    VisitMulgore(player, hobart);
    Reward(player, hobart, 27139);
    Require(player.GetQuestRewardStatus(27139), "Coastal Hobart must reward the original travel quest");
    Accept(player, hobart, 24671);
    Require(player.GetQuestStatus(24671) == QUEST_STATUS_INCOMPLETE && player.GetItemByEntry(52712),
        "Hobart must open Cluster Cluck and lend the original fireworks");
    std::cout << "PASS original coastal Dampwick, Hobart travel handoff and Cluster Cluck starter item" << std::endl;
}

void Defeat(LootPlayer& player, Creature& enemy, Unit& finisher)
{
    VisitMulgore(player, enemy);
    Require(enemy.InSamePhase(&player) && enemy.IsAlive(), "The original encounter must be present in the player's phase");
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    uint32 const damage = uint32(std::ceil(double(enemy.GetHealth(&finisher)) * std::max(1.0f, enemy.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!enemy.IsAlive(), "The original encounter must die through native damage");
    Advance(player, 200);
}

void UseVolcanoItem(LootPlayer& player, Item const& item, uint32 spell)
{
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item.GetGUID();
    use.bagIndex = item.GetBagSlot();
    use.slot = item.GetSlot();
    use.Cast.SpellID = spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(LostIsles, spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleUseItemOpcode(use);
}

void RideBoots(LootPlayer& player, Map& map, Creature& zombie, Item const& item)
{
    VisitMulgore(player, zombie);
    UseVolcanoItem(player, item, BootSpell);
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 100)
    {
        Advance(player, 100);
        map.Update(100);
    }
}

void CheckBootBoost(LootPlayer& player, Map& map, Creature& coach)
{
    auto const* item = player.GetItemByEntry(InfusedBoots);
    Require(item, "The original rocket boost quest must supply its infused boots");
    auto& distantZombie = *Spawn(map, Zombie, 241942);
    VisitMulgore(player, distantZombie);
    UseVolcanoItem(player, *item, BoostSpell);
    Advance(player, 1000);
    Require(player.movespline->Finalized() && !player.GetQuestObjectiveData(BootBoost, 38842),
        "The infused boots must require the original launch focus");

    auto const* location = sObjectMgr->GetGOData(101421);
    Require(location && location->id == 202330, "The original rocket boost focus placement must be loaded");
    map.LoadGrid(location->posX, location->posY);
    auto* focus = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, 202330, 101421));
    Require(focus && focus->InSamePhase(&player), "The original rocket boost focus must be in the volcanic phase");
    VisitMulgore(player, *focus);
    UseVolcanoItem(player, *item, BoostSpell);
    Advance(player, 1000);
    Require(!player.movespline->Finalized(), "The real infused boots must launch the player from the original focus");
    for (uint32 elapsed = 0; elapsed < 90000 && !player.movespline->Finalized(); elapsed += 100)
        Advance(player, 100);
    auto& hobart = *Spawn(map, 38120, 242215);
    std::cout << "POINT boost launch=" << coach.GetGUIDLow() << " landing distance=" << player.GetDistance(hobart)
        << " credit=" << player.GetQuestObjectiveData(BootBoost, 38842) << std::endl;
    Require(player.movespline->Finalized() && player.GetDistance(hobart) < 10.f && player.GetQuestStatus(BootBoost) == QUEST_STATUS_COMPLETE,
        "The native infused boots must land near the caldera Hobart and give the original objective");
    Reward(player, hobart, BootBoost);
    Require(player.GetQuestRewardStatus(BootBoost) && !player.GetItemCount(InfusedBoots), "The caldera Hobart must accept the used infused boots");
    Accept(player, hobart, 24954);
    Require(player.IsActiveQuest(24954), "The caldera Hobart must offer the next quest");
    std::cout << "PASS original Rocket Boot Boost focus, landing, caldera turn-in and next offer" << std::endl;
}

void CheckPygmies(LootPlayer& player, Map& map, Creature& dampwick, Creature& coach)
{
    VisitMulgore(player, dampwick);
    Accept(player, dampwick, Pygmies);
    Require(!player.IsActiveQuest(Pygmies), "Foreman Dampwick must require Up the Volcano");
    VisitMulgore(player, coach);
    Reward(player, coach, UpTheVolcano);
    Require(player.GetQuestRewardStatus(UpTheVolcano), "Coach Crosscheck must reward the original travel quest");
    VisitMulgore(player, dampwick);
    Accept(player, dampwick, Pygmies);
    Require(player.GetQuestStatus(Pygmies) == QUEST_STATUS_INCOMPLETE, "Dampwick must open the original witch doctor hunt");
    VolcanoPet pet(player, map);
    Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The pet's final blow must belong to the quest player");
    for (auto const& witchDoctor : WitchDoctors)
    {
        auto& enemy = *Spawn(map, witchDoctor.Entry, witchDoctor.Spawn);
        Unit& finisher = witchDoctor.Entry == 38809 ? static_cast<Unit&>(pet) : player;
        Defeat(player, enemy, finisher);
        std::cout << "POINT witch doctor entry=" << witchDoctor.Entry << " credit=" << player.GetQuestObjectiveData(Pygmies, witchDoctor.Entry)
            << " status=" << player.GetQuestStatus(Pygmies) << " tap=" << (enemy.GetLootRecipient() == &player) << std::endl;
        Require(player.GetQuestObjectiveData(Pygmies, witchDoctor.Entry) == 1, "The original creature death must give its own objective");
        Require(player.GetQuestStatus(Pygmies) == (witchDoctor.Entry == 38810 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
            "All three distinct witch doctor deaths must precede completion");
    }
    VisitMulgore(player, dampwick);
    Reward(player, dampwick, Pygmies);
    Require(player.GetQuestRewardStatus(Pygmies), "Foreman Dampwick must reward the three kills");
    player.SetRewardedQuest(24946);
    VisitMulgore(player, coach);
    Accept(player, coach, BootBoost);
    Require(!player.IsActiveQuest(BootBoost), "Two rewarded quests must not admit Rocket Boot Boost");
    player.SetRewardedQuest(BootQuest);
    Accept(player, coach, BootBoost);
    Require(player.IsActiveQuest(BootBoost), "Coach must offer Rocket Boot Boost after all three rewards");
    std::cout << "PASS original three witch doctors, pet credit, Foreman Dampwick turn-in and all three prerequisites" << std::endl;
    CheckBootBoost(player, map, coach);
}

void CheckBoots(LootPlayer& player, Map& map, Creature& coach)
{
    player.SetRewardedQuest(UpTheVolcano);
    VisitMulgore(player, coach);
    Accept(player, coach, BootQuest);
    auto const* item = player.GetItemByEntry(Boots);
    Require(player.IsActiveQuest(BootQuest) && item, "Coach must lend the boots on acceptance");
    auto& zombie = *Spawn(map, Zombie, 241942);
    RideBoots(player, map, zombie, *item);
    std::cout << "POINT boots area=" << player.GetAreaId() << " seated=" << bool(player.GetVehicleCreatureBase()) << " aura=" << player.HasAura(BootAura)
        << " summoned=" << player.GetSummonList(BootVehicle)->size() << " zombie alive=" << zombie.IsAlive()
        << " credit=" << player.GetQuestObjectiveData(BootQuest, 38807) << std::endl;
    Require(player.GetVehicleCreatureBase() && player.GetVehicleCreatureBase()->GetEntry() == BootVehicle &&
        player.HasAura(BootAura), "The original item must board the real boots and apply their damage aura");
    Require(!zombie.IsAlive() && player.GetQuestObjectiveData(BootQuest, 38807) >= 1, "The original boots must burn a real Goblin Zombie and credit its death");
    if (std::getenv("LEGION_LOST_ISLES_BOOTS_ABANDON"))
    {
        ObjectGuid const bootGuid = player.GetVehicleCreatureBase()->GetGUID();
        Abandon(player, BootQuest);
        for (uint32 elapsed = 0; elapsed < 2000; elapsed += 100)
        {
            Advance(player, 100);
            if (auto* boots = map.GetCreature(bootGuid))
                boots->Update(100);
            map.RemoveAllObjectsInRemoveList();
        }
        std::cout << "POINT boots after abandonment seat=" << bool(player.GetVehicleCreatureBase()) << " aura=" << player.HasAura(BootAura)
            << " actor=" << bool(map.GetCreature(bootGuid)) << " sourceItem=" << player.GetItemCount(Boots) << std::endl;
        if (std::getenv("LEGION_LOST_ISLES_BOOTS_BASELINE"))
        {
            Require(player.GetVehicleCreatureBase() && player.GetVehicleCreatureBase()->GetGUID() == bootGuid &&
                player.HasAura(BootAura), "The old rocket boots must retain the rider and damage aura after abandonment");
            std::cout << "EXPECTED COUNTERFACTUAL Rocket Boots keep the mounted damage aura after quest abandonment" << std::endl;
            player.ExitVehicle();
        }
        else
        {
            Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player && !player.HasAura(BootAura) &&
                !map.GetCreature(bootGuid) && !player.GetItemCount(Boots),
                "Abandonment must remove the borrowed item, actual ride and damage aura");
            VisitMulgore(player, coach);
            Accept(player, coach, BootQuest);
            auto const* retry = player.GetItemByEntry(Boots);
            Require(retry && !player.GetQuestObjectiveData(BootQuest, 38807), "Reaccepting at Coach must lend boots and start with no credit");
            auto& secondZombie = *Spawn(map, Zombie, 241956);
            // The original item's 1.5-second cooldown follows real server time.
            std::this_thread::sleep_for(std::chrono::seconds(2));
            GameTime::UpdateGameTimers();
            RideBoots(player, map, secondZombie, *retry);
            auto* newRide = player.GetVehicleCreatureBase();
            std::cout << "POINT boots retry area=" << player.GetAreaId() << " seated=" << bool(newRide)
                << " aura=" << player.HasAura(BootAura) << " zombie alive=" << secondZombie.IsAlive()
                << " credit=" << player.GetQuestObjectiveData(BootQuest, 38807) << std::endl;
            Require(newRide && newRide->GetGUID() != bootGuid && player.HasAura(BootAura) &&
                !secondZombie.IsAlive() && player.GetQuestObjectiveData(BootQuest, 38807) >= 1,
                "Reaccepting must permit a fresh, working pair of rocket boots");
            player.ExitVehicle();
            Require(!player.HasAura(BootAura), "Leaving the new boots must remove their damage aura");
            std::cout << "PASS original Rocket Boots abandonment, aura and vehicle cleanup, and a fresh ride after reaccepting" << std::endl;
        }
        return;
    }
    player.ExitVehicle();
    Require(!player.HasAura(BootAura), "Leaving the boots must remove their damage aura");
    std::cout << "PASS original rocket boot item, vehicle, damage, kill credit and aura cleanup" << std::endl;
}

void CheckVolcano()
{
    LoadVolcano();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& coach = *Spawn(map, 38738, 241835);
    LootPlayer player(KeepSession(map, "Lost Isles volcano visitor"), map, 361410, coach.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    if (!std::getenv("LEGION_LOST_ISLES_BOOTS_PROBE"))
        CheckHobart(player, map);
    player.SetRewardedQuest(24929);
    player.SetRewardedQuest(24937);
    if (std::getenv("LEGION_LOST_ISLES_BOOTS_PROBE"))
        CheckBoots(player, map, coach);
    else
    {
        auto& sassy = *Spawn(map, 38387, 240794);
        VisitMulgore(player, sassy);
        Accept(player, sassy, UpTheVolcano);
        Require(player.GetQuestStatus(UpTheVolcano) == QUEST_STATUS_COMPLETE, "Sassy at the original coast must start Up the Volcano");
        auto& dampwick = *Spawn(map, 36471, 241836);
        CheckPygmies(player, map, dampwick, coach);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVolcano, false); }

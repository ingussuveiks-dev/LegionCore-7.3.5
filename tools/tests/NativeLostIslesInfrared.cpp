#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellPackets.h"
#include "SpellScript.h"

void AddSC_lost_isles_infrared();

namespace
{
constexpr uint32 ForwardMovement = 14237, Infrared = 14238, ToTheCliffs = 14240;
constexpr uint32 Scout = 36100, Assassin = 36092, Focals = 49611, Detection = 69303, Screen = 68376;

class InfraredPet : public LootPet
{
public:
    InfraredPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseMask(owner.GetPhaseMask(), false);
        NearTeleportTo(owner.GetPosition());
    }
};

void LoadInfrared(bool baseline)
{
    std::string const quests = "(14014,14236,14237,14238,14240,14245,14303,14326,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND guid IN(190057,190068,190104,190108,190109,190110,190111,190112,190113,190114,190115,190116,190117)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35917,36092,36100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35917,36092,36100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36092)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(35917,-190068,36092,36100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id=195201");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195201");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE (spell=67851 AND quest_start=14014) OR (spell=67852 AND quest_start=14237) OR quest_start=14238");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68338,69303)");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The route fixture must shadow spell area data");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE spell IN(67851,67852) AND quest_end_status=74");
    if (!baseline)
    {
        for (auto const* name : {"creature_template", "spell_script_names"})
        {
            auto shadow = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The route fixture must shadow both changed tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        auto const* migration = std::getenv("LEGION_LOST_ISLES_INFRARED_MIGRATION");
        Require(migration, "The isolated route needs the staged migration");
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

    LoadMulgoreQuestTemplates(quests, 10);
    LoadMulgoreActors();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 13000000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(12950000);
    sObjectMgr->LoadCreatureTemplateAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellAreas();
    if (!baseline)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_lost_isles_infrared();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void UseFocals(LootPlayer& player)
{
    auto const* useSpell = sSpellMgr->GetSpellInfo(Detection);
    for (unsigned pulse = 0; pulse < 160 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(useSpell) || player.HasSpellCooldown(Detection)); ++pulse)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    Item* item = player.GetItemByEntry(Focals);
    Require(item && item->IsInWorld(), "Kilag must give the carried heat focals");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Detection;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 200);
}

int32 ReplacementOption(LootPlayer& player, Creature const& kilag)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = kilag.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    for (auto const& [index, item] : menu.GetMenuItems())
        if (item.Message.find("lost my scout") != std::string::npos)
            return index;
    return -1;
}

void SelectReplacement(LootPlayer& player, Creature const& kilag, int32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = kilag.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckInfrared()
{
    bool const baseline = std::getenv("LEGION_LOST_ISLES_INFRARED_BASELINE") != nullptr;
    LoadInfrared(baseline);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& aggra = *Spawn(map, 35875, 190057);
    auto& kilag = *Spawn(map, 35917, 190068);
    LootPlayer player(KeepSession(map, "Infrared route owner"), map, 361410, aggra.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(8);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(GetOurStuffBack);
    player.SetRewardedQuest(14303);
    player.SetQuestUpdate(GetOurStuffBack);
    VisitMulgore(player, aggra);
    Accept(player, aggra, ForwardMovement);
    VisitMulgore(player, kilag);
    Reward(player, kilag, ForwardMovement);
    Require(player.GetQuestRewardStatus(ForwardMovement), "The authentic Forward Movement handoff must reach Kilag");
    Accept(player, kilag, Infrared);
    Tick(player, 200);
    auto* scout = Owned(player, Scout);
    Require(scout && scout->ToTempSummon() && scout->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The scout marker must publish the original owner summon");
    Require(ReplacementOption(player, kilag) == -1, "A live scout must prevent an additional offer");
    scout->Update(200);
    bool const follows = scout->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE;

    auto& assassin = *Spawn(map, Assassin, 190108);
    VisitMulgore(player, assassin);
    player.SetOrientation(player.GetAngle(&assassin));
    Require(assassin.HasAura(68322) && assassin.HasAura(68327), "The real assassin must have its stealth and heat signatures");
    Require(!player.canSeeOrDetect(&assassin), "The assassin must remain hidden before the item is used");
    UseFocals(player);
    std::cout << "POINT goggles after use detection=" << player.HasAura(Detection)
        << " screen=" << player.HasAura(Screen) << " detects=" << player.canSeeOrDetect(&assassin)
        << " zone=" << player.GetZoneId() << " area=" << player.GetAreaId() << " phase=" << player.InSamePhase(&assassin) << std::endl;
    Require(follows && player.HasAura(Detection) && player.HasAura(Screen) && player.canSeeOrDetect(&assassin),
        "The scout's native follow and the intended forward detection must remain functional");
    UseFocals(player);
    if (!baseline)
    {
        Require(!player.HasAura(Detection) && !player.HasAura(Screen) && !player.canSeeOrDetect(&assassin),
            "Using the already active goggles must switch off detection and the visual together");
        UseFocals(player);
        Require(player.HasAura(Detection) && player.HasAura(Screen) && player.canSeeOrDetect(&assassin),
            "The third use must restore both original auras and assassin detection");
    }

    ObjectGuid const first = scout->GetGUID();
    scout->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
    VisitMulgore(player, kilag);
    int32 option = ReplacementOption(player, kilag);
    if (baseline)
    {
        Require(option < 0, "The pinned baseline must expose the missing Kilag replacement path");
        std::cout << "EXPECTED COUNTERFACTUAL Kilag offered no replacement after native scout despawn" << std::endl;
        return;
    }

    Require(option >= 0, "Kilag must offer the original option after loss of the active scout");
    Require(!Owned(player, Scout), "Opening the option must not issue a replacement before the selection");
    SelectReplacement(player, kilag, option);
    Tick(player, 200);
    scout = Owned(player, Scout);
    Require(scout && scout->GetGUID() != first && scout->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The actual selection must publish another native companion for this player");
    auto const replacement = scout->GetGUID();
    SelectReplacement(player, kilag, option);
    Require(Owned(player, Scout)->GetGUID() == replacement && player.GetSummonList(Scout)->size() == 1 && ReplacementOption(player, kilag) < 0,
        "Replaying the selection must not summon a duplicate or offer another replacement");

    LootPlayer other(KeepSession(map, "Second Infrared route owner"), map, 361411, kilag.GetPosition());
    PrepareVisitor(other, RACE_GOBLIN);
    other.SetLevel(8);
    other.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    other.GetSession()->SetServerControlledPlayer();
    other.SetRewardedQuest(GetOurStuffBack);
    other.SetRewardedQuest(ForwardMovement);
    other.SetQuestUpdate(ForwardMovement);
    VisitMulgore(other, kilag);
    Require(ReplacementOption(other, kilag) < 0, "A player without the quest must not see the option");
    Accept(other, kilag, Infrared);
    auto* otherScout = Owned(other, Scout);
    Require(otherScout && otherScout != scout && ReplacementOption(other, kilag) < 0,
        "A second player must get their own initial companion without taking the first player's replacement");

    auto const hit = uint32(std::ceil(double(scout->GetHealth(&assassin)) * std::max(1.0f, scout->GetHealthMultiplierForTarget(&assassin)))) + 1;
    assassin.DealDamage(scout, hit, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 200);
    Require(!scout->IsAlive(), "The original assassin must be able to kill the player's scout");
    option = ReplacementOption(player, kilag);
    Require(option >= 0, "Kilag must offer a new scout after actual death as well as a despawn");
    SelectReplacement(player, kilag, option);
    Require(Owned(other, Scout) == otherScout && ReplacementOption(other, kilag) < 0,
        "A replacement must not affect a second player's living companion");
    Abandon(other, Infrared);
    Require(ReplacementOption(other, kilag) < 0, "After abandoning the quest the other player must lose the option");
    map.RemoveAllObjectsInRemoveList();
    Require(!Owned(other, Scout) && !other.HasAura(68338) && Owned(player, Scout), "Abandonment must clean up only the other player's scout");
    Accept(other, kilag, Infrared);
    Require(Owned(other, Scout), "Reacceptance must give the other player a fresh scout");

    for (uint32 index = 0; index < 10; ++index)
    {
        auto& target = index ? *Spawn(map, Assassin, 190108 + index) : assassin;
        VisitMulgore(player, target);
        player.SetOrientation(player.GetAngle(&target));
        Require(player.canSeeOrDetect(&target), "The active goggles must reveal each nearby front-facing assassin");
        if (index == 0)
        {
            InfraredPet pet(player, map);
            uint32 const damage = uint32(std::ceil(double(target.GetHealth(&pet)) * std::max(1.0f, target.GetHealthMultiplierForTarget(&pet)))) + 1;
            pet.DealDamage(&target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        else
        {
            uint32 const damage = uint32(std::ceil(double(target.GetHealth(&player)) * std::max(1.0f, target.GetHealthMultiplierForTarget(&player)))) + 1;
            player.DealDamage(&target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        Tick(player, 200);
        Require(!target.IsAlive() && player.GetQuestObjectiveData(Infrared, Assassin) == index + 1,
            "Native player and pet kills must supply exactly one assassin credit each");
    }
    Require(player.GetQuestStatus(Infrared) == QUEST_STATUS_COMPLETE && !other.GetQuestObjectiveData(Infrared, Assassin),
        "Ten legitimate kills must complete only the eligible player");
    Require(player.HasAura(Detection) && player.HasAura(Screen), "The goggles must stay active through the tenth kill");
    VisitMulgore(player, kilag);
    Require(ReplacementOption(player, kilag) < 0, "Completed players must not be offered a replacement");
    UseFocals(player);
    Require(!player.HasAura(Detection) && !player.HasAura(Screen), "A player ready to turn in must still be able to switch off the goggles");
    UseFocals(player);
    Require(player.HasAura(Detection) && player.HasAura(Screen), "Exercise the reward with both effects still active");
    Reward(player, kilag, Infrared);
    map.RemoveAllObjectsInRemoveList();
    Require(player.GetQuestRewardStatus(Infrared) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(ToTheCliffs), false) &&
        !Owned(player, Scout) && !player.HasAura(Detection) && !player.HasAura(Screen) && Owned(other, Scout),
        "The real Kilag reward must unlock the Cliffs and clear only the finishing player's scout and goggles");
    std::cout << "PASS Wild Overlook handoff, native goggles, replacement after despawn and death, two owners, ten kills including a pet final blow, and actual reward cleanup" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckInfrared, false); }

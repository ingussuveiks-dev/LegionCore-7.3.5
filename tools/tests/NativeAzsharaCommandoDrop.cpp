#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GossipData.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_azshara_commando_drop();

struct CommandoTextReceiptTag
{
    using Type = CreatureTextRepeatIds (CreatureTextMgr::*)(Creature*, uint8);
    friend Type Access(CommandoTextReceiptTag);
};
template struct FixtureAccess<CommandoTextReceiptTag, &CreatureTextMgr::GetRepeatGroup>;

namespace
{
constexpr uint32 CommandoDrop = 24434, Lorekeeper = 36849, AndorelImage = 36924;
constexpr uint32 StoneMenu = 10853;
constexpr uint32 LorekeeperSpawns[] = {97967, 97968, 97969, 97971, 97972};
constexpr uint32 SquadEntries[] = {36926, 36927, 36928, 36929, 36930};

class LorekeeperHuntingPet : public LootPet
{
public:
    LorekeeperHuntingPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void ApplyCommandoMigration(char const* migration)
{
    for (auto const* name : {"creature_template", "creature_text", "smart_scripts", "npc_text", "gossip_menu",
        "gossip_menu_option", "conditions", "spell_script_names", "spell_target_position"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Commando Drop requires isolated shadow tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID)");
    WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY (entryorguid,source_type,id,link)");
    WorldDatabase.DirectExecute("ALTER TABLE npc_text ADD PRIMARY KEY (ID)");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu ADD PRIMARY KEY (MenuID,TextID)");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY (MenuID,OptionID)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
    std::ifstream input(migration);
    Require(bool(input), "The staged Commando Drop data must be readable");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        input.clear();
        input.seekg(0);
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void LoadCommandoDrop(char const* migration)
{
    std::string const quests = "(24434,24497,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* table : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(97967,97968,97969,97971,97972,97974,97978,97983,98551)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36924,36926,36927,36928,36929,36930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36918,36930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(0,1,10852,10853)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(0,10852,10853)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextID FROM gossip_menu UNION SELECT 15064 UNION SELECT 15065)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=24434) OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(0,10852,10853)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(36918,36930))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(69588,69589,69594,69595,69596,69597,69598)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(69588,69589,69594,69595,69596,69597,69598)");
    if (migration)
        ApplyCommandoMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 9);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    if (migration)
    {
        sCreatureTextMgr->LoadCreatureTexts();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sScriptDataStore->LoadSpellScriptNames();
        sSpellMgr->LoadSpellTargetPositions();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        AddSC_azshara_commando_drop();
        sScriptMgr->SwapScriptContext(true);
    }
}

bool StoneOffersReturn(LootPlayer& player, Creature& stone)
{
    VisitMulgore(player, stone);
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = stone.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    for (auto const& entry : menu.GetMenuItems())
        if (menu.GetMenuId() == StoneMenu && entry.first == 0 && entry.second.Message.find("Valormok") != std::string::npos)
            return true;
    return false;
}

void SelectReturn(Player& player, Creature& stone)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = stone.GetGUID();
    select.GossipID = StoneMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature* PersonalActor(Unit& summoner, uint32 entry, Player const& owner, Player const& bystander)
{
    auto* actors = summoner.GetSummonList(entry);
    Require(actors->size() == 1, "A scene actor must be published once");
    auto* actor = ObjectAccessor::GetCreature(summoner, actors->front());
    Require(actor && actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == summoner.GetGUID(), "The original summon chain must own the actor");
    Require(actor->MustBeVisibleOnlyForSomePlayers() && actor->IsInPersonnalVisibilityList(owner.GetGUID()) &&
        !actor->IsInPersonnalVisibilityList(bystander.GetGUID()), "The scene must be personal to the rewarded player");
    return actor;
}

void CheckCommandoDrop()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_COMMANDO_MIGRATION");
    LoadCommandoDrop(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& andorel = *Spawn(map, 36919, 98551);
    auto& stone = *Spawn(map, 36918, 97978);
    auto& campVisual = *Spawn(map, 34346, 97983);
    LootPlayer player(KeepSession(map, "Commando Drop owner"), map, 361447, andorel.GetPosition());
    LootPlayer bystander(KeepSession(map, "Commando Drop bystander"), map, 361448, andorel.GetPosition());
    for (auto* actor : {&player, &bystander})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(20);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    // The Valormok arrival probe exercises this hand-in at Chawg.
    player.SetRewardedQuest(24497);
    VisitMulgore(player, andorel);
    Accept(player, andorel, CommandoDrop);
    Require(player.GetQuestStatus(CommandoDrop) == QUEST_STATUS_INCOMPLETE, "Andorel must offer the original hunt");
    Require(!StoneOffersReturn(player, stone) && !StoneOffersReturn(bystander, stone), "The shortcut must wait for the reward");
    SelectReturn(bystander, stone);
    Require(!bystander.IsBeingTeleported(), "A player without the reward cannot select the shortcut");
    VisitMulgore(player, stone);
    Reward(player, stone, CommandoDrop);
    Require(!player.GetQuestRewardStatus(CommandoDrop), "The stone must reject an incomplete hunt");

    uint32 expected = 0;
    for (auto spawn : LorekeeperSpawns)
    {
        auto& lorekeeper = *Spawn(map, Lorekeeper, spawn);
        VisitMulgore(player, lorekeeper);
        auto defeat = [&](Unit& finisher)
        {
            Require(finisher.IsValidAttackTarget(&lorekeeper), "An authentic Lorekeeper must be attackable");
            auto const damage = uint32(std::ceil(double(lorekeeper.GetHealth(&finisher)) *
                std::max(1.0f, lorekeeper.GetHealthMultiplierForTarget(&finisher)))) + 1;
            finisher.DealDamage(&lorekeeper, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        };
        if (expected == 4)
        {
            LorekeeperHuntingPet pet(player, map);
            defeat(pet);
        }
        else
            defeat(player);
        Tick(player, 500);
        Require(!lorekeeper.IsAlive() && player.GetQuestObjectiveData(CommandoDrop, Lorekeeper) == ++expected,
            "Each native death, including the pet's, must award exactly one kill");
    }
    Require(player.GetQuestStatus(CommandoDrop) == QUEST_STATUS_COMPLETE, "The five Lorekeepers must unlock the original stone");
    VisitMulgore(player, stone);
    Reward(player, stone, CommandoDrop);
    Require(player.GetQuestRewardStatus(CommandoDrop), "The original stone must reward the five deaths");
    Tick(player, 1500);
    auto const hasImage = bool(player.FindNearestCreature(AndorelImage, 20.0f, true));
    auto const offersReturn = StoneOffersReturn(player, stone);
    std::cout << "POINT original reward image=" << hasImage << " return=" << offersReturn << std::endl;
    if (!migration)
    {
        Require(!hasImage && !offersReturn, "The original data must reproduce the missing image and return option");
        std::cout << "EXPECTED COUNTERFACTUAL Commando Drop rewards five kills but omits both post-reward paths" << std::endl;
        return;
    }

    Require(hasImage && offersReturn && !player.IsBeingTeleported(), "The reward must start the scene and leave the choice to the player");
    Require(!StoneOffersReturn(bystander, stone), "A nearby player must still have no shortcut");
    auto& image = *PersonalActor(player, AndorelImage, player, bystander);
    auto const imageGuid = image.GetGUID();
    stone.CastSpell(&player, 69590, true);
    Require(PersonalActor(player, AndorelImage, player, bystander)->GetGUID() == imageGuid, "A replayed summon must keep the original image");
    auto const textReceipt = Access(CommandoTextReceiptTag{});
    auto pump = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        {
            image.Update(100);
            Tick(player, 100);
            map.MoveAllCreaturesInMoveList();
        }
    };
    pump(1800);
    Require(!(sCreatureTextMgr->*textReceipt)(&image, 0).empty() && image.GetSummonList(SquadEntries[0])->empty(),
        "Andorel must speak before summoning the squad");
    pump(8000);
    std::vector<ObjectGuid> children;
    for (auto entry : SquadEntries)
    {
        auto* fighter = PersonalActor(image, entry, player, bystander);
        Require(fighter->HasReactState(REACT_PASSIVE), "The squad must form up before its cue");
        children.push_back(fighter->GetGUID());
    }
    pump(13600);
    for (auto entry : {36926u, 36928u, 36930u})
        Require(!(sCreatureTextMgr->*textReceipt)(PersonalActor(image, entry, player, bystander), 0).empty(), "Squad lines must play in the reward scene");
    Require(!(sCreatureTextMgr->*textReceipt)(&image, 1).empty() && !(sCreatureTextMgr->*textReceipt)(&image, 2).empty(), "Andorel must give the squad cue and shortcut reminder");
    auto* fire = PersonalActor(image, 34346, player, bystander);
    Require(fire->HasAura(52855) && !campVisual.HasAura(52855), "Only the private copy of the visual anchor may show the camp fire");
    children.push_back(fire->GetGUID());

    Require(StoneOffersReturn(player, stone), "The reward holder must retain the original shortcut text");
    player.SetInCombatWith(&stone);
    SelectReturn(player, stone);
    Tick(player, 1000);
    Require(!player.IsBeingTeleported(), "The shortcut must wait until the player leaves combat");
    player.CombatStop(true);
    Require(StoneOffersReturn(player, stone), "A combat rejection must leave the shortcut available");
    SelectReturn(player, stone);
    Tick(player, 1500);
    Require(player.IsBeingTeleportedNear() && andorel.GetExactDist(&player.GetTeleportDest()) < 4.0f,
        "The selected native spell must take the player to Andorel in Valormok");
    auto const& arrival = player.GetTeleportDest();
    auto const surface = map.GetHeight(arrival.GetPositionX(), arrival.GetPositionY(), arrival.GetPositionZ() + 2.0f);
    Require(std::abs(surface - arrival.GetPositionZ()) < 1.5f, "The Valormok destination must match the terrain height");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && player.IsWithinDistInMap(&andorel, 4.0f), "A native movement acknowledgement must finish the return");
    image.Update(1000);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(imageGuid) && map.GetCreature(stone.GetGUID()) == &stone, "Leaving must clean up the private scene and retain the original stone");
    for (auto const& guid : children)
        Require(!map.GetCreature(guid), "Leaving must remove every private actor");
    Require(StoneOffersReturn(player, stone) && player.GetSummonList(AndorelImage)->empty(), "Only the shortcut must remain on a later visit");
    std::cout << "PASS Commando Drop private native scene, reward-gated gossip, combat rejection and acknowledged Valormok arrival" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCommandoDrop, false); }

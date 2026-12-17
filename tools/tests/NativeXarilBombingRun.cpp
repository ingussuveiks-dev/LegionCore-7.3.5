#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "SmartScriptMgr.h"
#include "MoveSpline.h"
#include "VehiclePackets.h"
#include <array>
#include <fstream>

void AddSC_xaril_bombing_run();

namespace
{
constexpr uint32 MapId = 870, Awaken = 31018, Story = 31211, Daily = 31216;
constexpr uint32 CaveXaril = 63606, HubXaril = 62151, StoryFlyer = 63675, DailyFlyer = 63779;
constexpr uint32 Bomb = 124201, Serum = 126308, Return = 124206, Mantid = 63613, Kunchong = 63625;
constexpr std::array<uint32, 8> EnemyTypes{{63613,63615,63635,63636,65455,63637,63625,65513}};
Position const Landing{125.0f,3230.0f,215.649f,4.9f};
Position const Chamber{-93.43f,4423.66f,53.9816f};
std::string UpdateFile;
void LoadXarilData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(31018,31211,31216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(372220,239706)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31018,31211,31216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(31018,31211,31216)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_questender ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureId IN(63606,62151,63675,63779)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(124256,124435,124201,126308,124205,126310,128620,124206)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=54897");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY(MenuID,OptionID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID=124435");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=63606");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Xaril migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete Xaril migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(31018,31211,31216)");
    LoadBarrensQuests(sql.c_str(), 3);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(31018,31211,31216)");
    Require(addons && addons->GetRowCount() == 3, "The original Xaril quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_xaril_bombing_run();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellTargetPositions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            !creature->IsQuestObjectExpired())
        {
            Require(!result, "Duplicate Xaril journey actor");
            result = creature;
        }
    return result;
}

void Tick(Map& map, std::initializer_list<LootPlayer*> players, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        for (auto* player : players)
        {
            player->Unit::Update(100);
            sScriptMgr->OnUpdate(player, 100);
            if (player->IsBeingTeleportedNear())
            {
                WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
                ack.MoverGUID = player->GetGUID();
                player->GetSession()->HandleMoveTeleportAck(ack);
            }
            for (auto entry : {StoryFlyer, DailyFlyer})
                if (auto* flyer = PersonalActor(*player, entry))
                    flyer->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

bool Start(LootPlayer& player, Creature& xaril)
{
    Move(player, xaril.GetNearPosition(1.0f,0.0f));
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = xaril.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    if (menu.GetMenuId() != 54897 || !menu.GetItem(0))
        return false;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = xaril.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    return true;
}

void Cast(LootPlayer& player, uint32 spell, Position const* target = nullptr)
{
    auto* flyer = player.GetVehicleCreatureBase();
    Require(flyer && flyer == player.GetUnitBeingMoved() && flyer->HasSpell(spell),
        "The original aircraft mover does not expose its native action");
    // The test advances movement in simulated map ticks, so allow the next
    // native cast without waiting for the real-time spell cooldown.
    player.RemoveSpellCooldown(spell);
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    if (target)
    {
        packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
        packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, flyer->GetPosition()};
        packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, *target};
        packet.Cast.MissileTrajectory.Speed = 45.0f;
        packet.Cast.MissileTrajectory.Pitch = std::atan2(target->GetPositionZ() - flyer->GetPositionZ(),
            flyer->GetExactDist2d(target->GetPositionX(), target->GetPositionY()));
    }
    player.GetSession()->HandleCastSpellOpcode(packet);
}

Creature* Target(LootPlayer& player, uint32 quest)
{
    auto* flyer = player.GetVehicleCreatureBase();
    if (!flyer)
        return nullptr;
    auto const scope = flyer->GetQuestObjectScope().lock();
    float distance = 320.0f;
    Creature* result = nullptr;
    for (size_t i = 0; i < EnemyTypes.size(); ++i)
    {
        if ((i < 5 && player.GetQuestObjectiveData(quest, Mantid) >= 200) ||
            (i >= 5 && player.GetQuestObjectiveData(quest, Kunchong) >= 3))
            continue;
        std::list<Creature*> targets;
        flyer->GetCreatureListWithEntryInGrid(targets, EnemyTypes[i], distance);
        for (auto* target : targets)
            if (target->IsAlive() && target->GetQuestObjectScope().lock() == scope)
            {
                float const candidate = flyer->GetExactDist(target);
                if (candidate < distance)
                {
                    result = target;
                    distance = candidate;
                }
            }
    }
    return result;
}

void Complete(Map& map, LootPlayer& player, Creature& hub, uint32 quest)
{
    uint32 const entry = quest == Story ? StoryFlyer : DailyFlyer;
    auto* flyer = PersonalActor(player, entry);
    Require(flyer && flyer->GetVehicleKit() && flyer->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetQuestObjectiveData(quest, HubXaril) == 1, "Xaril did not board the original seat or grant the talk objective");
    for (uint32 trial = 0; trial < 145 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE; ++trial)
    {
        if (auto* target = Target(player, quest))
        {
            Position const position = target->GetPosition();
            Cast(player, Serum, &position);
            Tick(map, {&player}, 3400);
            Cast(player, Bomb, &position);
        }
        Tick(map, {&player}, 3400);
    }
    std::cout << "SITE flight " << quest << ' ' << unsigned(player.getRace()) << " counts "
        << player.GetQuestObjectiveData(quest, Mantid) << ' ' << player.GetQuestObjectiveData(quest, Kunchong) << '\n';
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, Mantid) == 200 &&
        player.GetQuestObjectiveData(quest, Kunchong) == 3, "The original toxin impacts did not complete two hundred and three kills");
    if (quest == Daily)
        Cast(player, Return);
    Tick(map, {&player}, 95000);
    Require(!player.GetVehicle() && !PersonalActor(player, entry) && player.GetUnitBeingMoved() == &player &&
        player.GetExactDist(Landing) < 4.0f, "Xaril did not return the pilot at the hub");
    Move(player, hub.GetNearPosition(1.0f,0.0f));
    Reward(player, hub, quest);
    Require(quest == Daily ? player.IsQuestDailyRewarded(quest) : player.GetQuestRewardStatus(quest),
        "The real Xaril at the hub did not deliver the reward");
    std::cout << "PASS Xaril " << quest << ' ' << unsigned(player.getRace()) << " native flight and reward\n";
}

void CheckGroupCredit(Map& map, LootPlayer& player, Creature& cave)
{
    LootPlayer guest(KeepSession(map, "Xaril ground observer"), map, 3121111, cave.GetPosition());
    PrepareVisitor(guest, player.getRace());
    guest.SetLevel(90);
    guest.RewardQuest(sQuestDataStore->GetQuestTemplate(Awaken), 0, &cave, false);
    Accept(guest, cave, Story);
    Require(guest.GetQuestStatus(Story) == QUEST_STATUS_INCOMPLETE, "The ground observer is missing the active quest");
    auto* victim = Target(player, Story);
    Require(victim, "The pilot lacks a real bombing target for the group check");

    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Story, 0);
    for (auto* member : {&player, &guest})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);

    struct GroupCleanup
    {
        Group& Party;
        Player& Pilot;
        Player& Guest;
        ~GroupCleanup()
        {
            Pilot.SetGroup(nullptr, 0);
            Guest.SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } cleanup{group, player, guest};
    Move(guest, victim->GetPosition());
    Require(!guest.canSeeOrDetect(victim), "A party member outside the flight could see its private targets");
    Position const position = victim->GetPosition();
    ObjectGuid const target = victim->GetGUID();
    std::cout << "SITE group target " << victim->GetEntry() << ' ' << victim->GetHealth() << ' '
        << victim->GetCreatorGUID().IsVehicle() << ' ' << (victim->GetCreatorGUID() == player.GetVehicleBase()->GetGUID()) << '\n';
    Cast(player, Serum, &position);
    Tick(map, {&player, &guest}, 3400);
    Cast(player, Bomb, &position);
    Tick(map, {&player, &guest}, 3400);
    auto* surviving = map.GetCreature(target);
    std::cout << "SITE group credit " << player.GetQuestObjectiveData(Story, Mantid) << ' '
        << player.GetQuestObjectiveData(Story, Kunchong) << ' ' << guest.GetQuestObjectiveData(Story, Mantid) << ' '
        << guest.GetQuestObjectiveData(Story, Kunchong) << " target health " << (surviving ? surviving->GetHealth() : 0) << '\n';
    Require(!guest.GetQuestObjectiveData(Story, Mantid) && !guest.GetQuestObjectiveData(Story, Kunchong),
        "A ground party member shared flight credit");
    Require(player.GetQuestObjectiveData(Story, Mantid) + player.GetQuestObjectiveData(Story, Kunchong) > 0,
        "The seated pilot lost a genuine kill while grouped");
}

void CheckAbandon(Map& map, LootPlayer& player, Creature& hub)
{
    auto* aircraft = PersonalActor(player, DailyFlyer);
    Require(aircraft && Target(player, Daily), "The daily must be active in the flight sector before abandonment");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Daily);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(map, {&player}, 1000);
    Require(player.GetQuestStatus(Daily) == QUEST_STATUS_NONE && !player.GetVehicle() && !PersonalActor(player, DailyFlyer) &&
        player.GetExactDist(Landing) < 4.0f && !player.HasAura(124435), "Abandoning left the pilot in the air or kept the flight phase");
    Move(player, hub.GetPosition());
    Accept(player, hub, Daily);
    Require(player.GetQuestStatus(Daily) == QUEST_STATUS_INCOMPLETE && Start(player, hub),
        "Abandonment blocked a legitimate daily retry");
    Tick(map, {&player}, 60000);
}

void CheckXaril()
{
    LoadXarilData();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* cave = Spawn(map, CaveXaril, 372220);
    auto* hub = Spawn(map, HubXaril, 239706);
    auto const* previous = sQuestDataStore->GetQuestTemplate(Awaken);
    auto const* faction = sFactionStore.LookupEntry(1337);
    Require(cave && hub && previous && faction, "Xaril's original quest chain is missing");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Xaril native pilot"), map, 3121100 + race, Chamber);
        PrepareVisitor(player, race);
        player.SetLevel(90);
        Move(player, cave->GetPosition());
        Accept(player, *cave, Story);
        Require(player.GetQuestStatus(Story) == QUEST_STATUS_NONE && !Start(player, *cave),
            "The cave offered the story flight before Xaril was awakened");
        player.RewardQuest(previous, 0, cave, false);
        Accept(player, *cave, Story);
        Require(player.GetQuestStatus(Story) == QUEST_STATUS_INCOMPLETE && Start(player, *cave),
            "The awakened cave questgiver did not start the story flight");
        Tick(map, {&player}, 52000);
        Require(player.GetVehicleCreatureBase() && Target(player, Story), "The story flight did not reach the private battlefield");
        if (race == RACE_HUMAN)
            CheckGroupCredit(map, player, *cave);
        Complete(map, player, *hub, Story);
        Move(player, hub->GetPosition());
        Accept(player, *hub, Daily);
        Require(player.GetQuestStatus(Daily) == QUEST_STATUS_NONE, "The daily ignored its Revered requirement");
        player.GetReputationMgr().SetReputation(faction, 21000);
        Accept(player, *hub, Daily);
        Require(player.GetQuestStatus(Daily) == QUEST_STATUS_INCOMPLETE && Start(player, *hub),
            "The recognized player could not board the daily flight");
        Tick(map, {&player}, 60000);
        Require(player.GetVehicleCreatureBase() && Target(player, Daily), "The daily flight did not reach the private battlefield");
        if (race == RACE_HUMAN)
            CheckAbandon(map, player, *hub);
        Complete(map, player, *hub, Daily);
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckXaril, false);
}

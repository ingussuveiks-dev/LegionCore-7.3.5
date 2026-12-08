#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "Conversation.h"
#include "ConversationData.h"
#include "Garrison.h"
#include "GarrisonMgr.h"
#include "GridNotifiersImpl.h"
#include "PrimalFury.h"

void AddSC_garrison_primal_fury();

namespace
{
namespace Fury = PrimalFury;

void LoadFury(bool baseline)
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36134,36136,36162,36341,36342,37191,37192)");
    LoadBarrensQuests(query.c_str(), 7);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394052 AND 25394058 OR guid IN(326636,261244,25394049)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36341,36342,37191,37192)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36341,36342,37191,37192)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=854");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry IN(170311,170413,174604)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(37191,37192))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(36134,36136,36162,36341,36342,37191,37192)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_data AS SELECT * FROM legion_world.conversation_data WHERE entry IN(102,104)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_actor AS SELECT * FROM legion_world.conversation_actor WHERE entry IN(102,104)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_creature AS SELECT * FROM legion_world.conversation_creature WHERE entry IN(102,104)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.f));
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!baseline)
        AddSC_garrison_primal_fury();
    sScriptMgr->SwapScriptContext(true);
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellScene();
    sConversationDataStore->LoadConversationData();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1153, {}}, {1331, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void Select(LootPlayer& player, Creature const& actor, uint32 expected)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    if (player.PlayerTalkClass->GetGossipOptionAction(0) != expected)
    {
        auto const& route = Fury::For(player);
        std::cerr << "Gossip actor=" << actor.GetEntry() << " expected=" << expected << " alive=" << player.IsAlive() << " combat=" << player.isInCombat()
            << " distance=" << player.GetExactDist(&actor) << " visible=" << player.canSeeOrDetect(&actor)
            << " quest=" << player.GetQuestStatus(route.Quest) << " Azuka=" << player.GetQuestObjectiveData(route.Quest, Fury::Azuka)
            << " guide=" << player.GetQuestObjectiveData(route.Quest, route.Guide) << '\n';
    }
    Require(player.PlayerTalkClass->GetGossipOptionAction(0) == expected, "Incorrect gossip stage");
    if (!expected)
        return;

    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void StrikeDown(Unit& attacker, Creature& enemy)
{
    auto const damage = uint32(std::ceil(enemy.GetHealth() * enemy.GetHealthMultiplierForTarget(&attacker)));
    attacker.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!enemy.IsAlive(), "Native damage failed to defeat a Primal Fury boss");
}

Conversation* FindFinaleDialogue(Creature& escort, Fury::Route const& route)
{
    auto matches = [&escort, &route](WorldObject const* object)
    {
        return object->GetTypeId() == TYPEID_CONVERSATION && object->GetEntry() == Fury::FinaleConversation(route) &&
            object->IsInWorld() && static_cast<Conversation const*>(object)->GetCasterGUID() == escort.GetGUID();
    };
    WorldObject* dialogue = nullptr;
    Trinity::WorldObjectSearcher<decltype(matches)> searcher(&escort, dialogue, matches);
    escort.VisitNearbyObject(12.f, searcher);
    return static_cast<Conversation*>(dialogue);
}

void TransferForReward(LootPlayer& player, Map& map, Position const& destination)
{
    player.CombatStop(true);
    player.CastStop();
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&map);
    player.Relocate(destination);
    map.LoadGrid(player.GetPositionX(), player.GetPositionY());
    map.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.Unit::AddToWorld();
    player.GetSession()->SetMap(&map);
}

void TurnInFury(LootPlayer& player, Fury::Route const& route)
{
    bool const alliance = route.Quest == Fury::Alliance.Quest;
    uint32 const mapId = alliance ? 1331 : 1153;
    uint64 const spawn = alliance ? 25394049 : 261244;
    Position const origin = player.GetPosition();
    Map& world = *player.GetMap();
    MapInstanced parent(mapId, 0);
    InstanceMap home(mapId, 0, player.GetGUIDLow(), DIFFICULTY_NORMAL, &parent);
    struct ReturnToWorld
    {
        LootPlayer& player;
        Map& world;
        Position const& origin;
        ~ReturnToWorld() { TransferForReward(player, world, origin); }
    } restore{player, world, origin};

    if (alliance)
        player.SetRewardedQuest(36162);
    TransferForReward(player, home, SpawnPoint(spawn));
    auto& receiver = FindActor(player, alliance ? 84268 : 79740, spawn);
    Reward(player, receiver, route.SideQuest);
    Reward(player, receiver, route.Quest);
    Tick(player, 400);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetQuestRewardStatus(route.SideQuest) &&
        player.GetItemCount(120311) == 1 && player.GetItemCount(120312) == 1 && player.GetItemCount(120313) == 1,
        "The native garrison receiver did not deliver the three earned rewards");
    auto& followers = player.GetGarrison()->GetFollowers(GARRISON_TYPE_GARRISON);
    Require(std::count_if(followers.begin(), followers.end(), [](auto const& follower) { return follower.second.PacketInfo.GarrFollowerID == 217; }) == 1,
        "The faction-specific quest reward did not recruit follower 217 exactly once");
}

void DefeatAzuka(LootPlayer& player, Creature& azuka, bool exerciseInitiate)
{
    if (exerciseInitiate)
    {
        azuka.AI()->AttackStart(&player);
        player.DealDamage(&azuka, 10, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        azuka.AddThreat(&player, 10.f);
        Require(azuka.getVictim() == &player && azuka.isInCombat(), "Azuka did not engage the eligible player");
        std::list<Creature*> initiates;
        for (unsigned tick = 0; tick < 180 && initiates.empty(); ++tick)
        {
            azuka.Update(100);
            player.Unit::Update(100);
            player.GetCreatureListWithEntryInGrid(initiates, Fury::Initiate, 30.f);
        }
        if (initiates.empty())
            std::cout << "Azuka diagnostics: combat=" << azuka.isInCombat() << " casting=" << azuka.HasUnitState(UNIT_STATE_CASTING)
                << " victim=" << (azuka.getVictim() == &player) << " AI=" << azuka.IsAIEnabled << " health=" << azuka.GetHealth() << '\n';
        Require(initiates.size() == 1, "Azuka did not call a live Burning Blade Initiate");
        auto* initiate = initiates.front();
        Require(initiate->ToTempSummon() && initiate->ToTempSummon()->GetSummonerGUID() == azuka.GetGUID(),
            "The initiate did not belong to the actual Azuka");
        for (unsigned tick = 0; tick < 120 && initiate->IsAlive() && !initiate->IsDespawn(); ++tick)
        {
            initiate->Update(100);
            azuka.Unit::Update(100);
            initiate->GetMap()->MoveAllCreaturesInMoveList();
        }
        if (!azuka.HasAura(Fury::Sacrifice) || initiate->IsAlive())
            std::cout << "Initiate diagnostics: " << initiate->GetPositionX() << ',' << initiate->GetPositionY() << ',' << initiate->GetPositionZ()
                << " distance=" << initiate->GetExactDist(&azuka) << " lineOfSight=" << initiate->IsWithinLOSInMap(&azuka)
                << " alive=" << initiate->IsAlive() << " despawn=" << initiate->IsDespawn() << " Azuka buff=" << azuka.HasAura(174604) << '\n';
        Require(azuka.HasAura(Fury::Sacrifice) && !initiate->IsAlive(), "The initiate did not sacrifice itself and apply the native Soul of Flame to Azuka");
    }
    LootPet pet(player, *player.GetMap());
    pet.m_ControlledByPlayer = true;
    StrikeDown(pet, azuka);
}

void RunFury(Fury::Route const& route, uint8 race, bool exerciseInitiate)
{
    uint32 const questId = route.Quest;
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    Map map(Fury::MapId, questId, 0, DIFFICULTY_NONE);
    Group party;
    Position const officerPoint = SpawnPoint(route.OfficerSpawn);
    LootPlayer player(KeepSession(map, "Primal Fury player"), map, questId * 10 + 1, officerPoint);
    LootPlayer member(KeepSession(map, "Primal Fury eligible member"), map, questId * 10 + 2, officerPoint);
    LootPlayer visitor(KeepSession(map, "Primal Fury pending member"), map, questId * 10 + 3, officerPoint);
    struct Detach
    {
        std::array<LootPlayer*, 3> players;
        ~Detach()
        {
            for (auto* p : players)
            {
                p->SetGroup(nullptr);
                p->GetSession()->SetPlayer(nullptr);
            }
        }
    } detach{{&player, &member, &visitor}};

    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(questId * 10, 0);
    for (LootPlayer* p : detach.players)
    {
        PrepareVisitor(*p, race);
        p->SetLevel(100);
        p->SetMaxHealth(500000);
        p->SetHealth(500000);
        p->SetRewardedQuest(race == RACE_HUMAN ? 36134 : 36136);
        p->AddQuestAndCheckCompletion(quest, nullptr);
        p->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = p->GetGUID();
        slot.Class = p->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    auto& officer = FindActor(player, route.Officer, route.OfficerSpawn);
    Select(player, officer, 86639);
    Select(member, officer, 86639);
    Require(player.GetQuestObjectiveData(questId, route.Officer) == 1 && !visitor.GetQuestObjectiveData(questId, route.Officer),
        "Reporting for battle credited somebody else's attempt");

    for (auto* p : detach.players)
        Move(*p, SpawnPoint(Fury::GorgorekSpawn));
    auto& gorgorek = FindActor(player, Fury::Gorgorek, Fury::GorgorekSpawn);
    Require(gorgorek.getLevel() == 100 && gorgorek.GetHealth() == gorgorek.CountPctFromMaxHealth(25),
        "Gorgorek did not have his authored battle-worn health");
    Require(!visitor.canSeeOrDetect(&gorgorek), "An unreported group member saw Gorgorek");
    StrikeDown(player, gorgorek);
    for (auto* p : detach.players)
        Tick(*p, 300);
    Require(member.GetQuestObjectiveData(questId, Fury::Gorgorek) == 1 && !visitor.GetQuestObjectiveData(questId, Fury::Gorgorek),
        "Gorgorek's death missed a qualified member or advanced an unqualified one");

    for (auto* p : detach.players)
        Move(*p, SpawnPoint(Fury::AzukaSpawn));
    auto& azuka = FindActor(player, Fury::Azuka, Fury::AzukaSpawn);
    auto& weapon = FindActor(player, Fury::Sanketsu, Fury::SanketsuSpawn);
    Require(!player.canSeeOrDetect(&weapon), "Sanketsu appeared before Azuka's death");
    DefeatAzuka(player, azuka, exerciseInitiate);
    Tick(player, 400);
    Tick(member, 400);
    Require(player.canSeeOrDetect(&weapon) && !visitor.canSeeOrDetect(&weapon) && member.GetQuestObjectiveData(questId, Fury::Azuka),
        "The real pet kill did not unlock the original blade and group progression");
    Accept(player, weapon, route.SideQuest);
    Require(player.GetQuestStatus(route.SideQuest) == QUEST_STATUS_COMPLETE && sQuestDataStore->GetQuestTemplate(route.SideQuest)->RewardItemId[0] == 120313,
        "The independent Sanketsu offer or reward was unavailable");

    for (auto* p : detach.players)
        Move(*p, SpawnPoint(route.GuideSpawn));
    for (unsigned step = 0; step < 100 && player.isInCombat(); ++step)
        player.Unit::Update(100);
    Require(!player.isInCombat(), "The player remained in combat after Azuka's death and leaving her room");
    auto& guide = FindActor(player, route.Guide, route.GuideSpawn);
    Select(player, guide, 86744);
    Tick(player, 1000);
    auto* escort = Fury::FindEscort(player);
    Require(escort && !player.HasAura(route.SceneAura) && !player.HasSceneStatus(Fury::Scene, SCENE_LAUNCH) && !visitor.canSeeOrDetect(escort),
        "The native spell did not publish the private escort or began the presentation before arrival");
    Require(player.GetQuestObjectiveData(questId, route.Guide) == 1 && !player.GetQuestObjectiveData(questId, Fury::Witness),
        "Talking to the guide skipped the challenge");
    player.CastSpell(&player, Fury::WitnessSpell, true);
    Require(!player.GetQuestObjectiveData(questId, Fury::Witness), "Early challenge cast bypassed movement and scene checks");

    Move(player, SpawnPoint(Fury::GorgorekSpawn));
    escort->AI()->UpdateAI(1000);
    Require(escort->IsDespawn() && !Fury::FindEscort(player) && !player.HasAura(route.SceneAura) &&
        !player.GetQuestObjectiveData(questId, Fury::Witness), "Leaving the finale did not clean up without giving credit");
    map.RemoveAllObjectsInRemoveList();
    Move(player, SpawnPoint(route.GuideSpawn));
    Select(player, guide, 86744);
    Tick(player, 1000);
    escort = Fury::FindEscort(player);
    Require(escort && !player.HasAura(route.SceneAura) && player.GetQuestObjectiveData(questId, route.Guide) == 1,
        "The finale could not be retried with only one guide credit");

    for (auto* p : detach.players)
        Move(*p, Fury::WitnessPoint);
    ObjectGuid dialogueGuid;
    for (unsigned step = 0; step < 2000 && player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !escort->IsDespawn(); ++step)
    {
        escort->Unit::Update(100);
        escort->AI()->UpdateAI(100);
        player.Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
        if (dialogueGuid.IsEmpty() && player.HasAura(route.SceneAura))
        {
            auto* dialogue = FindFinaleDialogue(*escort, route);
            Require(dialogue && dialogue->HasQuestObjectScope() && player.canSeeOrDetect(dialogue) && !member.canSeeOrDetect(dialogue) &&
                player.HasSceneStatus(Fury::Scene, SCENE_LAUNCH) && !player.GetQuestObjectiveData(questId, Fury::Witness),
                "Arrival did not publish both private parts of the finale before quest credit");
            uint32 const first = questId == Fury::Alliance.Quest ? 390 : 400;
            auto const lines = dialogue->GetLines();
            Require(lines.size() == 4, "Missing authored faction lines");
            std::array<uint32, 4> const starts{0, 26000, 78000, 85000};
            for (std::size_t index = 0; index < starts.size(); ++index)
                Require(lines[index]->id == first + index && lines[index]->textId == starts[index], "Unexpected finale line or start time");
            dialogueGuid = dialogue->GetGUID();
        }
    }
    Require(!dialogueGuid.IsEmpty() && !ObjectAccessor::GetConversation(player, dialogueGuid) &&
        player.GetQuestObjectiveData(questId, Fury::Witness) == 1 && player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE &&
        !member.GetQuestObjectiveData(questId, Fury::Witness) && !visitor.GetQuestObjectiveData(questId, Fury::Witness),
        "The native route did not finish the witnessed challenge or advanced an unwitnessed group member");
    Require(!player.HasAura(route.SceneAura) && quest->RewardItemId[0] == 120311 && quest->RewardItemId[1] == 120312,
        "The challenge presentation did not retire or the original rewards are missing");
    TurnInFury(player, route);
}

void CheckFury()
{
    bool const baseline = std::getenv("STOLEN_HEART_BASELINE");
    LoadFury(baseline);
    auto const* scene = sSpellMgr->GetSpellScene(Fury::Scene);
    if (baseline)
    {
        Require(!scene && !sObjectMgr->GetCreatureData(Fury::GorgorekSpawn) && !sObjectMgr->GetCreatureData(Fury::SanketsuSpawn),
            "Original missing scene or actor no longer reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: no authored finale mapping, Gorgorek battle or Sanketsu source\n";
        return;
    }
    Require(scene && scene->SceneScriptPackageID == Fury::ScenePackage, "The Worldrender Finale is not registered");
    RunFury(Fury::Horde, RACE_ORC, false);
    RunFury(Fury::Alliance, RACE_HUMAN, true);
    std::cout << "PASS original faction reports, wound, both real deaths and eligible group credit, Sanketsu offer, witnessed finale, and both garrison turn-ins with items and follower\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFury, false);
}

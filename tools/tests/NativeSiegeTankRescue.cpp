#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "GroupMgr.h"
#include "ItemEnchantmentMgr.h"
#include "NPCPackets.h"

void AddSC_siege_tank_rescue();

namespace
{
constexpr uint32 MapId = 0;
constexpr uint32 Quest = 27468;
constexpr uint32 Prerequisite = 27433;
constexpr uint32 Crate = 61282;
constexpr uint32 Commander = 45524;
constexpr uint32 Tank = 45526;
constexpr uint32 Controller = 45527;
constexpr uint32 Engineer = 45523;
constexpr uint32 Grunt = 45187;
constexpr uint32 Spoke = 45580;
constexpr uint32 Defended = 45581;
constexpr uint32 Menu = 45714;

Creature& LoadPlaced(Map& map, uint32 guid, uint32 entry)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == MapId, "The original Siege Tank Rescue site is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "The placed Siege Tank Rescue actor did not load");
    return *actor;
}

std::vector<Creature*> FindChildren(Creature& site, uint32 entry)
{
    std::list<Creature*> nearby;
    site.GetCreatureListWithEntryInGrid(nearby, entry, 70.0f);
    std::vector<Creature*> children;
    for (auto* creature : nearby)
        if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == site.GetGUID() &&
            summon->IsAlive() && !summon->IsDespawn())
            children.push_back(summon);
    return children;
}

Creature& LoadCommander(Creature& site)
{
    auto* vehicle = site.GetVehicleKit();
    Require(vehicle, "The defense site does not use the native controller vehicle");
    for (uint8 tick = 0; tick < 30 && (!vehicle->GetPassenger(0) || !vehicle->GetPassenger(1)); ++tick)
    {
        for (auto entry : {Tank, Commander})
            for (auto* child : FindChildren(site, entry))
                child->Update(100);
        site.Update(100);
    }
    auto* tank = vehicle->GetPassenger(0);
    auto* commander = vehicle->GetPassenger(1);
    Require(tank && tank->GetEntry() == Tank && commander && commander->GetEntry() == Commander,
        "The tank and commander did not board the original NPC seats");
    Require(commander->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) &&
        commander->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC), "The commander can be forced into combat");
    return *commander->ToCreature();
}

void SelectDefense(LootPlayer& player, Creature const& commander, bool expectOption = true)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = commander.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    if (expectOption)
        Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == Menu &&
            player.PlayerTalkClass->GetGossipMenu().GetMenuItems().count(0),
            "The placed commander did not send the original spare-parts menu");

    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = commander.GetGUID();
    select.GossipIndex = 0;
    select.GossipID = Menu;
    player.GetSession()->HandleGossipSelectOption(select);
}

void StartQuest(LootPlayer& player, Creature& fargo, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(110);
    player.SetRewardedQuest(Prerequisite);
    Accept(player, fargo, Quest);
}

class SiegePet : public LootPet
{
public:
    SiegePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void FightUntilRepaired(Creature& site, LootPlayer& player)
{
    SiegePet pet(player, *site.GetMap());
    uint32 killed = 0;
    for (uint32 elapsed = 0; elapsed < 60000 && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        site.Update(100);
        for (auto* grunt : FindChildren(site, Grunt))
        {
            auto* target = grunt->getVictim();
            Require(target && target->GetEntry() == Engineer, "An Axebite Grunt did not actually attack a repair engineer");
            if (killed % 2 == 0)
                player.DealDamage(grunt, std::max(grunt->GetHealth(), grunt->GetHealth(&player)));
            else
                pet.DealDamage(grunt, std::max(grunt->GetHealth(), grunt->GetHealth(&pet)));
            Require(!grunt->IsAlive(), "A real player or pet finishing blow failed to stop the attacking grunt");
            ++killed;
        }
    }
    Require(killed == 6, "The defense did not send the six actual attacking grunts");
    Require(FindChildren(site, Engineer).empty() && FindChildren(site, Grunt).empty(), "Victory did not remove the encounter actors");
}

void CheckVictory(Map& map, Creature& fargo)
{
    LootPlayer main(KeepSession(map, "Siege tank rescuer"), map, 4, fargo.GetPosition());
    LootPlayer member(KeepSession(map, "Siege tank party member"), map, 5, fargo.GetPosition());
    LootPlayer bystander(KeepSession(map, "Siege tank passerby"), map, 6, fargo.GetPosition());
    LootPlayer horde(KeepSession(map, "Siege tank opposing faction"), map, 7, fargo.GetPosition());
    for (auto* player : {&main, &member, &bystander})
        StartQuest(*player, fargo, RACE_HUMAN);
    StartQuest(horde, fargo, RACE_ORC);
    Require(horde.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "The other faction was admitted to the Alliance quest");

    main.SetName("HighbankRescuer");
    member.SetName("HighbankCompanion");
    for (auto* player : {&main, &member})
    {
        Require(player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player->GetItemCount(Crate) == 1,
            "The real Fargo acceptance did not provide the parts");
        sWorld->AddCharacterInfo(player->GetGUID(), player->GetSession()->GetAccountId(), player->GetName(),
            GENDER_MALE, player->getRace(), player->getClass(), player->getLevel());
    }
    auto group = std::make_unique<Group>();
    Require(group->Create(&main), "Could not create an isolated defense party");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member), "Could not enroll the nearby party member");

    Creature& site = LoadPlaced(map, 153958, Controller);
    Creature& commander = LoadCommander(site);
    std::cout << "SITE " << site.GetDBTableGUIDLow() << " tank and commander seated\n";
    for (auto* player : {&main, &member, &bystander, &horde})
        Move(*player, commander.GetPosition());
    Require(!site.HandleSpellClick(&main) && !main.GetVehicle(), "The player could enter the commander or tank seat");
    SelectDefense(horde, commander, false);
    Require(FindChildren(site, Engineer).empty(), "The wrong faction started the repairs");
    main.DestroyItemCount(Crate, 1, true);
    SelectDefense(main, commander, false);
    Require(FindChildren(site, Engineer).empty(), "A player with no crate started the repairs");
    Require(main.AddItem(Crate, 1), "Could not restore the fixture's previously provided crate");
    SelectDefense(main, commander);

    Require(FindChildren(site, Engineer).size() == 2 && main.GetQuestObjectiveData(Quest, Spoke) == 1 &&
        member.GetQuestObjectiveData(Quest, Spoke) == 1 && !main.GetQuestObjectiveData(Quest, Defended),
        "The real gossip did not start two engineers and acknowledge the conversation exactly once");
    Require(main.GetItemCount(Crate) == 1, "The required turn-in crate was consumed by gossip");
    SelectDefense(bystander, commander, false);
    SelectDefense(main, commander, false);
    Require(FindChildren(site, Engineer).size() == 2 && !bystander.GetQuestObjectiveData(Quest, Spoke),
        "A busy commander restarted the shared defense or enrolled an unrelated player");

    FightUntilRepaired(site, main);
    Require(!bystander.GetQuestObjectiveData(Quest, Defended), "A nearby stranger was awarded a different party's defense");
    for (auto* player : {&main, &member})
    {
        Require(player->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(Quest, Defended) == 1,
            "The completed repair did not count for the eligible party member");
        Move(*player, fargo.GetPosition());
        uint32 reward = 0;
        auto package = sDB2Manager.GetQuestPackageItems(17574);
        Require(package, "The original quest reward package is missing");
        for (auto const* choice : *package)
            if (player->CanSelectQuestPackageItem(choice))
            {
                reward = choice->ItemID;
                break;
            }
        if (!reward)
            if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(17574); fallback && !fallback->empty())
                reward = fallback->front()->ItemID;
        Require(reward && !player->GetItemCount(reward), "The fixture did not start with an unclaimed reward package");
        Reward(*player, fargo, Quest);
        Require(player->GetQuestRewardStatus(Quest) && !player->GetItemCount(Crate) && player->GetItemCount(reward) == 1,
            "Fargo's normal reward choice did not consume the parts and record the actual reward");
    }
    std::cout << "PASS Siege Tank Rescue through Fargo's original reward for both eligible party members\n";
}

void CheckFailureAndRetry(Map& map, Creature& fargo)
{
    LootPlayer owner(KeepSession(map, "Siege defense retry"), map, 12, fargo.GetPosition());
    StartQuest(owner, fargo, RACE_HUMAN);

    Creature& first = LoadPlaced(map, 153959, Controller);
    Creature& firstCommander = LoadCommander(first);
    Move(owner, firstCommander.GetPosition());
    SelectDefense(owner, firstCommander);
    for (uint8 tick = 0; tick < 45; ++tick)
        first.Update(100);
    auto grunts = FindChildren(first, Grunt);
    auto engineers = FindChildren(first, Engineer);
    Require(!grunts.empty() && engineers.size() == 2, "The failure case had no actual engineers or attacker");
    auto* grunt = grunts.front();
    for (size_t i = 0; i < engineers.size(); ++i)
    {
        for (uint8 tick = 0; tick < 15 && (!grunt->getVictim() || !grunt->getVictim()->IsAlive()); ++tick)
        {
            grunt->Update(100);
            first.Update(100);
        }
        Unit* engineer = grunt->getVictim();
        std::cout << "SITE " << first.GetDBTableGUIDLow() << " attacker before engineer loss " << i + 1
            << ", victim " << (engineer ? engineer->GetEntry() : 0) << ", alive " << (engineer && engineer->IsAlive())
            << ", evading " << grunt->IsInEvadeMode() << ", workers " << FindChildren(first, Engineer).size() << '\n';
        Require(engineer && engineer->GetEntry() == Engineer && engineer->IsAlive(),
            "The surviving engineer was not targeted");
        grunt->DealDamage(engineer, 100000000);
        Require(!engineer->IsAlive(), "The attackers could not kill an engineer");
        first.Update(100);
    }
    for (uint8 tick = 0; tick < 15 && !first.IsDespawn(); ++tick)
        first.Update(100);
    std::cout << "SITE " << first.GetDBTableGUIDLow() << " failed repair result, attackers " << FindChildren(first, Grunt).size()
        << ", credit " << owner.GetQuestObjectiveData(Quest, Defended) << ", quest " << owner.GetQuestStatus(Quest)
        << ", crates " << owner.GetItemCount(Crate) << ", workers " << FindChildren(first, Engineer).size()
        << ", controller despawning " << first.IsDespawn() << '\n';
    Require(FindChildren(first, Grunt).empty() && !owner.GetQuestObjectiveData(Quest, Defended) &&
        owner.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && owner.GetItemCount(Crate) == 1,
        "Losing both engineers completed the objective, lost the crate or left attackers behind");

    Creature& second = LoadPlaced(map, 153960, Controller);
    Creature& secondCommander = LoadCommander(second);
    Move(owner, secondCommander.GetPosition());
    SelectDefense(owner, secondCommander);
    Require(FindChildren(second, Engineer).size() == 2 && owner.GetQuestObjectiveData(Quest, Spoke) == 1,
        "A subsequent legitimate retry could not start without duplicating conversation credit");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = owner.FindQuestSlot(Quest);
    owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
    for (uint8 tick = 0; tick < 15 && !second.IsDespawn(); ++tick)
        second.Update(100);
    Require(owner.GetQuestStatus(Quest) == QUEST_STATUS_NONE && FindChildren(second, Engineer).empty(),
        "An abandoned attempt kept the repair active");
    std::cout << "PASS losing the workers, retry and abandonment all use the real active quest\n";
}

void CheckSiegeTank()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_siege_tank_rescue();
    sScriptMgr->SwapScriptContext(true);

    std::string sql =
#include "NativeBaeldunRescue.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27433,27468) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 "
        "AND guid IN(152840,153958,153959,153960,153961,153962,153963)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest=27468");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest=27468");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory "
        "WHERE EntryOrAura=45527");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells "
        "WHERE npc_entry=45527");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=45714");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=45714");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=45714");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=15 AND SourceGroup=45714) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup=45527) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=27468)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 154000);
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    auto& lootQuery = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = lootQuery;
    lootQuery += " WHERE Entry=45187";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootQuery = original;
    Require(LootTemplates_Creature.GetLootFor(Grunt), "The original grunt loot table did not load");

    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    auto& fargo = LoadPlaced(map, 152840, 45168);
    CheckVictory(map, fargo);
    CheckFailureAndRetry(map, fargo);
    for (uint32 guid = 153961; guid <= 153963; ++guid)
        LoadCommander(LoadPlaced(map, guid, Controller));
    std::cout << "PASS all six original Highbank sites loaded both NPC seats\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSiegeTank, false); }

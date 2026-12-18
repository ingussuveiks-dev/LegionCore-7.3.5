#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CleaningHouse.h"
#include "GameObjectModel.h"
#include "MovementPackets.h"
#include "ScriptsData.h"
#include <fstream>

void AddSC_cleaning_house();

namespace
{
using namespace CleaningHouse;
constexpr uint32 EntryBlackout = 109760;
constexpr uint32 Spirit = 58253;
constexpr std::array<uint32, 3> Guides{58027, 58028, 58029};
constexpr std::array<uint32, 3> Bosses{Eddy, Jooga, Alemental};
constexpr std::array<uint32, 7> Actors{58027, 58028, 58029, Eddy, Jooga, Alemental, Spirit};

void LoadBreweryInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    constexpr char const* shadows[] = {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(210230,210231,210232)",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=206569",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30075,30076,30077,30078,30085)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30075,30076,30077,30078,30085)",
        "CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(56133,5613300)",
        "CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(58026,58027,58028,58029,158027,158028,158029)",
        "CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID BETWEEN 58026 AND 58029",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(109757,109758,109759,109760)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=30078"
    };
    for (auto statement : shadows)
        WorldDatabase.DirectExecute(statement);

    char const* migration = std::getenv("LEGION_CLEANING_HOUSE_UPDATE");
    Require(migration, "Set the staged Cleaning House migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Cleaning House migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30075,30076,30077,30078,30085)");
    LoadBarrensQuests(query.c_str(), 5);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_cleaning_house();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 920000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 920000);
    sObjectMgr->LoadCreatures();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void Select(Player& player, Creature const& guide, uint32 expected)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == expected && menu.GetItem(0), "The visitor did not receive the real room option");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipID = expected;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Ack(Player& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
}

std::vector<ObjectGuid> Props(Player& owner, uint32 entry)
{
    std::list<GameObject*> props;
    owner.GetGameObjectListWithEntryInGrid(props, entry, 32.0f);
    std::vector<ObjectGuid> owned;
    for (auto* object : props)
        if (object->HasQuestObjectScope() && !object->IsQuestObjectExpired() && object->isSpawned() && object->CanTargetQuestObject(&owner))
            owned.push_back(object->GetGUID());
    return owned;
}

void TickBrewery(Player& owner, uint32 elapsed)
{
    auto& map = *owner.GetMap();
    for (uint32 step = 0; step < elapsed; step += 100)
    {
        owner.Unit::Update(100);
        if (owner.IsBeingTeleportedNear())
            Ack(owner);
        for (auto entry : Actors)
            for (auto const& guid : GuidList(*owner.GetSummonList(entry)))
                if (auto* actor = map.GetCreature(guid))
                    actor->Update(100);
        for (auto entry : {210230u, 210231u, 210232u})
            for (auto guid : Props(owner, entry))
                if (auto* prop = map.GetGameObject(guid))
                    prop->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Strike(Unit& attacker, Creature& boss)
{
    attacker.DealDamage(&boss, boss.GetMaxHealth() * 2, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
}

void CheckEddy(Player& player, Creature& eddy)
{
    for (unsigned phase = 0; phase < 3; ++phase)
    {
        Strike(player, eddy);
        Require(eddy.IsAlive() && eddy.HasAura(110189), "A strong hit skipped a native Eddy shield");
        Strike(player, eddy);
        Require(eddy.IsAlive(), "Eddy died through an active shield");
        TickBrewery(player, 3000);
        auto bubbles = Props(player, 210231);
        Require(bubbles.size() == 3, "The shield did not spawn three separate Tiny Bubble traps");
        for (auto guid : bubbles)
        {
            auto* bubble = player.GetMap()->GetGameObject(guid);
            Require(bubble, "A bubble vanished before contact");
            Move(player, bubble->GetPosition());
            TickBrewery(player, 200);
        }
        Require(eddy.HasAura(110189) && eddy.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "Physical bubbles did not expose Eddy's weakened shield");
        Move(player, eddy.GetPosition());
        WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
        click.SpellClickUnitGuid = eddy.GetGUID();
        player.GetSession()->HandleSpellClick(click);
        Require(!eddy.HasAura(110189), "Clicking the actual weakened shield failed");
    }
    Strike(player, eddy);
}

void CheckJooga(LootPlayer& player, Creature& jooga)
{
    Require(jooga.HasAura(110182), "Jooga did not chase Li Li with Slippery");
    auto health = jooga.GetHealth();
    Strike(player, jooga);
    Require(jooga.GetHealth() == health, "A player hit killed Jooga while chasing");
    auto kegs = Props(player, 210230);
    Require(kegs.size() == 4, "Click-usable native kegs are missing");
    auto useKeg = [&]
    {
        for (auto guid : kegs)
        {
            auto* keg = player.GetMap()->GetGameObject(guid);
            Require(keg && keg->CanCollideWith(&player) && !keg->CanCollideWith(nullptr), "Private keg collision is missing");
            Move(player, keg->GetNearPosition(1.0f, 0.0f));
            keg->Use(&player);
            if (jooga.HasAura(110183))
                return;
        }
        Require(false, "Using a real native keg did not stun Jooga");
    };
    useKeg();
    Require(!jooga.HasAura(110182), "The stun did not end Jooga's chase");
    TickBrewery(player, 19000);
    Require(jooga.IsAlive() && jooga.HasAura(110182) && !jooga.HasAura(110183), "Jooga did not resume the chase after the first stun");
    useKeg();
    LootPet pet(player, *player.GetMap());
    pet.SetLevel(player.getLevel());
    pet.SetEffectiveLevel(player.GetEffectiveLevel());
    pet.setFaction(player.getFaction());
    pet.SetOwnerGUID(ObjectGuid::Empty);
    player.SetMinion(&pet, true);
    Strike(pet, jooga);
}

void CheckBrewery(uint8 race)
{
    Map map(MapId, 700 + race, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(ChenSpawn);
    Require(placement && placement->id == Chen, "Original public Chen spawn is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* chen = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Chen, ChenSpawn));
    Require(chen, "Original public Chen did not enter the map");
    LootPlayer player(KeepSession(map, "Cleaning House visitor"), map, 3007800 + race, chen->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(87);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetMaxHealth(200000);
    player.SetHealth(200000);
    player.SetClientControl(&player, true);

    auto* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    for (auto id : {30075u, 30076u, 30077u})
    {
        Require(!player.CanTakeQuest(quest, false), "Cleaning House ignored a missing prerequisite");
        // Establish earlier quest rewards for the starting fixture. Their routes are independent of this quest.
        auto* prerequisite = sQuestDataStore->GetQuestTemplate(id);
        player.AddQuest(prerequisite, nullptr);
        player.CompleteQuest(id);
        player.RewardQuest(prerequisite, 0, nullptr, false);
    }

    Accept(player, *chen, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasAura(EntryBlackout), "Quest acceptance started an unsolicited transfer");
    Select(player, *chen, 58026);
    Require(player.HasAura(EntryBlackout), "The real Chen option did not start the native entry blackout");
    TickBrewery(player, 9000);
    Require(player.GetAreaId() == Brewery && !player.HasPendingTeleport(), "The first transfer never reached the brewery");

    std::unordered_set<uint32> completed;
    for (size_t step = 0; step < 3; ++step)
    {
        size_t room = 0;
        for (; room < Guides.size() && !Owned(player, Guides[room]); ++room) { }
        Require(room < Guides.size() && completed.insert(Bosses[room]).second, "The next room was missing or already defeated");
        auto* guide = Owned(player, Guides[room]);
        Require(guide && guide->HasQuestObjectScope() && player.GetExactDist(guide) < 6.0f, "The native transfer did not deliver the visitor to a private guide");
        Select(player, *guide, Guides[room]);
        TickBrewery(player, 1000);
        if (Bosses[room] == Alemental)
        {
            Require(!Owned(player, Alemental) && Owned(player, Spirit), "Fizzy appeared before the spirits died");
            auto spirits = GuidList(*player.GetSummonList(Spirit));
            Require(spirits.size() == 9, "The original spirit stage is incomplete");
            for (auto const& guid : spirits)
                if (auto* spirit = map.GetCreature(guid); spirit && spirit->IsAlive())
                {
                    Strike(player, *spirit);
                    Require(!spirit->IsAlive(), "A Fizzy spirit did not actually die");
                }
            TickBrewery(player, 3000);
        }
        auto* boss = Owned(player, Bosses[room]);
        Require(boss && boss->IsAlive(), "The guide did not begin its encounter");
        Move(player, boss->GetNearPosition(2.0f, 0.0f));
        switch (Bosses[room])
        {
            case Eddy: CheckEddy(player, *boss); break;
            case Jooga: CheckJooga(player, *boss); break;
            case Alemental: Strike(player, *boss); break;
        }
        TickBrewery(player, 2000);
        Require(player.GetQuestObjectiveData(QuestId, Bosses[room]) == 1, "A real encounter death did not update its objective");
        std::cout << "SITE race=" << unsigned(race) << " completed boss=" << Bosses[room] << '\n';
        if (step == 0 && race == RACE_ORC)
        {
            sScriptMgr->OnPlayerLogin(&player);
            TickBrewery(player, 2000);
            Require(player.GetExactDist(chen) < 3.0f && player.GetQuestObjectiveData(QuestId, Bosses[room]) == 1,
                "Interrupted visit did not recover outside with earned progress");
            Select(player, *chen, 58026);
            TickBrewery(player, 10000);
            continue;
        }
        Move(player, guide->GetPosition());
        Select(player, *guide, Guides[room]);
        TickBrewery(player, 10000);
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetExactDist(chen) < 3.0f,
        "The final room did not return the completed visitor to public Chen");
    Reward(player, *chen, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(30085), false),
        "The ordinary Chen reward path did not unlock Into the Brewery");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS all three Cleaning House rooms and original Chen reward for race " << unsigned(race) << '\n';
}

void Check()
{
    LoadBreweryInputs();
    CheckBrewery(RACE_HUMAN);
    CheckBrewery(RACE_ORC);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }

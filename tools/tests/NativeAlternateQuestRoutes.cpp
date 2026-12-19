#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "GroupMgr.h"
#include "SmartScriptMgr.h"

namespace
{
struct Contact
{
    uint32 Entry;
    uint64 Spawn;
};

struct Route
{
    uint32 Quest;
    uint32 Previous;
    uint32 MapId;
    uint8 Race;
    uint8 Level;
    Contact Giver;
    Contact Receiver;
};

constexpr Route Translations{9696, 9779, 530, RACE_DRAENEI, 20, {17684, 17227}, {17825, 17290}};
constexpr Route Orendil{13623, 26473, 1, RACE_NIGHTELF, 24, {33204, 111561}, {3847, 113870}};
constexpr Route CruelIntentions{10136, 10392, 530, RACE_ORC, 63, {3230, 4669}, {3230, 4669}};
constexpr Route Overlord{10400, 10395, 530, RACE_HUMAN, 63, {16819, 11743}, {16819, 11743}};
constexpr Contact Arazzius{19191, 250638};

struct RoutePet : LootPet
{
    RoutePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

Creature& LoadContact(Map& map, Contact contact)
{
    auto placement = sObjectMgr->GetCreatureData(contact.Spawn);
    Require(placement && placement->id == contact.Entry && placement->mapid == map.GetId(), "The original quest actor has no placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), contact.Entry, contact.Spawn));
    Require(actor && actor->IsAlive(), "The original quest contact did not publish");
    return *actor;
}

void LoadAlternativeQuests()
{
    std::string const ids = "(9695,9696,9698,9779,10135,10136,10392,10395,10398,10400,1010,13623,26473)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + ids);
    LoadBarrensQuests(query.c_str(), 13);
    auto addons = WorldDatabase.Query(("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN" + ids).c_str());
    Require(bool(addons), "The fixture omitted the original alternative quest addons");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        uint32 const flags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(flags);
        if (quest->NextQuestID)
            if (auto* successor = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
                successor->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->Id) : int32(quest->Id));
    } while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(17227,17290,111561,113870,4669,11743,250638)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + ids).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + ids).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=19191 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=19191");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Arazzius.Entry), "The fixture did not load the original Arazzius loot");
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    auto maps = std::unordered_map<uint32, std::vector<uint32>>{{1, {}}, {530, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void AcceptAfterPredecessor(LootPlayer& player, Route const& route, Creature& giver)
{
    PrepareVisitor(player, route.Race);
    player.SetLevel(route.Level);
    Accept(player, giver, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "The quest was offered before its active prerequisite reward");
    // The test starts at a saved predecessor reward, then drives the normal offer and turn-in packets.
    player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "The active predecessor was unable to admit the route");
}

void CheckDelivery(Route const& route, uint32 item, uint32 successor)
{
    Map map(route.MapId, 0, 0, DIFFICULTY_NONE);
    auto& giver = LoadContact(map, route.Giver);
    auto& receiver = LoadContact(map, route.Receiver);
    LootPlayer player(KeepSession(map, "Alternative prerequisite delivery"), map, 6601996, giver.GetPosition());
    AcceptAfterPredecessor(player, route, giver);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(item) == 1,
        "The original offer did not deliver the one required carried item");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(route.Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(route.Quest) && !player.HasItemCount(item), "Abandoning left the supplied quest item behind");
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(item) == 1,
        "A fresh delivery attempt did not provide exactly one real item");
    Move(player, receiver.GetPosition());
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(item),
        "The original receiver did not consume the delivered item and grant its reward");
    if (successor)
    {
        Accept(player, receiver, successor);
        Require(player.IsActiveQuest(successor), "The original receiver did not offer the next quest after reward");
    }
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << route.Quest << " normal admission, genuine provided item, abandon/reaccept and receiver reward\n";
}

void CheckArazzius(Route const& route, bool usePet)
{
    Map map(route.MapId, 0, 0, DIFFICULTY_NONE);
    auto& officer = LoadContact(map, route.Giver);
    auto& boss = LoadContact(map, Arazzius);
    LootPlayer player(KeepSession(map, "Hellfire Arazzius challenger"), map, 6601996, officer.GetPosition());
    LootPlayer member(KeepSession(map, "Hellfire Arazzius group member"), map, 6601997, officer.GetPosition());
    for (auto* recipient : {&player, &member})
        AcceptAfterPredecessor(*recipient, route, officer);
    Reward(player, officer, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestRewardStatus(route.Quest),
        "The original officer rewarded a quest without Arazzius' death");

    auto unbind = [&player, &member](Group* group)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(unbind)> group(new Group(), unbind);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(route.Quest, 0);
    for (auto* recipient : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = recipient->GetGUID();
        slot.Class = recipient->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        recipient->SetGroup(group.get(), 0);
        Move(*recipient, boss.GetPosition());
    }
    sGroupMgr->AddGroup(group.get());
    Require(player.IsValidAttackTarget(&boss) && member.IsAtGroupRewardDistance(&boss), "The group could not reach and attack the original Arazzius");
    auto strike = [&boss](Unit& killer)
    {
        double const damage = std::ceil(double(boss.GetHealth(&killer)) * boss.GetHealthMultiplierForTarget(&killer)) + 1.0;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "The original boss had invalid combat scaling");
        killer.DealDamage(&boss, uint32(damage));
    };
    if (usePet)
    {
        RoutePet pet(player, map);
        pet.Relocate(boss.GetPosition());
        strike(pet);
    }
    else
        strike(player);

    Require(!boss.IsAlive(), "A valid final blow did not kill the original Arazzius");
    for (auto* recipient : {&player, &member})
    {
        recipient->Unit::Update(200);
        Require(recipient->GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && recipient->GetQuestObjectiveData(route.Quest, Arazzius.Entry) == 1,
            "Arazzius' true death did not award exactly one quest credit to the player or eligible group member");
        Move(*recipient, officer.GetPosition());
        Reward(*recipient, officer, route.Quest);
        Require(recipient->GetQuestRewardStatus(route.Quest), "The original faction officer did not grant the Arazzius reward");
    }
    group.reset();
    member.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << route.Quest << " true Arazzius death, eligible group credit and original faction reward\n";
}

void CheckAlternativeRoutes()
{
    LoadAlternativeQuests();
    char const* mode = std::getenv("LEGION_ALT_QUEST_ROUTE");
    Require(mode, "An alternate quest route was not selected");
    auto const selected = std::string_view(mode);
    if (selected == "translations")
        CheckDelivery(Translations, 24399, 9698);
    else if (selected == "orendil")
        CheckDelivery(Orendil, 45025, 0);
    else if (selected == "cruel")
        CheckArazzius(CruelIntentions, true);
    else if (selected == "overlord")
        CheckArazzius(Overlord, false);
    else
        Require(false, "Unknown alternate quest route");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAlternativeRoutes, false); }

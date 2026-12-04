#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 EasternKingdoms = 0, AllianceQuest = 7043, HordeQuest = 6983;
constexpr uint32 TreatsBag = 209497, OtherBag = 209506, Treats = 17662, OpenTreats = 102781;
Position const BagLocation{226.196f, -280.43f, 147.011f, 0.0f};

void LoadTreats(bool baseline)
{
    LoadBarrensQuests(
#include "NativeWinterVeilTreats.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=102781");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original quest item text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
}

GameObject& PlaceBag(Map& map, uint32 entry)
{
    auto bag = new GameObject;
    auto guid = sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate();
    Require(bag->Create(guid, entry, &map, PHASEMASK_NORMAL, BagLocation, G3D::Quat(), 100, GO_STATE_READY),
        "The existing Winter Veil bag did not initialize");
    Require(map.AddToMap(bag) && bag->IsInWorld(), "The Winter Veil bag did not enter the world");
    return *bag;
}

void OpenBag(LootPlayer& player, GameObject& bag)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = bag.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Advance(player, 4000);
}

void CheckTreats()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeWinterVeilTreats.Baseline", false);
    LoadTreats(baseline);
    Map map(EasternKingdoms, 300, 0, DIFFICULTY_NONE);
    LootPlayer alliance(KeepSession(map, "Winter Veil Alliance"), map, 952, BagLocation);
    LootPlayer horde(KeepSession(map, "Winter Veil Horde"), map, 953, BagLocation);
    LootPlayer visitor(KeepSession(map, "Winter Veil visitor"), map, 954, BagLocation);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(visitor, RACE_HUMAN);
    for (auto player : {&alliance, &horde, &visitor})
        player->SetLevel(80);
    auto allianceQuest = sQuestDataStore->GetQuestTemplate(AllianceQuest);
    auto hordeQuest = sQuestDataStore->GetQuestTemplate(HordeQuest);
    alliance.AddQuest(allianceQuest, nullptr);
    horde.AddQuest(hordeQuest, nullptr);
    Require(alliance.HasQuestForItem(Treats) && horde.HasQuestForItem(Treats), "The two original quest logs did not require the treats");

    OpenBag(visitor, PlaceBag(map, TreatsBag));
    if (baseline)
    {
        Require(visitor.GetItemCount(Treats) >= 1, "The baseline did not reproduce unqualified Stolen Treats loot");
        std::cout << "PASS expected-broken baseline: the neutral bag gives Stolen Treats without their quest\n";
        return;
    }
    Require(!visitor.HasItemCount(Treats) && visitor.CastSpell(&visitor, OpenTreats, true) != SPELL_CAST_OK,
        "The shared bag or its spell accepted a visitor without the quest");

    OpenBag(alliance, PlaceBag(map, TreatsBag));
    OpenBag(horde, PlaceBag(map, TreatsBag));
    Require(alliance.GetItemCount(Treats) == 1 && horde.GetItemCount(Treats) == 1,
        "The original bag did not make exactly one item for both eligible factions");
    OpenBag(alliance, PlaceBag(map, TreatsBag));
    Require(alliance.GetItemCount(Treats) == 1, "A second bag gave duplicate treats before the Metzen objective");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(HordeQuest);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!horde.HasItemCount(Treats), "Abandoning left the Winter Veil quest item in the bags");
    OpenBag(horde, PlaceBag(map, OtherBag));
    Require(!horde.HasItemCount(Treats), "The faction-specific bag gave an item after abandonment");
    horde.AddQuest(hordeQuest, nullptr);
    OpenBag(horde, PlaceBag(map, OtherBag));
    Require(horde.GetItemCount(Treats) == 1 && horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_INCOMPLETE,
        "The original Horde bag did not restore its treat on a new attempt or skipped Metzen");
    std::cout << "PASS native Winter Veil treats: actual shared bags, both quest logs, visitor denial and abandonment retry\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckTreats, false);
}

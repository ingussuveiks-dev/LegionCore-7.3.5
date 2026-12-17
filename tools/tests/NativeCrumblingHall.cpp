#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include <fstream>

void AddSC_crumbling_hall();

namespace
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 30277;
constexpr uint32 Anji = 58919;
constexpr uint32 Switch = 214477;
constexpr uint32 Wall = 214473;
constexpr uint32 Credit = 65286;
constexpr uint32 Artifact = 214394;
constexpr uint32 Item = 87790;
constexpr uint32 Opening = 3365;
Position const Room{1803.65f, 1964.30f, 236.943f, 4.65f};
Position const Altar{1769.54f, 1958.82f, 240.349f, 6.24f};
std::string UpdateFile;

void LoadVault()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID=30277");
    LoadBarrensQuests(sql.c_str(), 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=233673");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=30277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=30277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(214393,214394,214473,214477)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=870 AND areaId=6503 AND id IN(214393,214394,214473,214477)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=43146");
    std::ifstream update(UpdateFile);
    Require(bool(update), "Unable to read the staged Crumbling Hall SQL");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.find_last_not_of(" \t\r") != std::string::npos && line[line.find_last_not_of(" \t\r")] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete staged migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_crumbling_hall();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1 &&
        LootTemplates_Gameobject.HaveQuestLootFor(43146), "Native loot store did not load exactly the original relic row");
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void GoTo(Player& player, Position const& target)
{
    Move(player,target);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

GameObject* PersonalObject(Player& player, uint32 entry)
{
    std::list<GameObject*> objects;
    player.GetGameObjectListWithEntryInGrid(objects, entry, 65.0f);
    GameObject* found = nullptr;
    for (auto* object : objects)
        if (object->isSpawned() && object->GetOwnerGUID() == player.GetGUID() && !object->IsQuestObjectExpired())
        {
            Require(!found, "Duplicate personal vault object");
            found = object;
        }
    return found;
}

void Tick(LootPlayer& player, GameObject& orb, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        orb.Update(100);
        for (auto entry : {Wall, Artifact})
            if (auto* object = PersonalObject(player, entry))
                object->Update(100);
        map.RemoveAllObjectsInRemoveList();
    }
}

void Open(LootPlayer& player, GameObject& orb, GameObject& object)
{
    Require(player.CastSpell(&object, Opening, false) == SPELL_CAST_OK, "Native Opening could not start");
    Tick(player, orb, 5000);
}

void TakeArtifact(LootPlayer& player, GameObject& chest)
{
    Require(player.GetLootGUID() == chest.GetGUID(), "Native Opening did not show the artifact loot");
    WorldPackets::Loot::LootResponse response;
    chest.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == Item)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({chest.loot.GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            return;
        }
    Require(false, "The genuine artifact is missing from the loot response");
}

void CheckVault()
{
    LoadVault();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto const* anji = sObjectMgr->GetCreatureData(233673);
    auto const* switchData = sObjectMgr->GetGOData(97135);
    Require(anji && switchData && !sObjectMgr->GetGOData(96747) && !sObjectMgr->GetGOData(96746) &&
        !sObjectMgr->GetGOData(87283), "The vault did not retain exactly the intended static switch and questgiver");
    map.LoadGrid(anji->posX, anji->posY);
    map.LoadGrid(switchData->posX, switchData->posY);
    auto* giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId,Anji,233673));
    auto* orb = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId,Switch,97135));
    Require(giver && orb && orb->GetGoType() == GAMEOBJECT_TYPE_GOOBER && orb->GetGOInfo()->GetLockId() == 1691,
        "Original questgiver or configured switch did not publish");

    LootPlayer alliance(KeepSession(map,"Crumbling Hall Alliance"),map,3027701,giver->GetPosition());
    LootPlayer horde(KeepSession(map,"Crumbling Hall Horde"),map,3027702,giver->GetPosition());
    LootPlayer guest(KeepSession(map,"Crumbling Hall guest"),map,3027703,Room);
    PrepareVisitor(alliance,RACE_HUMAN);
    PrepareVisitor(horde,RACE_ORC);
    PrepareVisitor(guest,RACE_HUMAN);
    for (auto* player : {&alliance,&horde})
    {
        player->SetLevel(90);
        Accept(*player,*giver,QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Anji did not accept the faction's daily");
        GoTo(*player, Room);
        Require(player->GetAreaId() == 6503, "The real vault floor did not resolve its area");
    }
    Tick(alliance,*orb,1000);
    auto* allianceWall = PersonalObject(alliance,Wall);
    auto* hordeWall = PersonalObject(horde,Wall);
    Require(allianceWall && hordeWall && !PersonalObject(guest,Wall) && !PersonalObject(alliance,Artifact),
        "Wall ownership or pre-switch artifact admission is incorrect");
    auto const lineIsOpen = [&map](WorldObject const* viewer)
    {
        return map.isInLineOfSight(1773.789f,1967.112f,242.0f,1771.549f,1961.547f,242.0f,{},VMAP::ModelIgnoreFlags::Nothing,nullptr,viewer);
    };
    Require(!lineIsOpen(&alliance) && !lineIsOpen(&horde) && lineIsOpen(&guest),
        "The extracted wall mesh did not block only its quest owner");
    Require(orb->IsNeverVisible(&guest) && !orb->IsNeverVisible(&alliance), "The switch is visible to an ineligible player");
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = orb->GetGUID();
    alliance.GetSession()->HandleGameObjectUse(use);
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = orb->GetGUID();
    alliance.GetSession()->HandleGameobjectReportUse(report);
    Require(!alliance.GetQuestObjectiveData(QuestId,Credit) && !PersonalObject(alliance,Artifact), "Plain use bypassed the switch's Opening cast");

    auto const initialWall = allianceWall->GetGUID();
    GoTo(alliance,giver->GetPosition());
    Tick(alliance,*orb,600);
    Require(!map.GetGameObject(initialWall), "Leaving the vault did not clean up the private wall");
    GoTo(alliance,Room);
    Tick(alliance,*orb,600);
    auto* restoredWall = PersonalObject(alliance,Wall);
    Require(restoredWall && restoredWall->GetGUID() != initialWall,
        "Returning did not reconstruct the closed private wall");

    auto const oldAttempt = restoredWall->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = alliance.FindQuestSlot(QuestId);
    alliance.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(restoredWall->IsQuestObjectExpired() && lineIsOpen(&alliance), "Abandoning left the previous wall's collision active");
    Tick(alliance,*orb,600);
    Require(!map.GetGameObject(oldAttempt), "Abandoning left the previous wall in the map");
    GoTo(alliance,giver->GetPosition());
    Accept(alliance,*giver,QuestId);
    GoTo(alliance,Room);
    Tick(alliance,*orb,600);
    Require(PersonalObject(alliance,Wall) && !PersonalObject(alliance,Artifact) && !lineIsOpen(&alliance),
        "A new attempt did not start with one closed wall and no relic");

    Open(alliance,*orb,*orb);
    Require(alliance.GetQuestObjectiveData(QuestId,Credit) == 1 && !horde.GetQuestObjectiveData(QuestId,Credit) &&
        !PersonalObject(alliance,Wall) && PersonalObject(horde,Wall) && lineIsOpen(&alliance) && !lineIsOpen(&horde),
        "The completed switch did not open only its owner's actual collision and grant one credit");
    auto* firstRelic = PersonalObject(alliance,Artifact);
    Require(firstRelic, "The genuine activation did not publish the altar relic");
    auto const firstRelicId = firstRelic->GetGUID();
    alliance.CastSpell(orb, Opening, false);
    Tick(alliance,*orb,3000);
    Require(alliance.GetQuestObjectiveData(QuestId,Credit) == 1 && PersonalObject(alliance,Artifact) &&
        PersonalObject(alliance,Artifact)->GetGUID() == firstRelicId, "A repeated cast duplicated or replaced the unopened relic");
    Open(horde,*orb,*orb);
    Require(horde.GetQuestObjectiveData(QuestId,Credit) == 1, "The later Horde activation did not have its own credit");

    for (auto* player : {&alliance,&horde})
    {
        GoTo(*player,Altar);
        auto* chest = PersonalObject(*player,Artifact);
        Require(chest && chest->GetGoType() == GAMEOBJECT_TYPE_CHEST && chest->GetGOInfo()->GetLockId() == 1690 &&
            !chest->CanTargetQuestObject(player == &alliance ? &horde : &alliance), "Missing owner-only native artifact chest");
        if (player == &alliance)
        {
            auto const chestId = chest->GetGUID();
            GoTo(*player,giver->GetPosition());
            Tick(*player,*orb,600);
            Require(!map.GetGameObject(chestId), "Leaving retained the old chest");
            GoTo(*player,Altar);
            Tick(*player,*orb,600);
            chest = PersonalObject(*player,Artifact);
            Require(chest && chest->GetGUID() != chestId && player->GetQuestObjectiveData(QuestId,Credit) == 1,
                "Saved wall credit did not regenerate only the relic on re-entry");
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player->GetInventoryEndSlot(); ++slot)
            {
                ItemPosCountVec position;
                position.emplace_back(uint16(INVENTORY_SLOT_BAG_0 << 8) | slot, 1);
                Require(player->StoreNewItem(position, 2589, true), "Unable to fill the native backpack");
            }
            Open(*player,*orb,*chest);
            TakeArtifact(*player,*chest);
            Require(!player->HasItemCount(Item,1,false) && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
                "A full backpack silently consumed the relic or finished the quest");
            player->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
        }
        auto const chestId = chest->GetGUID();
        Open(*player,*orb,*chest);
        chest = map.GetGameObject(chestId);
        Require(chest, "Retry removed the owner's pending artifact chest");
        TakeArtifact(*player,*chest);
        Require(player->GetItemCount(Item,false) == 1 && player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
            "Native inventory loot did not finish both objectives");
        GoTo(*player,giver->GetPosition());
        Reward(*player,*giver,QuestId);
        Require(player->GetDailyQuestStatus(QuestId) == QUEST_STATUS_REWARDED && !player->HasItemCount(Item,1,false),
            "Anji did not consume the real relic for the faction's daily reward");
        std::cout << "PASS " << unsigned(player->getRace()) << " real Opening casts, personal collision, recovery, native artifact loot and Anji reward\n";
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckVault, false);
}

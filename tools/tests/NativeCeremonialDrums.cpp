#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "Group.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Highmountain = 1220;
constexpr uint32 QuestId = 42622;
constexpr uint32 FormerPrerequisite = 38909;
constexpr uint32 Prerequisite = 39992;
constexpr uint32 Torv = 108017;
constexpr uint64 TorvSpawn = 283836;
constexpr uint32 Drumtaker = 108145;
constexpr uint32 SmallDrum = 250905;
constexpr uint64 FirstDrumtaker = 12889510;

void LoadDrums()
{
    LoadBarrensQuests(
#include "NativeCeremonialDrums.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1220 AND (guid=283836 OR guid BETWEEN 12889510 AND 12889527)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=42622");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1220 AND id IN(250903,250904,250905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(250903,250904,250905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(250903,250904,250905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=108145");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND ConditionValue1=42622 AND SourceGroup IN(7503,7731)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE (zoneId=7503 AND entry=407) OR (zoneId=7731 AND entry=400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=42622");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=108145");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    Require(sObjectMgr->LoadTrinityStrings(), "The native quest messages did not load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    sQuestDataStore->LoadGameObjectForQuests();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Highmountain,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Highmountain,{}}});
}


struct DrumPet : LootPet
{
    DrumPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

struct DrumParty : Group
{
    DrumParty(LootPlayer& leader, LootPlayer& partner) : Members{&leader, &partner}
    {
        for (auto player : Members)
        {
            MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            player->SetGroup(this, 0);
        }
    }

    ~DrumParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
    }

    std::array<LootPlayer*, 2> Members;
};

Creature& FindActor(Map& map, uint32 entry, uint64 spawnId)
{
    auto spawn = sObjectMgr->GetCreatureData(spawnId);
    Require(spawn && spawn->id == entry, "An original Thunder Totem actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Highmountain, entry, spawnId));
    Require(actor && actor->IsAlive(), "The original Thunder Totem actor did not load");
    return *actor;
}

void Walk(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
}

void KillDrumtaker(LootPlayer& player, Creature& enemy, bool withPet)
{
    Walk(player, enemy.GetPosition());
    Require(player.InSamePhase(&enemy) && enemy.GetHealth(), "No live phased drumtaker was available");
    if (withPet)
    {
        DrumPet pet(player, *player.GetMap());
        pet.setFaction(player.getFaction());
        pet.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&pet)));
    }
    else
        player.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&player)));
    Advance(player, 200);
    Require(!enemy.IsAlive(), "A real hit did not kill the drumtaker");
}

constexpr uint32 SmallItem = 138197;

std::vector<GameObject*> SmallDrops(LootPlayer const& player)
{
    std::list<GameObject*> nearby;
    player.GetGameObjectListWithEntryInGrid(nearby, SmallDrum, 80.f);
    std::vector<GameObject*> own;
    for (auto object : nearby)
        if (object->isSpawned() && object->GetSpellId() == 214759 && object->CanTargetQuestObject(&player))
            own.push_back(object);
    return own;
}

void OpenDrum(LootPlayer& player, GameObject& drum)
{
    Walk(player, drum.GetPosition());
    drum.Update(5000);
    player.CastSpell(&drum, 3365, false);
    Tick(player, 7000);
}

void LootDrum(LootPlayer& player, GameObject& drum, uint32 item, bool canStore = true)
{
    uint32 const before = player.GetItemCount(item, false);
    OpenDrum(player, drum);
    if (player.GetLootGUID() != drum.GetGUID())
    {
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        std::cout << "SITE failed open " << drum.GetEntry() << ' ' << drum.GetDBTableGUIDLow() << " zone " << zone
                  << " area " << area << " phase " << player.InSamePhase(&drum) << " ready " << drum.getLootState()
                  << " los " << player.IsWithinLOSInMap(&drum) << " available " << drum.isSpawned() << '\n';
        throw std::runtime_error("The native spell did not open the drum");
    }
    auto& loot = drum.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == item, "The native drum showed the wrong item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot.GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = drum.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(item, false) == before + uint32(canStore), "Native loot lost or duplicated the drum");
}

uint16 FillBackpack(LootPlayer& player)
{
    uint16 lastPosition = 0;
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec position;
        auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, 25, 1);
        if (result == EQUIP_ERR_INV_FULL)
            return lastPosition;
        Require(result == EQUIP_ERR_OK && !position.empty() && player.StoreNewItem(position, 25, true),
            "The test could not fill the backpack");
        lastPosition = position.front().pos;
    }
    throw std::runtime_error("The backpack did not become full");
}

void CheckOriginalDrums()
{
    Map map(Highmountain, 541, 0, DIFFICULTY_NONE);
    auto& torv = FindActor(map, Torv, TorvSpawn);
    Require(torv.hasQuest(QuestId) && torv.hasInvolvedQuest(QuestId), "Torv's quest links are missing");
    LootPlayer player(KeepSession(map, "Ceremonial drums participant"), map, 841, torv.GetPosition());
    LootPlayer bystander(KeepSession(map, "Ceremonial drums bystander"), map, 842, torv.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(bystander, RACE_ORC);
    player.SetLevel(100);
    bystander.SetLevel(100);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(FormerPrerequisite);
    const_cast<RewardedQuestSet&>(bystander.getRewardedQuests()).insert(FormerPrerequisite);
    Accept(player, torv, QuestId);
    Accept(bystander, torv, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Original early offer was not available");
    auto& drumtaker = FindActor(map, Drumtaker, FirstDrumtaker);
    KillDrumtaker(player, drumtaker, true);
    std::list<GameObject*> props;
    player.GetGameObjectListWithEntryInGrid(props, SmallDrum, 30.f);
    Require(props.size() == 1, "Original action did not publish its small drum");
    auto prop = props.front();
    Walk(bystander, prop->GetPosition());
    Require(!prop->HasQuestObjectScope() && prop->GetSpellId() != 214759 && bystander.canSeeOrDetect(prop),
        "Original counterfactual did not expose a shared object");
    std::cout << "EXPECTED COUNTERFACTUAL: Torv offers early and the pet kill publishes one shared drum\n";
}

void CheckRestoredDrums(uint8 race)
{
    Map map(Highmountain, race == RACE_HUMAN ? 541 : 542, 0, DIFFICULTY_NONE);
    auto& torv = FindActor(map, Torv, TorvSpawn);
    Require(torv.hasQuest(QuestId) && torv.hasInvolvedQuest(QuestId), "Torv's quest links are missing");
    LootPlayer player(KeepSession(map, "Ceremonial drums participant"), map, 841, torv.GetPosition());
    LootPlayer partner(KeepSession(map, "Ceremonial drums partner"), map, 842, torv.GetPosition());
    LootPlayer bystander(KeepSession(map, "Ceremonial drums bystander"), map, 843, torv.GetPosition());
    for (auto visitor : {&player, &partner, &bystander})
    {
        PrepareVisitor(*visitor, race);
        visitor->SetLevel(100);
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(FormerPrerequisite);
        Accept(*visitor, torv, QuestId);
        Require(visitor->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Torv offered the quest before the Huln finale");
        if (visitor != &bystander)
        {
            const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(Prerequisite);
            Accept(*visitor, torv, QuestId);
            Require(visitor->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Torv did not offer the unlocked quest");
        }
    }

    auto& first = FindActor(map, Drumtaker, FirstDrumtaker);
    auto& second = FindActor(map, Drumtaker, FirstDrumtaker + 1);
    {
        DrumParty group(player, partner);
        Walk(partner, first.GetPosition());
        Walk(bystander, first.GetPosition());
        KillDrumtaker(player, first, true);
        Advance(partner, 200);
        Require(SmallDrops(player).size() == 1 && SmallDrops(partner).size() == 1 && SmallDrops(bystander).empty(),
            "A pet kill did not publish one drum per eligible grouped player");
        auto firstDrop = SmallDrops(player).front();
        Require(!partner.canSeeOrDetect(firstDrop) && !firstDrop->CanCollideWith(&partner),
            "One player's drum is visible or solid to another player");
        OpenDrum(partner, *firstDrop);
        Require(partner.GetLootGUID() != firstDrop->GetGUID(), "A participant opened another player's private drum");
        Walk(partner, second.GetPosition());
        KillDrumtaker(player, second, false);
        Advance(partner, 200);
        auto const partnerDrops = SmallDrops(partner);
        Require(SmallDrops(player).size() == 2 && partnerDrops.size() == 2,
            "The second native summon replaced an unlooted drum");
        LootDrum(partner, *partnerDrops.front(), SmallItem);
        ObjectGuid const pending = partnerDrops.back()->GetGUID();
        if (race == RACE_HUMAN)
        {
            WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            remove.Entry = partner.FindQuestSlot(QuestId);
            partner.GetSession()->HandleQuestLogRemoveQuest(remove);
        }
        else
        {
            OpenDrum(partner, *partnerDrops.back());
            Require(partner.GetLootGUID() == pending, "The unlooted drum did not enter its active state");
            partnerDrops.back()->Update(180000);
        }
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetGameObject(pending), "An abandoned or expired drum remained on the map");
    }

    auto drops = SmallDrops(player);
    uint16 const filled = FillBackpack(player);
    Require(filled, "The full backpack did not contain a removable item");
    LootDrum(player, *drops.front(), SmallItem, false);
    Require(drops.front()->isSpawned() && drops.front()->getLootState() == GO_ACTIVATED, "A failed store depleted the small drum");
    player.DestroyItem(uint8(filled >> 8), uint8(filled & 0xFF), true);
    LootDrum(player, *drops.front(), SmallItem);
    LootDrum(player, *drops.back(), SmallItem);
    player.DestroyItemCount(25, player.GetItemCount(25, false), true);

    for (uint64 offset : {2, 3})
    {
        auto& next = FindActor(map, Drumtaker, FirstDrumtaker + offset);
        KillDrumtaker(player, next, false);
        auto nearby = SmallDrops(player);
        auto drop = std::find_if(nearby.begin(), nearby.end(), [&](GameObject const* drum)
        {
            return drum->getLootState() < GO_ACTIVATED && drum->GetExactDist(&next) < 8.f;
        });
        Require(drop != nearby.end(), "The later death did not publish a drum near its corpse");
        LootDrum(player, **drop, SmallItem);
    }
    auto const before = SmallDrops(player).size();
    KillDrumtaker(player, FindActor(map, Drumtaker, FirstDrumtaker + 4), false);
    Require(player.GetItemCount(SmallItem, false) == 4 && SmallDrops(player).size() <= before,
        "A kill after four small drums granted another source");

    for (auto const [entry, item] : {std::pair{250903u, 138199u}, std::pair{250904u, 138198u}})
    {
        auto sites = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u AND map=1220 ORDER BY guid LIMIT 4", entry);
        Require(sites && sites->GetRowCount() == 4, "Missing the original placed drums");
        do
        {
            uint64 const guid = sites->Fetch()[0].GetUInt64();
            auto spawn = sObjectMgr->GetGOData(guid);
            Require(spawn, "Missing a drum spawn");
            map.LoadGrid(spawn->posX, spawn->posY);
            auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Highmountain, entry, guid));
            Require(object, "The original placed drum did not load");
            LootDrum(player, *object, item);
        } while (sites->NextRow());
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The three four-item objectives did not complete the quest");
    Walk(player, torv.GetPosition());
    Reward(player, torv, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(SmallItem), "Torv did not reward the genuine collection");
    std::cout << "PASS faction " << unsigned(race) << " Torv admission, group and pet deaths, private source, full-bag retry and all twelve items through reward\n";
}

void CheckDrums()
{
    LoadDrums();
    auto spell = sSpellMgr->GetSpellInfo(214759);
    Require(spell && spell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_OBJECT_WITH_PERSONAL_VISIBILITY &&
        spell->GetEffect(EFFECT_0)->MiscValue == SmallDrum && spell->GetDuration() == 180000,
        "Missing the 26972 small-drum summon effect");
    if (std::getenv("CEREMONIAL_DRUMS_BASELINE"))
        CheckOriginalDrums();
    else
        for (auto race : {RACE_HUMAN, RACE_ORC})
            CheckRestoredDrums(race);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDrums, false); }

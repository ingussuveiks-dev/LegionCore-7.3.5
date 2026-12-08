#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AshranCorpseLoot.h"
#include "AshranMgr.hpp"
#include "Corpse.h"
#include "LootPackets.h"

namespace
{
Position const TestPoint{ 4440.0f, -4230.0f, 27.0f, 0.0f };
constexpr uint32 Fragment = CURRENCY_TYPE_ARTIFACT_FRAGMENT;

struct RacialObjective
{
    uint8 Race;
    uint32 Quest;
    uint32 Item;
};

constexpr std::array<RacialObjective, 14> RacialObjectives{{
    { RACE_UNDEAD_PLAYER, 35927, 112015 }, { RACE_BLOODELF, 35937, 112128 }, { RACE_GOBLIN, 35938, 112125 },
    { RACE_TAUREN, 35939, 112123 }, { RACE_ORC, 35940, 112122 }, { RACE_TROLL, 35941, 112120 },
    { RACE_PANDAREN_HORDE, 35942, 112113 }, { RACE_NIGHTELF, 36033, 112124 }, { RACE_DWARF, 36034, 112126 },
    { RACE_PANDAREN_ALLIANCE, 36038, 112113 }, { RACE_GNOME, 36040, 112127 }, { RACE_DRAENEI, 36041, 112121 },
    { RACE_HUMAN, 36042, 112131 }, { RACE_WORGEN, 36884, 112119 }
}};

void TakeLoot(LootPlayer& player, ObjectGuid source, uint32 lootListId)
{
    WorldPackets::Loot::AutoStoreLootItem request{ WorldPacket(CMSG_LOOT_ITEM) };
    request.Loot.emplace_back();
    request.Loot.back().Object = source;
    request.Loot.back().LootListID = lootListId;
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
}

bool CheckNativeView(LootPlayer& looter, LootPlayer& other, LootPlayer& victim, Map& map, uint32 item)
{
    uint32 const startFragments = looter.GetCurrency(Fragment);
    auto* body = new Corpse(CORPSE_RESURRECTABLE_PVP);
    uint32 const low = 3592700 + victim.getRace();
    Require(body->Create(low, &victim), "The native PvP body did not initialize");
    sObjectAccessor->AddCorpse(body);
    Require(map.AddToMap(body), "The native PvP body did not enter Ashran");
    Require(ObjectAccessor::GetCorpse(looter, body->GetGUID()) == body, "The native corpse accessor did not register the PvP body");

    victim.RemovedInsignia(&other);
    Require(sObjectAccessor->GetCorpseForPlayerGUID(victim.GetGUID()) == body,
        "A same-faction player removed the insignia");
    Position distantPosition = TestPoint;
    distantPosition.m_positionX += 50.0f;
    looter.Relocate(distantPosition);
    victim.RemovedInsignia(&looter);
    Require(sObjectAccessor->GetCorpseForPlayerGUID(victim.GetGUID()) == body,
        "An out-of-range player removed the insignia");
    looter.Relocate(TestPoint);
    Require(victim.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE) && looter.IsWithinDistInMap(&victim, LOOT_DISTANCE),
        "The original hostile death is not eligible for Remove Insignia");
    victim.RemovedInsignia(&looter);

    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Corpse>(map.GetId(), 0, low);
    auto* bones = ObjectAccessor::GetCorpse(looter, guid);
    auto* loot = looter.GetPersonalLoot(guid);
    if (!bones || !loot || !loot->isOpen || loot->GetGUID().IsEmpty())
        std::cout << "DATA remove insignia remaining body=" << bool(sObjectAccessor->GetCorpseForPlayerGUID(victim.GetGUID()))
            << " bones=" << bool(bones) << " loot=" << bool(loot) << " grid=" << map.IsGridLoaded(TestPoint.GetPositionX(), TestPoint.GetPositionY())
            << " current loot=" << looter.GetLootGUID().GetCounter() << '\n';
    Require(bones && bones->GetType() == CORPSE_BONES && loot && loot->isOpen &&
        loot->GetLootOwner() == &looter && !loot->GetGUID().IsEmpty(), "Native Remove Insignia did not publish owned loot");
    auto token = std::find_if(loot->items.begin(), loot->items.end(), [item](LootItem const& entry) { return entry.item.ItemID == item; });
    if (token == loot->items.end())
    {
        looter.GetSession()->DoLootRelease(guid);
        looter.RemoveLoot(guid);
        map.RemoveFromMap(bones, true);
        return false;
    }
    Require(token->count == 1, "The original racial token quantity changed");

    uint32 const tokenSlot = std::distance(loot->items.begin(), token) + 1;
    other.SendLoot(guid, LOOT_INSIGNIA);
    TakeLoot(other, loot->GetGUID(), tokenSlot);
    Require(!other.GetPersonalLoot(guid) && !other.HasItemCount(item, 1), "A different player took owned corpse loot");
    looter.Relocate(distantPosition);
    TakeLoot(looter, loot->GetGUID(), tokenSlot);
    Require(!looter.HasItemCount(item, 1), "The corpse token was taken outside loot range");
    looter.Relocate(TestPoint);

    uint32 const originalLootCount = loot->items.size();
    looter.GetSession()->DoLootRelease(guid);
    looter.SendLoot(guid, LOOT_INSIGNIA);
    Require(looter.GetPersonalLoot(guid) == loot && loot->items.size() == originalLootCount,
        "Closing and reopening regenerated the corpse loot");
    TakeLoot(looter, guid, tokenSlot);
    TakeLoot(looter, loot->GetGUID(), tokenSlot);
    Require(looter.GetItemCount(item) == 1, "The original loot packet could not store exactly one racial token");

    auto fragment = std::find_if(loot->items.begin(), loot->items.end(), [](LootItem const& entry) { return entry.item.CurrencyID == Fragment; });
    Require(fragment != loot->items.end() && fragment->count == 5, "The existing Artifact Fragment share changed");
    TakeLoot(looter, loot->GetGUID(), std::distance(loot->items.begin(), fragment) + 1);
    Require(looter.GetCurrency(Fragment) == startFragments + 5,
        "The original loot packet did not store the existing Artifact Fragment share once");
    looter.GetSession()->DoLootRelease(guid);
    looter.SendLoot(guid, LOOT_INSIGNIA);
    Require(!looter.GetPersonalLoot(guid), "An already looted body regenerated after release");
    map.RemoveFromMap(bones, true);
    return true;
}

void CheckFaction(OutdoorPvPAshran& ashran, Map& map, uint8 looterRace, RacialObjective const& objective, uint32 index)
{
    LootPlayer looter(KeepSession(map, "Ashran receiver"), map, 3592700 + index * 3, TestPoint);
    LootPlayer victim(KeepSession(map, "Ashran opponent"), map, 3592701 + index * 3, TestPoint);
    LootPlayer other(KeepSession(map, "Ashran opponent ally"), map, 3592702 + index * 3, TestPoint);
    PrepareVisitor(looter, looterRace);
    PrepareVisitor(victim, objective.Race);
    PrepareVisitor(other, objective.Race);
    map.LoadGrid(TestPoint.GetPositionX(), TestPoint.GetPositionY());
    looter.SetLevel(110);
    victim.SetLevel(110);
    other.SetLevel(110);

    auto const* quest = sQuestDataStore->GetQuestTemplate(objective.Quest);
    Require(quest && looter.CanTakeQuest(quest, false), "The original racial token turn-in could not be accepted");
    looter.AddQuestAndCheckCompletion(quest, nullptr);
    victim.setDeathState(DEAD);

    // Sample the real death callback. Once a drop is observed, keep sampling the
    // same callback for the actual corpse request on a fresh death.
    bool sawEmpty = false;
    bool sawToken = false;
    for (uint32 attempt = 0; attempt < 1200 && (!sawEmpty || !sawToken); ++attempt)
    {
        ashran.HandlePlayerResurrects(&victim, AshranZoneID);
        ashran.HandlePlayerKilled(&victim);
        Loot loot;
        loot.SetLootOwner(&looter);
        loot.isClear = false;
        ashran.FillCustomPvPLoots(&looter, loot, victim.GetGUID());
        sawEmpty |= loot.items.empty();
        sawToken |= std::any_of(loot.items.begin(), loot.items.end(), [&](LootItem const& entry) { return entry.item.ItemID == objective.Item; });
    }
    if (sConfigMgr->GetBoolDefault("AshranRacialLoot.Baseline", false))
    {
        Require(sawEmpty && !sawToken, "The original missing token drop did not reproduce");
        std::cout << "BASELINE missing original racial drop " << objective.Quest << '\n';
        return;
    }
    Require(sawEmpty && sawToken, "The racial token should be rare and available without fragments");

    // Repeat actual corpse creation and looting until a native rare drop appears.
    bool checked = false;
    for (uint32 attempt = 0; attempt < 1200 && !checked; ++attempt)
    {
        ashran.HandlePlayerResurrects(&victim, AshranZoneID);
        victim.SetCurrency(Fragment, 11, false);
        ashran.HandlePlayerKilled(&victim);
        ashran.HandlePlayerKilled(&victim);
        Require(victim.GetCurrency(Fragment) == 6, "A repeated death callback changed the original half-share");
        checked = CheckNativeView(looter, other, victim, map, objective.Item);
    }
    Require(checked && looter.GetQuestStatus(objective.Quest) == QUEST_STATUS_COMPLETE && looter.CanRewardQuest(quest, false),
        "A genuinely looted token did not complete its native turn-in");
    std::cout << "PASS original Ashran death, loot packet and racial quest " << objective.Quest << '\n';
}

void CheckAshranRacialLoot()
{
    LoadBarrensQuests(
#include "NativeAshranRacialQuests.inc"
        , RacialObjectives.size());
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    for (auto const& objective : RacialObjectives)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(objective.Quest);
        Require(AshranCorpseLoot::TokenForRace(objective.Race) == objective.Item && quest &&
            quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].Type == QUEST_OBJECTIVE_ITEM &&
            uint32(quest->GetObjectives()[0].ObjectID) == objective.Item && quest->GetObjectives()[0].Amount == 1,
            "The original race, quest or token catalogue changed");
    }
    Require(!AshranCorpseLoot::TokenForRace(RACE_PANDAREN_NEUTRAL), "Neutral Pandaren received a faction token");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{AshranCorpseLoot::MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{AshranCorpseLoot::MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Corpse, 3592800);
    auto const instance = std::make_unique<Map>(AshranCorpseLoot::MapId, 300, 35927, DIFFICULTY_PVEVP_SCENARIO);
    OutdoorPvPAshran ashran;
    ashran.SetMap(instance.get());
    std::set<OutdoorPvP*> controllers{ &ashran };
    instance->OutdoorPvPList = &controllers;
    CheckFaction(ashran, *instance, RACE_HUMAN, RacialObjectives[0], 1);
    CheckFaction(ashran, *instance, RACE_ORC, RacialObjectives[10], 2);
    instance->OutdoorPvPList = nullptr;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAshranRacialLoot, false); }

#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

struct NativeRidingMailId { using Type = uint32 ObjectMgr::*; friend Type Access(NativeRidingMailId); };
template struct FixtureAccess<NativeRidingMailId, &ObjectMgr::_mailId>;

namespace
{
struct RidingRoute
{
    uint8 Race;
    uint32 Quest;
    uint32 Spell;
    uint32 Trainer;
    uint64 Spawn;
    uint32 MapId;
};

constexpr RidingRoute Routes[] = {
    {RACE_HUMAN, 32618, 139479, 4732, 101759, 0},
    {RACE_ORC, 32669, 139481, 4752, 265014, 1},
    {RACE_DWARF, 32662, 139474, 4772, 82976, 0},
    {RACE_NIGHTELF, 32664, 139480, 4753, 78320, 1},
    {RACE_UNDEAD_PLAYER, 32672, 139484, 4773, 135430, 0},
    {RACE_TAUREN, 32670, 139482, 3690, 93457, 1},
    {RACE_GNOME, 32663, 139475, 7954, 83439, 0},
    {RACE_TROLL, 32671, 139483, 7953, 80382, 1},
    {RACE_GOBLIN, 32673, 139476, 48513, 14208087, 1},
    {RACE_BLOODELF, 32668, 139472, 16280, 10867, 530},
    {RACE_DRAENEI, 32661, 139473, 20914, 27270, 530},
    {RACE_PANDAREN_ALLIANCE, 32665, 139471, 70296, 265830, 0},
    {RACE_PANDAREN_HORDE, 32667, 139478, 70301, 264901, 1},
};

void LoadRidingRoutes()
{
    auto collision = CharacterDatabase.Query("SELECT COUNT(*) FROM mail WHERE id BETWEEN 860210000 AND 860210020 OR receiver BETWEEN 361440 AND 361455");
    Require(collision && collision->Fetch()[0].GetUInt64() == 0, "Riding route probe requires an unused private character and mail range");
    sObjectMgr->*Access(NativeRidingMailId{}) = 860210000;
    std::string const quests = "(14087,32618,32661,32662,32663,32664,32665,32667,32668,32669,32670,32671,32672,32673,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(101759,265014,82976,78320,135430,93457,83439,80382,14208087,10867,27270,265830,264901)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry BETWEEN 139471 AND 139486) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(32618,32661,32662,32663,32664,32665,32667,32668,32669,32670,32671,32672,32673))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=2940");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mail_level_reward SELECT * FROM legion_world.mail_level_reward WHERE level=20");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mail_loot_template SELECT * FROM legion_world.mail_loot_template WHERE Entry BETWEEN 224 AND 233");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 19);
    LoadMulgoreActors();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14209000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}, {1, {}}, {530, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}, {1, {}}, {530, {}}});
    sObjectMgr->LoadMailLevelRewards();
    LootIdSet mailLoot;
    LootTemplates_Mail.LoadAndCollectLootIds(mailLoot);
    Require(mailLoot.size() == 9, "The existing legacy mail attachments must remain visible to the probe");
}

void CheckRoute(RidingRoute const& route, uint64 guid, bool fixed, bool alreadyTrained = false)
{
    auto const* realSpell = sSpellMgr->GetSpellInfo(route.Spell);
    Require(realSpell && realSpell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_QUEST_START
        && realSpell->GetEffect(EFFECT_0)->MiscValue == int32(route.Quest), "The matching 7.3.5 launch spell must start its racial quest");
    Map map(route.MapId, 320, 0, DIFFICULTY_NONE);
    auto* trainer = Spawn(map, route.Trainer, route.Spawn);
    LootPlayer player(KeepSession(map, "Learn To Ride route"), map, guid, trainer->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(18);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *trainer);
    if (alreadyTrained)
        player.SetSkill(SKILL_RIDING, 1, 75, 75);

    player.GiveLevel(19);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The riding quest must wait until level 20");
    player.GiveLevel(20);
    Advance(player, 200);
    for (auto const& other : Routes)
        if (other.Race != route.Race)
            Require(player.GetQuestStatus(other.Quest) == QUEST_STATUS_NONE, "The level change must only select the character's race");

    if (alreadyTrained)
    {
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "An already trained rider needs no introduction");
        return;
    }

    Require((player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE) == fixed, "Check whether the real level change uses the racial quest-start spell");
    if (!fixed)
    {
        Require(player.CastSpell(&player, route.Spell, true) == SPELL_CAST_OK, "The existing racial launch spell must be castable");
        Advance(player, 200);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The direct matching launch spell must prove the native admission path");
    }

    VisitMulgore(player, *trainer);
    Reward(player, *trainer, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The original racial trainer must reward the riding introduction");
    std::cout << (fixed ? "PASS native level and trainer reward " : "EXPECTED COUNTERFACTUAL missing level trigger before direct native spell ") << route.Quest << std::endl;
}

void CheckFullLog()
{
    auto const& route = Routes[0];
    Map map(route.MapId, 320, 0, DIFFICULTY_NONE);
    auto* trainer = Spawn(map, route.Trainer, route.Spawn);
    LootPlayer player(KeepSession(map, "Learn To Ride full quest log"), map, 361454, trainer->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(19);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *trainer);
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        player.SetQuestSlot(slot, 46089);

    player.GiveLevel(20);
    Advance(player, 200);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && player.GetPopupQuestId() == route.Quest,
        "A full quest log must preserve the native self-offer without adding a quest");
    player.SetQuestSlot(0, 0);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = player.GetGUID();
    accept.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The original self-offer must admit the quest after a slot opens");
    Reward(player, *trainer, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The recovered quest must still reward at its rightful trainer");
    std::cout << "PASS full quest log retains the real native self-offer" << std::endl;
}

void CheckEarlierRidingQuest()
{
    auto const& route = Routes[5];
    Map map(route.MapId, 320, 0, DIFFICULTY_NONE);
    auto* trainer = Spawn(map, route.Trainer, route.Spawn);
    LootPlayer player(KeepSession(map, "Earlier Mulgore pamphlet"), map, 361455, trainer->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(19);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *trainer);

    // This carried pamphlet models an earlier delivery, independent of the new level trigger.
    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, 46884, 1) == EQUIP_ERR_OK, "The saved pamphlet needs a bag slot");
    auto* item = player.StoreNewItem(destinations, 46884, true);
    Require(item, "The saved pamphlet must exist in the fixture");
    auto const original = item->GetGUID();

    player.GiveLevel(20);
    Advance(player, 200);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && player.GetItemByGuid(original) == item,
        "The earlier carried pamphlet must retain its route without a duplicate introduction");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = original;
    accept.QuestID = 14087;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(14087) == QUEST_STATUS_COMPLETE && player.GetItemByGuid(original) == item,
        "The original pamphlet must still start its own quest");
    Reward(player, *trainer, 14087);
    Require(player.GetQuestRewardStatus(14087) && !player.GetItemCount(46884), "The original trainer must still reward the earlier pamphlet");
    std::cout << "PASS earlier carried riding pamphlet retains its own acceptance and reward" << std::endl;
}

void CheckLearnToRide()
{
    LoadRidingRoutes();
    bool const fixed = std::getenv("LEGION_NATIVE_LEARN_TO_RIDE_FIXED") != nullptr;
    uint64 guid = 361440;
    for (auto const& route : Routes)
        CheckRoute(route, guid++, fixed);
    CheckRoute(Routes[0], guid, fixed, true);
    if (fixed)
    {
        CheckFullLog();
        CheckEarlierRidingQuest();
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLearnToRide, false); }

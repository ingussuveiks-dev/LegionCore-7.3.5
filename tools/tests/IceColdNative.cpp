#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_azshara();

namespace
{
constexpr uint32 IceCold = 14261;
constexpr uint32 Drake = 36640;
constexpr uint32 Cryomatic = 49596;
constexpr uint32 Lens = 69230;
constexpr uint32 Frozen = 69202;
constexpr uint32 Stun = 163091;
constexpr std::array<uint32, 4> Spawns{99500, 99504, 99511, 99512};

struct PlacedDrake : Creature
{
    PlacedDrake(Map& map, uint32 guid) : Creature(false)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "Missing actual Sable Drake placement");
        map.LoadGrid(spawn->posX, spawn->posY);
        Require(LoadCreatureFromDB(guid, &map, true) && IsInWorld() && AI(), "Could not load the actual Sable Drake");
    }

    ~PlacedDrake()
    {
        CombatStop(true);
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

struct IceColdGroup : Group
{
    ~IceColdGroup() { sGroupMgr->RemoveGroup(this); }
};

Quest const* LoadIceCold()
{
    auto row = WorldDatabase.Query(
#include "NativeIceCold.inc"
    );
    Require(row && row->GetRowCount() == 1, "Missing original Ice Cold quest");
    auto* quest = new Quest(row->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[IceCold] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(IceCold, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14261");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Drake &&
        objective->Fetch()[5].GetUInt32() == 8, "The original eight-drake objective changed");
    quest->LoadQuestObjective(objective->Fetch());
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=14261");
    Require(addon && quest->SourceItemId == Cryomatic, "Expected the quest's native Cryomatic item");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto& lootTable = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = lootTable;
    lootTable += " WHERE Entry=36640";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootTable = original;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(99500,99504,99511,99512)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=36640");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry IN(69230,69202)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=69230");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    return quest;
}

void MoveNear(LootPlayer& player, Creature& drake)
{
    Position const pos = drake.GetNearPosition(3.0f, 0.0f);
    drake.GetMap()->PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    player.SetOrientation(player.GetAngle(&drake));
}

void Shoot(LootPlayer& player, Creature& drake)
{
    auto const* info = sSpellMgr->GetSpellInfo(Lens);
    for (uint32 elapsed = 0; elapsed < 5000 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(info) || player.HasSpellCooldown(Lens)); elapsed += 50)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    auto* item = player.GetItemByEntry(Cryomatic);
    Require(item, "Expected the actual carried Cryomatic");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Lens;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = drake.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 300);
}

uint32 Credit(Player& player) { return player.GetQuestObjectiveData(IceCold, Drake); }

void CheckIceCold(Quest const* quest)
{
    for (uint32 guid : Spawns)
        if (auto spawn = sObjectMgr->GetCreatureData(guid))
            sObjectMgr->RemoveCreatureFromGrid(guid, spawn);

    Map map(1, 300, 0, DIFFICULTY_NONE);
    IceColdGroup party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(14261, 0);
    sGroupMgr->AddGroup(&party);
    PlacedDrake first(map, Spawns[0]), earlier(map, Spawns[1]), tapped(map, Spawns[2]), retry(map, Spawns[3]);
    auto session = [] { return new WorldSession(0, "Ice Cold native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = first.GetNearPosition(3.0f, 0.0f);
    LootPlayer owner(session(), map, 1426101, start), member(session(), map, 1426102, start),
        outsider(session(), map, 1426103, start), distant(session(), map, 1426104, start);
    for (auto* player : {&owner, &member, &outsider, &distant})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_GOBLIN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
        player->setFactionForRace(RACE_GOBLIN);
        player->InitDisplayIds();
        player->SetLevel(15);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, 30000);
        player->UpdateZone(16, 4814);
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
        MoveNear(*player, first);
    }
    for (auto* p : {&owner, &member, &distant})
    {
        Group::MemberSlot slot;
        slot.Guid = p->GetGUID();
        slot.Class = p->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        p->SetGroup(&party, 0);
    }
    map.PlayerRelocation(&distant, first.GetPositionX() + 120.0f, first.GetPositionY(), first.GetPositionZ(), 0.0f);

    ItemPosCountVec dest;
    Require(outsider.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, Cryomatic, 1) == EQUIP_ERR_OK &&
        outsider.StoreNewItem(dest, Cryomatic, true), "Could not seed the retained item for a negative test");
    Shoot(outsider, first);
    Require(!first.HasAura(Lens) && !first.HasAura(Stun), "An inactive Cryomatic froze a drake");
    outsider.DestroyItemCount(Cryomatic, 1, true);
    for (auto* player : {&owner, &member, &outsider, &distant})
        player->AddQuestAndCheckCompletion(quest, nullptr);
    Require(owner.CastSpell(&first, Lens, true) != SPELL_CAST_OK, "A cast without the quest item bypassed the item gate");

    Shoot(owner, first);
    Require(first.HasAura(Lens, owner.GetGUID()) && first.HasAura(Frozen) && first.HasAura(Stun) && !Credit(owner),
        "Native item application did not start the freeze without credit");
    first.AI()->UpdateAI(5000);
    Require(first.IsAlive(), "The drake died before the delayed endpoint");
    Shoot(outsider, first);
    Require(!first.HasAura(Lens, outsider.GetGUID()), "A second cast replaced the freeze owner");
    first.AI()->UpdateAI(2000);
    if (first.IsAlive() || Credit(owner) != 1 || Credit(member) != 1 || Credit(outsider))
        std::cerr << "Deadline diagnostics: alive=" << first.IsAlive() << " credits=" << Credit(owner) << '/'
                  << Credit(member) << '/' << Credit(outsider) << " distance=" << owner.GetDistance(&first)
                  << " in range=" << owner.IsAtGroupRewardDistance(&first) << " aura=" << first.HasAura(Stun)
                  << " damage=" << first.IsDamageEnoughForLootingAndReward() << '\n';
    Require(!first.IsAlive() && Credit(owner) == 1 && Credit(member) == 1 && !Credit(outsider),
        "Delayed death did not grant exactly one first-player/group credit");
    Require(!Credit(distant), "A group member out of range of the dead drake received credit");
    Tick(owner, 3500);

    MoveNear(owner, earlier);
    MoveNear(outsider, earlier);
    Shoot(owner, earlier);
    Require(earlier.HasAura(Stun), "The second drake did not enter the pending freeze");
    auto* guardian = outsider.SummonCreature(113, outsider.GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 15000);
    Require(guardian, "Could not publish the guardian for early death");
    guardian->SetOwnerGUID(outsider.GetGUID());
    guardian->SetCreatorGUID(outsider.GetGUID());
    guardian->setFaction(outsider.getFaction());
    earlier.SetLootRecipient(&outsider);
    earlier.LowerPlayerDamageReq(earlier.GetMaxHealth());
    guardian->Kill(&earlier, false);
    earlier.AI()->UpdateAI(7500);
    Tick(outsider, 200);
    Require(!earlier.IsAlive() && Credit(outsider) == 1 && Credit(owner) == 1 && Credit(member) == 1,
        "Early guardian death lost normal credit or left a second timer credit");
    guardian->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    Tick(owner, 3500);

    MoveNear(owner, tapped);
    MoveNear(outsider, tapped);
    tapped.SetLootRecipient(&outsider);
    tapped.LowerPlayerDamageReq(1);
    Shoot(owner, tapped);
    Require(tapped.HasAura(Stun), "Existing tap test did not enter the real freeze");
    tapped.AI()->UpdateAI(7000);
    Tick(outsider, 200);
    Require(!tapped.IsAlive() && Credit(outsider) == 2 && Credit(owner) == 1,
        "Delayed death ignored the native tap or issued two unrelated credits");
    Tick(owner, 3500);

    MoveNear(owner, retry);
    MoveNear(outsider, retry);
    Shoot(owner, retry);
    Require(retry.HasAura(Stun), "Abandon test did not enter the real freeze");
    owner.RemoveActiveQuest(IceCold);
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    retry.AI()->UpdateAI(7000);
    Require(retry.IsAlive() && !retry.HasAura(Stun) && !Credit(owner), "Old acceptance killed or credited after the quest was retaken");
    Shoot(outsider, retry);
    Require(retry.HasAura(Stun), "Cleared target could not accept a fresh freeze");
    retry.AI()->UpdateAI(7000);
    Require(!retry.IsAlive() && Credit(outsider) == 3 && !Credit(owner), "Fresh freeze did not acknowledge its own owner");
    owner.SetGroup(nullptr);
    member.SetGroup(nullptr);
    distant.SetGroup(nullptr);
    std::cout << "PASS actual item, first owner and eligible group, early guardian kill, native tap, abandon and fresh retry\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_azshara();
        sScriptMgr->SwapScriptContext(true);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.0f);
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        CheckIceCold(LoadIceCold());
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

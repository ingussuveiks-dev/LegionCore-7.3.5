#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

#include "Spell.h"
#include "SpellAuraEffects.h"

void AddSC_lost_isles_snapflash();

namespace
{
constexpr uint32 PhotoQuest = 14031, HelpWanted = 14248, Snapflash = 49887, Activate = 68280;
constexpr uint32 Capture = 68281, BindSight = 70641, Screen = 70649;
constexpr uint32 OrcsCanWrite = 14233, EnemyOfMyEnemy = 14234, FieldJournal = 49090;

struct PhotoSite
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Detect;
};

constexpr std::array<PhotoSite, 4> Sites{{
    {37872, 240124, 70661}, {37895, 240123, 70678}, {37896, 240126, 70680}, {37897, 240125, 70681}
}};

void LoadSnapflash(bool baseline)
{
    std::string const quests = "(14014,14021,14031,14233,14234,14235,14237,14239,14245,14248,14474,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template_addon", "creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + (std::string_view(name).starts_with("quest_") ? "ID" : "quest") + " IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(189984,190054,190057,240123,240124,240125,240126,240127)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(37872,37895,37896,37897)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=195201 AND map=648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195201");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14014,14021,14031,14233,14234,14248)) OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(68280,70641)) OR (SourceTypeOrReferenceId=17 AND SourceEntry IN(70661,70678,70680,70681))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE area=4720 AND ((spell=67851 AND quest_start=14014) OR quest_start=14031)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68279,68280,68281,68296,70661,70678,70680,70681)");
    for (auto const* name : {"spell_area", "conditions", "spell_script_names"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Snapflash fixtures must use isolated data");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE spell=67851 AND quest_start=14014 AND quest_end=14237 AND quest_end_status=74");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        char const* migration = std::getenv("LEGION_LOST_ISLES_SNAPFLASH_MIGRATION");
        Require(migration, "The isolated native route needs the staged migration");
        std::ifstream input(migration);
        Require(bool(input), "The staged migration must be readable");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                statements.push_back(std::move(statement));
        for (unsigned pass = 0; pass < 2; ++pass)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    auto rows = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM spell_script_names WHERE spell_id IN(68280,68281)),"
        "(SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry IN(70661,70678,70680,70681))");
    Require(rows && rows->Fetch()[0].GetUInt64() == (baseline ? 0 : 2) && rows->Fetch()[1].GetUInt64() == (baseline ? 0 : 4),
        "The migration must retain one set of bindings and visibility filters when replayed");

    LoadMulgoreQuestTemplates(quests, 13);
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_lost_isles_snapflash();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

Creature& FindCamera(Map& map, PhotoSite const& site)
{
    return *Spawn(map, site.Entry, site.Spawn);
}

void UseSnapflash(LootPlayer& player)
{
    Item* item = player.GetItemByEntry(Snapflash);
    Require(item, "The provided camera must be in carried inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Activate;
    use.Cast.Target.Flags = TARGET_FLAG_NONE;
    player.GetSession()->HandleUseItemOpcode(use);
}

void AdvancePhoto(LootPlayer& player, Creature& camera, uint32 duration)
{
    for (uint32 step = 0; step < duration; step += 10)
    {
        player.Unit::Update(10);
        camera.Unit::Update(10);
    }
}

void WaitForCameraCooldown(LootPlayer& player, Creature& camera)
{
    auto const* use = sSpellMgr->GetSpellInfo(Activate);
    for (unsigned pulse = 0; pulse < 160 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(use) || player.HasSpellCooldown(Activate)); ++pulse)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        AdvancePhoto(player, camera, 50);
    }
    Require(!player.GetGlobalCooldownMgr().HasGlobalCooldown(use) && !player.HasSpellCooldown(Activate), "The actual camera cooldown must expire");
}

void StartPhoto(LootPlayer& player, Creature& camera)
{
    WaitForCameraCooldown(player, camera);
    UseSnapflash(player);
    AdvancePhoto(player, camera, 50);
    if (player.GetViewpoint() != &camera || !player.HasAura(Screen) || !camera.HasAura(BindSight, player.GetGUID()) ||
        !camera.HasAura(Capture, player.GetGUID()) || !player.FindCurrentSpellBySpellId(Capture))
        std::cout << "POINT camera start: camera=" << camera.GetEntry() << " phase=" << player.InSamePhase(&camera)
            << " distance=" << player.GetExactDist(&camera) << " los=" << player.IsWithinLOSInMap(&camera)
            << " binding=" << camera.HasAura(BindSight, player.GetGUID()) << " capture=" << camera.HasAura(Capture, player.GetGUID())
            << " activeView=" << (player.GetViewpoint() == &camera) << " playerCapture=" << player.HasAura(Capture, player.GetGUID())
            << " current=" << (player.FindCurrentSpellBySpellId(Capture) != nullptr)
            << " screen=" << player.HasAura(Screen) << std::endl;
    Require(player.GetViewpoint() == &camera && player.HasAura(Screen) && camera.HasAura(BindSight, player.GetGUID()) &&
        camera.HasAura(Capture, player.GetGUID()) && player.FindCurrentSpellBySpellId(Capture), "Native item use must start its actual camera view and channel");
    Require(!player.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()), "Initial view must not give photo credit");
}

void CheckSnapflash()
{
    bool const baseline = std::getenv("LEGION_LOST_ISLES_SNAPFLASH_BASELINE") != nullptr;
    LoadSnapflash(baseline);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 35650, 189984);
    auto& dampwick = *Spawn(map, 35769, 190054);
    LootPlayer player(KeepSession(map, "Lost Isles Snapflash"), map, 361410, sassy.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(6);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, sassy);
    player.SetRewardedQuest(GetOurStuffBack);
    player.SetQuestUpdate(GetOurStuffBack);
    Accept(player, sassy, HelpWanted);
    Require(player.IsActiveQuest(HelpWanted), "Sassy must offer Help Wanted after Tools");
    VisitMulgore(player, dampwick);
    Require(player.InSamePhase(&dampwick), "The actual cavern phase must contain Dampwick");
    Accept(player, dampwick, PhotoQuest);
    Require(!player.IsActiveQuest(PhotoQuest), "Photo quest must wait for the real Help Wanted handoff");
    Reward(player, dampwick, HelpWanted);
    Require(player.GetQuestRewardStatus(HelpWanted), "Dampwick must reward Help Wanted");
    Accept(player, dampwick, PhotoQuest);
    Require(player.GetQuestStatus(PhotoQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Snapflash, 1), "Dampwick must provide KTC Snapflash on acceptance");
    auto& camera = FindCamera(map, Sites.front());
    VisitMulgore(player, camera);
    Require(player.HasAura(Sites.front().Detect) && player.canSeeOrDetect(&camera), "Original personal camera marker must be visible to quest owner");
    auto const* use = sSpellMgr->GetSpellInfo(Activate);
    auto const* shot = sSpellMgr->GetSpellInfo(Capture);
    auto const radius = use->Effects[EFFECT_0]->CalcRadius(&player);
    std::cout << "POINT radius=" << radius << " start=" << use->CalcCastTime() << " shot=" << shot->GetDuration()
        << " channel=" << shot->IsChanneled() << " amplitude=" << shot->Effects[EFFECT_0]->ApplyAuraPeriod << " distance=" << camera.GetExactDist(&player)
        << " lineOfSight=" << player.IsWithinLOSInMap(&camera) << std::endl;
    if (baseline)
    {
        UseSnapflash(player);
        AdvancePhoto(player, camera, 5000);
        Require(!player.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()) && !player.GetViewpoint() && !player.HasAura(Screen),
            "With no 68280 server route the original item cast must leave the visible marker and photo credit unchanged");
        std::cout << "EXPECTED COUNTERFACTUAL KTC Snapflash does not start the authored camera sequence" << std::endl;
        return;
    }

    StartPhoto(player, camera);
    AdvancePhoto(player, camera, 1250);
    Require(!player.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()), "The first photo must wait for the real flash tick");
    WorldPackets::Spells::CancelChannelling cancel{WorldPacket(CMSG_CANCEL_CHANNELLING)};
    cancel.ChannelSpell = Capture;
    player.GetSession()->HandleCancelChanneling(cancel);
    AdvancePhoto(player, camera, 3000);
    Require(!player.GetViewpoint() && !player.HasAura(Screen) && !camera.HasAura(Capture, player.GetGUID()) &&
        !camera.HasAura(BindSight, player.GetGUID()) && !player.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()) &&
        player.HasAura(Sites.front().Detect), "Interrupted photo must restore the camera and leave its objective uncredited and retryable");

    StartPhoto(player, camera);
    Move(player, player.GetNearPosition(1.f, 0.f));
    AdvancePhoto(player, camera, 3200);
    Require(!player.GetViewpoint() && !player.HasAura(Screen) && !player.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()),
        "Movement during the exposure must return the view without awarding a photo");
    VisitMulgore(player, camera);
    StartPhoto(player, camera);
    Abandon(player, PhotoQuest);
    AdvancePhoto(player, camera, 150);
    Require(!player.GetViewpoint() && !player.HasAura(Screen) && !player.HasItemCount(Snapflash, 1) &&
        !camera.HasAura(Capture, player.GetGUID()) && !camera.HasAura(BindSight, player.GetGUID()),
        "Abandonment during capture must release the camera and remove the provided item");
    VisitMulgore(player, dampwick);
    Accept(player, dampwick, PhotoQuest);
    Require(player.IsActiveQuest(PhotoQuest) && player.HasItemCount(Snapflash, 1), "Reacceptance must provide a fresh camera");

    LootPlayer other(KeepSession(map, "Second Snapflash user"), map, 361411, dampwick.GetPosition());
    PrepareVisitor(other, RACE_GOBLIN);
    other.SetLevel(6);
    other.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    other.GetSession()->SetServerControlledPlayer();
    other.SetRewardedQuest(GetOurStuffBack);
    other.SetRewardedQuest(HelpWanted);
    other.SetQuestUpdate(GetOurStuffBack);
    VisitMulgore(other, dampwick);
    Accept(other, dampwick, PhotoQuest);
    VisitMulgore(other, camera);
    VisitMulgore(player, camera);
    StartPhoto(player, camera);
    StartPhoto(other, camera);
    player.GetSession()->HandleCancelChanneling(cancel);
    AdvancePhoto(other, camera, 3800);
    Require(other.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()) == 1 && !other.GetViewpoint() &&
        !player.GetQuestObjectiveData(PhotoQuest, camera.GetEntry()) && !player.GetViewpoint() && player.HasAura(Sites.front().Detect),
        "Two photographers must be able to use the same camera while one cancels without affecting the other");

    for (auto const& site : Sites)
    {
        auto& next = FindCamera(map, site);
        VisitMulgore(player, next);
        StartPhoto(player, next);
        AdvancePhoto(player, next, 2400);
        Require(player.GetQuestObjectiveData(PhotoQuest, site.Entry) == 1, "A real channel flash must credit exactly its own camera");
        AdvancePhoto(player, next, 1500);
        Require(!player.GetViewpoint() && !player.HasAura(Screen) && !next.HasAura(BindSight, player.GetGUID()) &&
            !player.HasAura(site.Detect), "A completed exposure must restore the view and hide the captured marker");
        player.SetQuestUpdate(PhotoQuest);
        Require(!player.HasAura(site.Detect), "Area reevaluation must not reveal a photographed marker");
    }
    Require(player.GetQuestStatus(PhotoQuest) == QUEST_STATUS_COMPLETE, "Four different camera receipts must complete the original quest");
    auto& scout = *Spawn(map, 35837, 240127);
    VisitMulgore(player, scout);
    Accept(player, scout, OrcsCanWrite);
    Require(player.GetQuestStatus(OrcsCanWrite) == QUEST_STATUS_COMPLETE && player.GetItemCount(FieldJournal) == 1,
        "The Dead Orc Scout must provide the journal independently of the camera objectives");
    VisitMulgore(player, sassy);
    Reward(player, sassy, PhotoQuest);
    Require(player.GetQuestRewardStatus(PhotoQuest) && !player.HasItemCount(Snapflash, 1) && player.GetItemCount(FieldJournal) == 1,
        "Sassy must reward the photos and remove the provided camera while retaining the separate journal");
    Reward(player, sassy, OrcsCanWrite);
    Require(player.GetQuestRewardStatus(OrcsCanWrite), "Sassy must also reward the separate journal quest");
    Accept(player, sassy, EnemyOfMyEnemy);
    Require(player.GetQuestStatus(EnemyOfMyEnemy) == QUEST_STATUS_COMPLETE && player.GetItemCount(FieldJournal) == 1,
        "Sassy must provide the journal for the next handoff");
    auto& aggra = *Spawn(map, 35875, 190057);
    VisitMulgore(player, aggra);
    Reward(player, aggra, EnemyOfMyEnemy);
    Require(player.GetQuestRewardStatus(EnemyOfMyEnemy) && !player.HasItemCount(FieldJournal, 1), "Aggra must accept the journal");
    std::cout << "PASS Snapflash Help Wanted handoff, item packet, interrupt, movement, abandon and retry, two photographers, four flashes, marker cleanup and both deliveries" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSnapflash, false); }

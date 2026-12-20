#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 RestlessEarth = 14491, SharingLand = 14438, Drums = 49647;
constexpr uint32 DrumSpell = 69453, EarthSpirit = 36845, CalmCredit = 36872;
constexpr uint32 Spirits[] = {94182, 94189, 94190, 94191, 94200, 94204};

void WaitForDrums(LootPlayer& player)
{
    auto const* spell = sSpellMgr->GetSpellInfo(DrumSpell);
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    while ((player.HasSpellCooldown(DrumSpell) || player.GetGlobalCooldownMgr().HasGlobalCooldown(spell))
        && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Advance(player, 50);
    }
    Require(!player.HasSpellCooldown(DrumSpell) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(spell),
        "The original cooldown must expire before moving to the next spirit");
}

void PlayDrums(LootPlayer& player, Creature& target)
{
    auto* item = player.GetItemByEntry(Drums);
    Require(item, "The original Drums must be carried");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = DrumSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 3500);
}

void CheckRestlessEarth()
{
    std::string const quests = "(14438,14491,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(93439,94182,94189,94190,94191,94200,94204)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry=69453) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=14491) OR (SourceTypeOrReferenceId=22 AND SourceEntry=36845)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=2940");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(36845,36872,3684500)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 7);
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();

    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* mull = Spawn(map, 36644, 93439);
    LootPlayer player(KeepSession(map, "Mulgore Restless Earth"), map, 361410, mull->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *mull);
    Accept(player, *mull, RestlessEarth);
    Require(!player.IsActiveQuest(RestlessEarth), "Mull must wait for Sharing the Land");
    player.SetRewardedQuest(SharingLand);
    Accept(player, *mull, RestlessEarth);
    Require(player.IsActiveQuest(RestlessEarth) && player.GetItemCount(Drums) == 1, "Mull must grant one real Drums item");
    PlayDrums(player, *mull);
    Require(!player.GetQuestObjectiveData(RestlessEarth, CalmCredit), "The Drums must reject an unrelated target");

    Abandon(player, RestlessEarth);
    Require(!player.GetItemCount(Drums), "Abandonment must take back the Drums");
    Accept(player, *mull, RestlessEarth);
    uint32 count = 0;
    for (uint32 guid : Spirits)
    {
        WaitForDrums(player);
        auto* spirit = Spawn(map, EarthSpirit, guid);
        VisitMulgore(player, *spirit);
        PlayDrums(player, *spirit);
        Require(player.GetQuestObjectiveData(RestlessEarth, CalmCredit) == ++count, "Each genuine spirit must count as one calm");
        if (count == 1)
        {
            PlayDrums(player, *spirit);
            Require(player.GetQuestObjectiveData(RestlessEarth, CalmCredit) == count, "The same spirit must not grant repeated credit");
        }
        spirit->Update(4000);
        Require(!spirit->IsVisible(), "The calmed spirit must become invisible before the original despawn");
        spirit->Update(5100);
        map.RemoveAllObjectsInRemoveList();
        auto* remaining = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), EarthSpirit, guid));
        Require(!remaining || !remaining->IsAlive(),
            "The original SmartAI should despawn its own calmed spirit");
    }

    VisitMulgore(player, *mull);
    Reward(player, *mull, RestlessEarth);
    Require(player.GetQuestRewardStatus(RestlessEarth) && !player.GetItemCount(Drums), "Mull must reward six real calms and take back the Drums");
    std::cout << "PASS Restless Earth original item, six distinct spirits, abandonment and Mull's reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRestlessEarth, false); }

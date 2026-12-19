#define NESPIRAH_CONTACT_NATIVE_SUPPORT_ONLY
#include "NativeNespirahContact.cpp"

namespace
{
Creature* FindVoice(LootPlayer& player)
{
    for (ObjectGuid const& guid : *player.GetSummonList(Voice))
        if (Creature* voice = player.GetMap()->GetCreature(guid); voice && voice->IsAlive() && !voice->IsDespawn() && !voice->IsQuestObjectExpired())
            return voice;
    return nullptr;
}

void TickRitual(Creature& duarn, LootPlayer& player, LootPlayer& visitor, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 200)
    {
        player.Unit::Update(200);
        visitor.Unit::Update(200);
        if (Creature* voice = FindVoice(player))
            voice->Update(200);
        if (Creature* voice = FindVoice(visitor))
            voice->Update(200);
        duarn.Update(200);
        duarn.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void CheckRitual()
{
    char const* prior = std::getenv("LEGION_NESPIRAH_CONTACT_MIGRATION");
    char const* ritual = std::getenv("LEGION_NESPIRAH_RITUAL_MIGRATION");
    bool const fixed = ritual && *ritual;
    Require(prior && *prior, "The ritual probe requires the previously deployed Making Contact data");
    LoadContact(prior, true, std::getenv("LEGION_NESPIRAH_QUARRY_MIGRATION"), std::getenv("LEGION_NESPIRAH_CAPTURE_MIGRATION"), fixed ? ritual : nullptr);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& duarn = Actor(map, Duarn, 160680);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const questId = horde ? HordeRitual : AllianceRitual;
    auto const capture = horde ? 25989 : 25909;
    auto const next = horde ? 25991 : 25917;
    LootPlayer player(KeepSession(map, "Nespirah ritual listener"), map, 6601998, duarn.GetPosition());
    LootPlayer visitor(KeepSession(map, "Nespirah ritual second listener"), map, 6601999, duarn.GetPosition());
    for (LootPlayer* listener : {&player, &visitor})
    {
        PrepareVisitor(*listener, horde ? RACE_ORC : RACE_HUMAN);
        listener->SetLevel(82);
        listener->SetClientControl(listener, true);
        listener->SetRewardedQuest(capture);
    }
    BeginContact(player, duarn, false, 1);
    Accept(player, duarn, questId);
    Require(player.IsActiveQuest(questId), "Breaking Through was unavailable at chamber Duarn");
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    if (!fixed)
    {
        BeginContact(player, duarn, false, 1);
        Require(quest->GetObjectives().empty() && player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player.CanRewardQuest(quest, false),
            "The baseline should let the player turn in Breaking Through with no Voice or ritual");
        std::cout << "EXPECTED COUNTERFACTUAL Breaking Through was already rewardable at acceptance\n";
    }
    else
    {
        Accept(visitor, duarn, questId);
        Require(visitor.IsActiveQuest(questId) && player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !FindVoice(player),
            "Quest acceptance alone should leave both ritual participants awaiting their own gossip choice");
        player.TalkedToCreature(Duarn, duarn.GetGUID());
        Require(!player.GetQuestObjectiveData(questId, Duarn), "Generic conversation marked the ritual complete");
        player.CompleteQuest(questId);
        Require(!player.CanRewardQuest(quest, false) && player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE,
            "An old COMPLETE entry without the ritual still passed native reward validation");

        // The extracted WMO reports a different area one yard above the spawn
        // while Duarn is still in interaction range and line of sight.
        Position const spawn = duarn.GetPosition();
        Position standing = spawn;
        standing.m_positionZ += 1.f;
        Move(player, standing);
        RefreshZone(player);
        Require(player.GetAreaId() == 4969 && player.IsWithinDistInMap(&duarn, INTERACTION_DISTANCE) &&
            player.IsWithinLOSInMap(&duarn), "The physical Duarn floor did not reproduce the WMO boundary");
        if (std::getenv("LEGION_NESPIRAH_RITUAL_GEOMETRY_BASELINE"))
        {
            player.CastSpell(&player, 77621, true);
            Require(!FindVoice(player) && !player.GetQuestObjectiveData(questId, Duarn),
                "The prior area-only publication guard no longer blocked the original adjacent player");
            player.GetSession()->SetPlayer(nullptr);
            visitor.GetSession()->SetPlayer(nullptr);
            std::cout << "EXPECTED COUNTERFACTUAL the genuine Duarn floor was rejected by the fixed AreaID gate\n";
            return;
        }

        BeginContact(player, duarn, true, 1);
        Creature* voice = FindVoice(player);
        uint32 const voiceArea = voice ? map.GetAreaId(voice->GetPositionX(), voice->GetPositionY(), voice->GetPositionZ()) : 0;
        if (voice)
            std::cout << "POINT voice area=" << voiceArea << " cached=" << voice->GetAreaId() << " aura=" << voice->HasAura(89194)
                << " owner visible=" << voice->IsInPersonnalVisibilityList(player.GetGUID())
                << " visitor visible=" << voice->IsInPersonnalVisibilityList(visitor.GetGUID())
                << " visitor eligible=" << voice->CanTargetQuestObject(&visitor)
                << " lifetime=" << voice->ToTempSummon()->GetTimer() << '\n';
        Require(voice && voiceArea == 4962 && voice->HasAura(89194) && voice->IsInPersonnalVisibilityList(player.GetGUID()) &&
            !voice->IsInPersonnalVisibilityList(visitor.GetGUID()) && !voice->CanTargetQuestObject(&visitor),
            "The native voice and state must be published under the correct listener's scope");
        Position away = duarn.GetPosition();
        away.m_positionX += 35.f;
        Move(player, away);
        RefreshZone(player);
        TickRitual(duarn, player, visitor, 6000);
        Require(!FindVoice(player) && !player.GetQuestObjectiveData(questId, Duarn), "Leaving the chamber left the private ritual advancing");

        Move(player, standing);
        RefreshZone(player);
        BeginContact(player, duarn, true, 1);
        Require(FindVoice(player), "Returning to Duarn did not allow a fresh selection");
        auto const original = FindVoice(player)->GetGUID();
        TickRitual(duarn, player, visitor, 8000);
        BeginContact(player, duarn, true, 1);
        Require(FindVoice(player) && FindVoice(player)->GetGUID() == original, "Repeated gossip replaced the current native voice");
        BeginContact(visitor, duarn, true, 1);
        Require(FindVoice(visitor) && FindVoice(visitor)->GetGUID() != original, "Two listeners shared the same ritual actor");
        TickRitual(duarn, player, visitor, 22800);
        Require(!player.GetQuestObjectiveData(questId, Duarn) && !visitor.GetQuestObjectiveData(questId, Duarn), "A listener received credit before the final line");
        TickRitual(duarn, player, visitor, 3200);
        std::cout << "POINT final ritual credit=" << player.GetQuestObjectiveData(questId, Duarn)
            << " second=" << visitor.GetQuestObjectiveData(questId, Duarn) << " voice=" << bool(FindVoice(player)) << '\n';
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(questId, Duarn) == 1 &&
            visitor.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "The first real Voice did not complete only its own ritual");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = visitor.FindQuestSlot(questId);
        visitor.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Accept(visitor, duarn, questId);
        TickRitual(duarn, player, visitor, 10000);
        Require(!FindVoice(visitor) && !visitor.GetQuestObjectiveData(questId, Duarn), "A previous attempt's voice credited a new quest acceptance");
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false), "We Are Not Alone opened before the real ritual reward");
        Reward(player, duarn, questId);
        Require(player.GetQuestRewardStatus(questId), "Duarn did not reward the completed native ritual");
        Accept(player, duarn, next);
        Require(player.IsActiveQuest(next), "The real ritual reward did not unlock the original faction follow-up");
        auto& officer = horde ? Actor(map, 41810, 162005) : Actor(map, 41540, 164198);
        Move(player, officer.GetPosition());
        RefreshZone(player);
        Reward(player, officer, next);
        Require(player.GetQuestRewardStatus(next), "The actual faction officer did not reward We Are Not Alone");
        uint32 const hunt = horde ? 25993 : 25919;
        Accept(player, officer, hunt);
        Require(player.IsActiveQuest(hunt), "The original faction officer did not offer Body Blows after We Are Not Alone");
        std::cout << "PASS private native ritual, real Duarn and faction officer rewards, and Body Blows admission\n";
    }
    visitor.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRitual, false); }

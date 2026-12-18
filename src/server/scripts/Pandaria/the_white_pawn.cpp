#include "Chat.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Map.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "WorldSession.h"

namespace
{
constexpr uint32 QuestId = 29555;
constexpr uint32 ClueCredit = 55161;
constexpr uint32 Examine = 138055;
constexpr uint32 Pages = 73410;

struct Clue
{
    uint32 Entry, Spawn, Text;
};

constexpr std::array<Clue, 3> Clues{{
    {55168, 230124, 53490},
    {55167, 230138, 53489},
    {55155, 230117, 53491}
}};

struct npc_white_pawn_clue final : ScriptedAI
{
    explicit npc_white_pawn_clue(Creature* actor) : ScriptedAI(actor) { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        auto* player = caster ? caster->ToPlayer() : nullptr;
        if (!spell || spell->Id != Examine || !player || !player->IsAlive() || player->GetTeam() != ALLIANCE ||
            !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() || player->GetVehicle() || player->isInFlight() ||
            me->GetMapId() != 870 || !me->IsAlive() || !me->InSamePhase(player) || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
            !me->IsWithinLOSInMap(player) || player->FindQuestSlot(QuestId) >= MAX_QUEST_LOG_SIZE)
            return;

        auto clue = std::find_if(Clues.begin(), Clues.end(), [&](Clue const& site)
        {
            return site.Entry == me->GetEntry() && site.Spawn == me->GetDBTableGUIDLow();
        });
        auto* log = player->getQuestStatus(QuestId);
        if (clue == Clues.end() || !log || log->Status != QUEST_STATUS_INCOMPLETE)
            return;
        uint32 const marker = 1u << (clue - Clues.begin());
        int32 const progress = player->GetQuestObjectiveData(QuestId, ClueCredit);
        auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        if (!quest || (log->SavedScriptData & marker) || progress >= int32(Clues.size()) ||
            (player->GetGroup() && player->GetGroup()->isRaidGroup() && !quest->IsAllowedInRaid(player->GetMap()->GetDifficultyID())))
            return;

        // The journal pages can be read aboard the ship. Normal quest-item cleanup exchanges them for the reward copy.
        bool const givePages = clue->Entry == 55155 && !player->HasItemCount(Pages);
        if (givePages && !player->AddItem(Pages, 1))
            return;
        log->SavedScriptData |= marker;
        player->KilledMonsterCredit(ClueCredit);
        if (player->GetQuestObjectiveData(QuestId, ClueCredit) <= progress)
        {
            if (player->getQuestStatus(QuestId) == log)
                log->SavedScriptData &= ~marker;
            if (givePages)
                player->DestroyItemCount(Pages, 1, true);
            return;
        }

        if (auto* line = sBroadcastTextStore.LookupEntry(clue->Text))
        {
            auto* session = player->GetSession();
            auto const* text = DB2Manager::GetBroadcastTextValue(line, session->GetSessionDbLocaleIndex());
            session->SendNotification("%s", text);
            ChatHandler(session).SendSysMessage(text);
        }
    }
};
}

void AddSC_the_white_pawn() { RegisterCreatureAI(npc_white_pawn_clue); }

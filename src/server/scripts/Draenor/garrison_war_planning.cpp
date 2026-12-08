#include "DraenorWarPlanning.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "ObjectMgr.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "WorldSession.h"

namespace
{
using namespace DraenorWarPlanning;

struct go_draenor_war_planning : GameObjectAI
{
    explicit go_draenor_war_planning(GameObject* board) : GameObjectAI(board) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (!player || !CanOpen(*player))
            return true;

        auto const& choice = DailyChoice();
        auto const* data = sObjectMgr->GetPlayerChoice(choice.Id);
        if (!data || !data->GetResponse(choice.Responses[0]) || !data->GetResponse(choice.Responses[1]))
            return true;

        if (player->CastSpell(player, BoardSpells[Faction(*player)], true) != SPELL_CAST_OK)
            return true;

        _offers[player->GetGUID()] = {player->GetSession(), sWorld->GetNextDailyQuestsResetTime(), GameTime::GetGameTime() + MINUTE};
        player->SendDisplayPlayerChoice(go->GetGUID(), choice.Id);
        return true;
    }

    void Select(Player& player, uint32 choiceId, uint32 responseId)
    {
        auto const offer = _offers.find(player.GetGUID());
        if (offer == _offers.end())
            return;
        if (offer->second.Session != player.GetSession() || offer->second.DailyReset != sWorld->GetNextDailyQuestsResetTime() ||
            offer->second.Expires <= GameTime::GetGameTime() || !CanOpen(player))
        {
            _offers.erase(offer);
            return;
        }

        auto const& choice = DailyChoice();
        if (choiceId != choice.Id)
            return;

        auto const response = std::find(choice.Responses.begin(), choice.Responses.end(), responseId);
        if (response == choice.Responses.end())
            return;
        uint32 const order = choice.AllianceOrders[response - choice.Responses.begin()];
        auto const site = std::find_if(Assaults.begin(), Assaults.end(), [order](Assault const& row) { return row.Order[0] == order; });
        std::size_t const faction = Faction(player);
        if (order != AshranOrders[0] && site == Assaults.end())
            return;

        uint32 const questId = order == AshranOrders[0] ? AshranOrders[faction] : site->Order[faction];
        auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
        if (!quest || !player.CanTakeQuest(quest, true) || !player.CanAddQuest(quest, true))
            return;

        _offers.erase(offer);
        player.AddQuestAndCheckCompletion(quest, go);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto const now = GameTime::GetGameTime();
        for (auto offer = _offers.begin(); offer != _offers.end();)
            if (offer->second.Expires <= now)
                offer = _offers.erase(offer);
            else
                ++offer;
    }

private:
    bool CanOpen(Player& player) const
    {
        auto const faction = Faction(player);
        auto const& maps = GarrisonMaps[faction];
        if (go->GetMap() != player.GetMap() || !go->GetMap()->IsGarrison() ||
            (go->GetMapId() != maps[0] && go->GetMapId() != maps[1]) || go->GetEntry() != BoardEntries[faction] ||
            !go->GetDBTableGUIDLow() || player.GetInstanceId() != player.GetGUIDLow() ||
            !go->isSpawned() || go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !player.IsAlive() || !player.CanContact() || player.IsSpectator() || player.HasPendingTeleport() ||
            player.GetUnitBeingMoved() != &player || player.getLevel() < 100 || !player.canSeeOrDetect(go) ||
            !go->IsWithinDistInMap(&player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(&player))
            return false;

        uint32 const ashran = AshranOrders[faction];
        return player.GetQuestStatus(ashran) == QUEST_STATUS_NONE && !player.IsQuestDailyRewarded(ashran) &&
            std::none_of(Assaults.begin(), Assaults.end(), [&player, faction](Assault const& row)
        {
            uint32 const order = row.Order[faction];
            return player.GetQuestStatus(order) != QUEST_STATUS_NONE || player.IsQuestDailyRewarded(order);
        });
    }

    struct Offer
    {
        WorldSession const* Session;
        time_t DailyReset;
        time_t Expires;
    };

    std::unordered_map<ObjectGuid, Offer> _offers;
};

class player_draenor_war_planning : public PlayerScript
{
public:
    player_draenor_war_planning() : PlayerScript("player_draenor_war_planning") { }

    void OnPlayerChoiceResponse(Player* player, uint32 choiceId, uint32 responseId) override
    {
        if (choiceId == DailyChoice().Id && player->GetMap()->IsGarrison())
            if (auto* object = player->FindNearestGameObject(BoardEntries[Faction(*player)], 12.f))
                if (auto* board = dynamic_cast<go_draenor_war_planning*>(object->AI()))
                    board->Select(*player, choiceId, responseId);
    }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (auto const* site = ByTask(quest->GetQuestId()); site && player->GetMapId() == DraenorMap &&
            site->Task[Faction(*player)] == quest->GetQuestId() && HasUnfinishedOrder(*player, *site))
            player->KilledMonsterCredit(site->Credit);
    }
};
}

void AddSC_garrison_war_planning()
{
    RegisterGameObjectAI(go_draenor_war_planning);
    new player_draenor_war_planning();
}

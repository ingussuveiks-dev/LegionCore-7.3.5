#ifndef ASHRAN_SIDE_EVENTS_HPP
#define ASHRAN_SIDE_EVENTS_HPP

#include "AshranMgr.hpp"
#include <array>
#include <map>

class AshranSideEvents
{
public:
    explicit AshranSideEvents(OutdoorPvPAshran& battle) : _battle(battle) { }

    static bool Handles(uint8 event);
    void Warn(uint8 event);
    void Start(uint8 event);
    void Stop(uint8 event);
    void Update(uint32 diff);
    void Leave(Player& player, uint32 area, bool died);
    void HandleKill(Player& player, Unit& victim);
    bool CanCaptureSpirit(Player const& player, Creature const& spirit) const;
    void CaptureSpirit(Player& player, Creature& spirit);
    void TakeOre(Player& player, GameObject& ore);
    void FillWorldStates(WorldPackets::WorldState::InitWorldStates& packet) const;
    void RemoveWorldStates(Player& player) const;

private:
    struct Site
    {
        uint32 Entry;
        Position Location;
    };

    struct Spawn
    {
        ObjectGuid Guid;
        uint32 Delay = 0;
    };

    struct Event
    {
        uint32 Time = 0;
        std::array<uint32, TEAM_NEUTRAL> Scores{};
        std::array<Spawn, 12> Spawns{};
        std::map<ObjectGuid, uint8> Carry;
    };

    struct Fire
    {
        int32 Progress = 0;
        TeamId Owner = TEAM_NEUTRAL;
        ObjectGuid Banner;
    };

    static Site const Ore[12];
    static Site const Spirits[12];
    static Site const Mine[12];
    static Position const Fires[5];

    Map& GetMap() const;
    Event& Get(uint8 event);
    Event const& Get(uint8 event) const;
    bool Eligible(Player const& player, uint8 event, bool alive) const;
    bool Near(WorldObject const& actor, WorldObject const& target, float distance) const;
    void Score(uint8 event, TeamId team, uint32 count);
    void Finish(uint8 event, TeamId team);
    void Broadcast(uint8 event);
    void Announce(uint8 event, char const* suffix);
    void UpdateSpawns(uint8 event, uint32 diff);
    void UpdatePlayers(uint8 event);
    void UpdateFires();
    void UpdateBanner(size_t index);
    void RemoveSpawn(ObjectGuid guid);
    void Retire(Spawn& spawn);
    Spawn* FindSpawn(uint8 event, ObjectGuid guid);
    void Release(uint8 event, ObjectGuid guid, Player* player, bool dropOre);
    void Deposit(Player& player, uint8 event);
    template<class Visitor> void VisitWorldStates(uint8 event, Visitor visit) const;

    OutdoorPvPAshran& _battle;
    std::array<Event, 4> _events;
    std::array<Fire, 5> _fires;
    std::map<ObjectGuid, uint32> _droppedOre;
    uint32 _pulse = 0;
};

void AddSC_AshranSideEvents();

#endif

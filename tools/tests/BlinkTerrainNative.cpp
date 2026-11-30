#define ROCKAWAY_NATIVE_SUPPORT_ONLY
#include "RockawayOffensiveNative.cpp"
#include "MovementPackets.h"
#include "GameObject.h"
#include "PathGenerator.h"
#include "Spell.h"
#include <iomanip>
#include <string_view>

static constexpr float Distance = 20.0f;
struct Site { char const* Name; uint32 MapId; float X, Y, Z, Heading; };
static Site const Sites[] = {
    {"goldshire", 0, -9448.55f, 68.236f, 56.3225f, 2.1115f},
    {"fargodeep", 0, -9870.52f, 212.959f, 14.0087f, 5.95753f},
    {"jasperlode", 0, -9208.19f, -618.418f, 60.4529f, 0.385121f},
    {"crystal", 0, -9528.41f, -359.942f, 61.0692f, 5.9536f},
    {"cairn", 0, -8982.69f, -1206.38f, 72.206f, 3.0602f},
    {"everstill", 0, -9355.14f, -2280.93f, 71.6411f, 0.104803f},
    {"ratchet", 1, -956.664f, -3754.71f, 5.33239f, 0.996637f},
    {"oasis", 1, -1332.03f, -3009.50f, 90.8255f, 0.266427f},
    {"skullrock", 1, 1446.31f, -4879.79f, 11.3317f, 0.477731f},
    {"wailing", 1, -731.607f, -2218.39f, 17.0281f, 2.78486f},
};

static Position Probe(NativePlayer& player, Site const& site, char const* mode, Position const& start, bool swim, bool falling, uint32 spellId = 1953, bool triggered = true)
{
    std::string_view const check(mode);
    Map& map = *player.GetMap();
    map.PlayerRelocation(&player, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
    player.m_movementInfo.Pos.Relocate(start);
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_FALLING | MOVEMENTFLAG_WATERWALKING);
    if (swim)
        player.AddUnitMovementFlag(MOVEMENTFLAG_SWIMMING);
    if (check == "water-walk" || check == "submerged-water-walk" || check == "open-water-gate")
        player.AddUnitMovementFlag(MOVEMENTFLAG_WATERWALKING);
    if (falling)
        player.AddUnitMovementFlag(MOVEMENTFLAG_FALLING);
    player.SetInWater(swim);
    player.UpdateUnderwaterState(&map, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ());
    Position trace = start;
    player.MovePositionToFirstCollision(trace, Distance, 0.0f);
    PathGenerator path(&player);
    path.SetPathLengthLimit(Distance);
    bool const hasPath = path.CalculatePath(trace, false);
    std::cout << std::fixed << std::setprecision(3) << "CASE " << site.Name << ' ' << mode << " spell=" << spellId
        << " src=" << start.GetPositionX() << ',' << start.GetPositionY() << ',' << start.GetPositionZ() << ',' << start.GetOrientation()
        << " wet=" << player.IsInWater() << '/' << player.IsUnderWater() << " swim=" << swim << " fall=" << falling
        << " ray=" << start.GetExactDist2d(&trace) << ',' << trace.GetPositionZ()
        << " path=" << hasPath << '/' << path.GetPathType() << std::flush;
    SpellCastResult const result = player.CastSpell(&player, spellId, triggered);
    for (unsigned step = 0; step < 4 && !player.IsBeingTeleportedNear(); ++step)
        player.Unit::Update(25);
    bool const pending = player.IsBeingTeleportedNear();
    if (pending)
    {
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = player.GetGUID();
        player.GetSession()->HandleMoveTeleportAck(ack);
    }
    Position const actual = player.GetPosition();
    LiquidData out{};
    auto const endLiquid = map.getLiquidStatus(actual.GetPositionX(), actual.GetPositionY(), actual.GetPositionZ(), MAP_ALL_LIQUIDS, &out);
    std::cout << " result=" << unsigned(result) << " ack=" << (pending && !player.IsBeingTeleported())
        << " actual=" << start.GetExactDist2d(&actual) << ',' << actual.GetPositionZ() << " liquid=" << endLiquid << '\n';
    Require(result == SPELL_CAST_OK && pending && !player.IsBeingTeleported(), "Native spell/near teleport/ACK path failed");
    float const horizontal = start.GetExactDist2d(&actual);
    Require(horizontal <= Distance + 0.02f, "Leap exceeded the native horizontal radius");

    auto fullDistance = [&] { Require(std::abs(horizontal - Distance) < 0.02f, "Unobstructed leap did not reach twenty yards"); };
    if (check == "surface" || check == "shimmer-swim" || check == "submerged" || check == "submerged-water-walk")
    {
        fullDistance();
        Require(std::abs(actual.GetPositionZ() - start.GetPositionZ()) < 0.05f &&
            (endLiquid == LIQUID_MAP_IN_WATER || endLiquid == LIQUID_MAP_UNDER_WATER), "Swimmer lost original depth");
    }
    else if (check == "water-walk" || check == "water-fall" || check == "open-water-gate")
    {
        fullDistance();
        Require(endLiquid == LIQUID_MAP_WATER_WALK && std::abs(actual.GetPositionZ() - out.level) < 0.05f, "Landing missed the water surface");
    }
    else if (check == "bottom" || check == "land-to-wade" || check == "land-to-swim")
    {
        fullDistance();
        Require(endLiquid != LIQUID_MAP_NO_WATER && endLiquid != LIQUID_MAP_ABOVE_WATER &&
            actual.GetPositionZ() >= out.depth_level - 0.10f, "Wet landing is outside its floor and surface");
    }
    else if (check == "wade-to-land" || check == "shore-swim-to-land" || check == "swim-to-land" ||
        check == "normal-cast" || check == "cave-open")
    {
        fullDistance();
        Require(endLiquid == LIQUID_MAP_NO_WATER, "Dry landing ended in water");
    }
    else if (check == "stairs-up" || check == "stairs-down-from-landing" || check == "stairs-down-from-midflight")
    {
        fullDistance();
        float const delta = actual.GetPositionZ() - start.GetPositionZ();
        Require(check == "stairs-up" ? delta > 10.0f : delta < -10.0f, "Blink picked a different stair elevation");
        float const floor = map.GetHeight(actual.GetPositionX(), actual.GetPositionY(), actual.GetPositionZ() + 0.05f);
        Require(std::abs(actual.GetPositionZ() - floor) < 0.1f, "Stair endpoint is unsupported");
    }
    else if (check == "stairs-up-towards-barrier")
    {
        Require(horizontal >= 17.0f && horizontal < 19.0f && actual.GetPositionZ() - start.GetPositionZ() > 6.0f,
            "Blink did not stop at the upper landing before its obstacle");
        float const z = actual.GetPositionZ() + player.GetCollisionHeight() * 0.5f;
        Require(!map.isInLineOfSight(actual.GetPositionX(), actual.GetPositionY(), z,
            start.GetPositionX(), start.GetPositionY() + Distance, z, player.GetPhases(),
            VMAP::ModelIgnoreFlags::Nothing, nullptr, &player), "Stair obstacle is missing from the tested mesh");
    }
    else if (check == "railing")
        Require(horizontal < 1.0f, "Blink crossed the Citadel railing");

    return actual;
}

static void CheckWaterGate(NativePlayer& player, Site const& site, Position const& start)
{
    Map& map = *player.GetMap();
    GameObject gate;
    Position const gatePosition{start.GetPositionX() + 9.0f, start.GetPositionY(), start.GetPositionZ() - 1.0f, 0.0f};
    Require(gate.Create(913000, 248515, &map, 1, gatePosition, G3D::Quat(0, 0, 0, 1), 255, GO_STATE_READY) &&
        map.AddToMap(&gate), "Could not publish the real door collision model");
    auto cleanup = [&] {
        map.RemoveFromMap(&gate, false);
        gate.ResetMap();
    };
    try
    {
        auto hasLos = [&] {
            float const z = start.GetPositionZ() + player.GetCollisionHeight() * 0.5f;
            return map.isInLineOfSight(start.GetPositionX(), start.GetPositionY(), z,
                start.GetPositionX() + Distance, start.GetPositionY(), z, player.GetPhases(),
                VMAP::ModelIgnoreFlags::Nothing, nullptr, &player);
        };
        Require(!hasLos(), "Closed fixture door does not intersect the swim line");
        Position closed = Probe(player, site, "closed-water-gate", start, true, false);
        Require(start.GetExactDist2d(&closed) < 9.f, "Blink crossed the closed door model in water");
        gate.SetGoState(GO_STATE_ACTIVE);
        Require(hasLos(), "Opening the fixture door left collision in place");
        Position walking{start.GetPositionX(), start.GetPositionY(), start.GetPositionZ() + 0.2f, 0.0f};
        Probe(player, site, "open-water-gate", walking, false, false);
    }
    catch (...)
    {
        cleanup();
        throw;
    }
    cleanup();
}

static void CheckCitadelStairs(NativePlayer& player)
{
    Map& map = *player.GetMap();
    Site const citadel{"citadel", 1220, -851.84f, 4622.8f, 749.37f, 1.47943f};
    auto stair = [&](char const* mode, float x, float y, float angle)
    {
        float const z = map.GetHeight(x, y, 750.f, true, 32.f);
        Require(z > 730.f && z < 752.f, "Citadel stair surface is not loaded");
        Probe(player, citadel, mode, {x, y, z, angle}, false, false);
    };
    stair("stairs-up", -859.f, 4576.f, float(M_PI) * .5f);
    stair("stairs-down-from-landing", -859.f, 4599.f, float(M_PI) * 1.5f);
    stair("stairs-up-towards-barrier", -859.f, 4585.f, float(M_PI) * .5f);
    stair("stairs-down-from-midflight", -859.f, 4590.f, float(M_PI) * 1.5f);
    stair("railing", -847.f, 4597.f, float(M_PI) * 1.5f);
}
static void RunSites(Map& map)
{
    auto closeSession = [](WorldSession* session) { session->SetPlayer(nullptr); delete session; };
    std::unique_ptr<WorldSession, decltype(closeSession)> session(
        new WorldSession(0, "Native Blink terrain probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}), closeSession);
    {
        Site const base = map.GetId() == 1220 ? Site{"citadel",1220,-851.84f,4622.8f,749.37f,1.47943f} : (map.GetId() == 0 ? Sites[0] : Sites[6]);
        NativePlayer player(session.get(), map, 101, {base.X,base.Y,base.Z,base.Heading});
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        player.SetObjectScale(1.0f);
        player.SetNativeDisplayId(49);
        player.SetDisplayId(49);
        player.SetClientControl(&player, true);
        if (map.GetId() == 0)
        {
            player.SetPowerType(POWER_MANA);
            player.SetMaxPower(POWER_MANA, 1000000);
            player.SetPower(POWER_MANA, 1000000);
            Probe(player, base, "normal-cast", {base.X, base.Y, 56.321f, 2.897f}, false, false, 1953, false);
        }
        if (map.GetId() == 1220)
            CheckCitadelStairs(player);
        for (Site const& site : Sites)
        {
            if (site.MapId != map.GetId())
                continue;
            bool const pool = std::string_view(site.Name) == "crystal" || std::string_view(site.Name) == "cairn" ||
                std::string_view(site.Name) == "everstill" || std::string_view(site.Name) == "ratchet" || std::string_view(site.Name) == "oasis";
            if (!pool)
            {
                float const height = map.GetHeight(site.X, site.Y, site.Z + 0.5f);
                float const z = height > INVALID_HEIGHT && std::abs(height-site.Z) < 4.f ? height : site.Z;
                for (unsigned direction = 0; direction < 8; ++direction)
                {
                    float const azimuth = Position::NormalizeOrientation(site.Heading + direction * float(M_PI) / 4.f);
                    bool const openCave = std::string_view(site.Name) == "wailing" && direction == 3;
                    Probe(player, site, openCave ? "cave-open" : "floor", {site.X, site.Y, z, azimuth}, false, false);
                    if (direction == 0 && std::string_view(site.Name) == "goldshire")
                        Probe(player, site, "shimmer", {site.X, site.Y, z, azimuth}, false, false, 212653);
                }
                if (std::string_view(site.Name) == "goldshire")
                    Probe(player, site, "air", {site.X, site.Y, z + 4.0f, site.Heading}, false, true);
                continue;
            }

            bool shore[2]{};
            bool deep = false;
            for (int rings = 0; rings <= 22 && (!shore[0] || !shore[1] || !deep); ++rings)
            for (int dx = -rings; dx <= rings; ++dx)
            for (int dy = -rings; dy <= rings; ++dy)
            {
                if (std::max(std::abs(dx), std::abs(dy)) != rings)
                    continue;
                float const x = site.X + 8.f * dx, y = site.Y + 8.f * dy;
                float const ground = map.GetHeight(x, y, site.Z + 5.f);
                if (ground <= INVALID_HEIGHT)
                    continue;
                LiquidData local{};
                map.getLiquidStatus(x, y, ground + 0.05f, MAP_ALL_LIQUIDS, &local);
                float const depth = local.level - ground;
                for (unsigned direction = 0; direction < 8; ++direction)
                {
                    float const angle = direction * float(M_PI) / 4.f;
                    float const ex = x + Distance * std::cos(angle), ey = y + Distance * std::sin(angle);
                    float const endGround = map.GetHeight(ex, ey, site.Z + 5.f);
                    if (endGround <= INVALID_HEIGHT || std::abs(ground - endGround) > 9.f)
                        continue;
                    LiquidData endpoint{};
                    map.getLiquidStatus(ex, ey, endGround + 0.05f, MAP_ALL_LIQUIDS, &endpoint);
                    float const endDepth = endpoint.level - endGround;
                    if (!deep && depth > 4.f && endDepth > 4.f && std::abs(local.level - endpoint.level) < 0.25f)
                    {
                        Probe(player, site, "surface", {x, y, local.level - 0.2f, angle}, true, false);
                        Probe(player, site, "water-walk", {x, y, local.level + 0.03f, angle}, false, false);
                        Probe(player, site, "submerged", {x, y, local.level - 2.5f, angle}, true, false);
                        Probe(player, site, "submerged-water-walk", {x, y, local.level - 2.5f, angle}, true, false);
                        Probe(player, site, "bottom", {x, y, ground + 0.05f, angle}, true, false);
                        Probe(player, site, "water-fall", {x, y, local.level + 2.f, angle}, false, true);
                        Probe(player, site, "shimmer-swim", {x, y, local.level - 0.2f, angle}, true, false, 212653);
                        if (std::string_view(site.Name) == "crystal")
                            CheckWaterGate(player, site, {x, y, local.level - 0.2f, angle});
                        deep = true;
                    }
                    if (!shore[0] && depth > 0.65f && depth < 2.f && endDepth <= 0.02f && std::abs(ground-endGround) < 3.f)
                    {
                        Probe(player, site, "wade-to-land", {x, y, ground + 0.05f, angle}, false, false);
                        Probe(player, site, "shore-swim-to-land", {x, y, local.level - 0.2f, angle}, true, false);
                        Probe(player, site, "land-to-wade", {ex, ey, endGround + 0.02f, Position::NormalizeOrientation(angle + float(M_PI))}, false, false);
                        shore[0] = true;
                    }
                    if (!shore[1] && depth > 2.f && endDepth <= 0.02f && std::abs(local.level-endGround) < 2.5f)
                    {
                        Probe(player, site, "swim-to-land", {x, y, local.level - 0.2f, angle}, true, false);
                        Probe(player, site, "land-to-swim", {ex, ey, endGround + 0.02f, Position::NormalizeOrientation(angle + float(M_PI))}, false, false);
                        shore[1] = true;
                    }
                }
            }
            std::cout << "SITE " << site.Name << " deep=" << deep << " wading=" << shore[0] << " swim-shore=" << shore[1] << '\n';
            Require(deep && shore[0] && shore[1], "A lake sample lost one of its depth or shore geometry cases");
        }
    }
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        auto loginFixture = LoginDatabase.Query("SELECT DATABASE(), (SELECT COUNT(*) FROM account WHERE id=0)");
        Require(loginFixture && loginFixture->Fetch()[0].GetString() == "fixture_auth" &&
            loginFixture->Fetch()[1].GetUInt32() == 0, "Native session requires isolated login fixture without account zero");
        opcodeTable.Initialize();
        auto const blink = sSpellMgr->GetSpellInfo(1953);
        auto const shimmer = sSpellMgr->GetSpellInfo(212653);
        Require(blink && shimmer, "Blink and Shimmer native records are required");
        for (auto spell : {blink, shimmer})
        {
            auto const effect = spell->GetEffect(EFFECT_0, DIFFICULTY_NONE);
            std::cout << "SPELL " << spell->Id << " effect=" << effect->Effect << " A=" << effect->TargetA.GetTarget() << " B=" << effect->TargetB.GetTarget() << " radius=" << effect->CalcRadius() << std::endl;
            Require(effect->Effect == SPELL_EFFECT_LEAP && std::abs(effect->CalcRadius() - Distance) < 0.001f, "Native leap or 20-yard radius changed");
        }
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}, {1, {}}, {1220, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}, {1, {}}, {1220, {}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        LoadGameObjectModelList(argv[2]);
        sObjectMgr->LoadPageTexts();
        sObjectMgr->LoadGameObjectTemplate();
        GameTime::UpdateGameTimers();
        for (uint32 mapId : {0, 1, 1220})
        {
            Map map(mapId, 300, 0, DIFFICULTY_NONE);
            RunSites(map);
        }
        LoginDatabase.Close();
        WorldDatabase.Close();
        HotfixDatabase.Close();
        MySQL::Library_End();
        std::cout << "PASS native Blink casts and teleport ACKs completed" << std::endl;
        return 0;
    }
    catch (std::exception const& ex)
    {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}

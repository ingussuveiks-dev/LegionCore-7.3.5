# LegionCore 7.3.5 (build 26972)

LegionCore is an open-source World of Warcraft: Legion server emulator for the
7.3.5 client, build **26972**. This repository is a maintained fork of
[The Legion Preservation Project](https://github.com/The-Legion-Preservation-Project/LegionCore-7.3.5),
which originated from the 2020 UWoW source release and an older
[TrinityCore](https://github.com/TrinityCore/TrinityCore) codebase.

This is a development and research project. It is suitable for local servers,
development and gameplay testing, but it should not be presented as a fully
complete or production-ready Legion implementation. A clean startup does not
guarantee that every quest, class mechanic, dungeon or raid encounter works.

## Current status

- Client protocol: Legion 7.3.5, build 26972 only.
- Expansion setting: Legion (`Expansion = 6`).
- Maximum player level: 110.
- Server applications: `bnetserver` and `worldserver`.
- Windows x64 Release builds are actively used and verified in this fork.
- GitHub workflows also build the project with GCC and Clang on Linux.
- Database auto-updates are supported for auth, characters, world and hotfixes.
- The repository includes the data extraction tools required by this client.

Recent work in this fork includes database consistency repairs, a full active
spell-reference audit, Antorus Tier 21 script/binding repairs, quieter and more
accurate 7.3.5 network handling, and a custom BattlePay catalogue. See the
[spell audit](docs/audits/spell-audit-2026-09-21.md) for its exact scope and
remaining gameplay-validation requirements.

## Fork-specific features

- Native 7.3.5 in-game BattlePay shop available both in game and on character
  selection, with Legion-valid mounts, pets, toys, bags, services, appearance
  items, consumables, heirloom upgrades and Antorus tokens.
- Persistent level 100 character boost entitlement with character,
  specialization and neutral-Pandaren faction selection. Delivery includes a
  specialization-appropriate starter loadout, learned progression essentials,
  riding support, destination handling, action-bar initialization and four
  30-slot bags.
- Account collection checks prevent repurchasing already-owned mounts, pets or
  toys where the client and server data allow ownership to be determined.
- Personal XP-rate NPC with selectable rates up to the configured server cap.
- Solocraft scaling code and per-instance configuration are present, but the
  feature is disabled by default.
- Legion player bots can join a manual party or fill Dungeon Finder, Raid Finder
  and unranked PvP requests after a dedicated bot account is set up.
- Windows dependency discovery and a Visual Studio 2022 CMake preset are
  included for the local Release workflow.

The BattlePay catalogue is a server-specific convenience feature; it is not a
claim to reproduce Blizzard's historical commercial storefront.

## Optional systems and defaults

These systems are compiled into the core but should be enabled only after
testing them with your own database and client environment.

| System | Present | Default state | Main configuration |
| --- | --- | --- | --- |
| BattlePay shop | Yes | Enabled | `Bpay.Enabled = 1` |
| Warden anti-cheat | Yes | Disabled | `Warden.Enabled = 0` |
| Extended Warden checks | Yes | Disabled | `WardenExtended.Enabled = 0` |
| AuctionHouseBot seller | Yes | Disabled | `AuctionHouseBot.Seller.Enabled = 0` |
| AuctionHouseBot buyer | Yes | Disabled | `AuctionHouseBot.Buyer.Enabled = 0` |
| Solocraft | Yes | Disabled | `Solocraft.Enable = 0` |
| Legion player bots | Yes | Spawning and automatic queues disabled | `LegionBot.AccountId = 0` |

Warden requires compatible checks and careful validation before use. AHBot also
needs an account/character setup and deliberate economy configuration; changing
only one switch is not a production economy setup.

## Legion player bots

Player bots are server-controlled 7.3.5 characters. The offline roster can
contain every Legion specialization on both factions. Bots use the native
spellbook for their class and level, with separate attack priorities, healing,
dispels and interrupts. Manual parties remain available through the existing
`.lbot` command. NPC companions use their own scripts.

All 36 specializations have separate ordinary-talent builds for managed PvE and
PvP queues. Each build is selected for the temporary session before queuing.
Manual companions keep saved talent choices. At level 110, PvP fillers also
choose from their unlocked Legion honor talent rows. The supplied roster starts
with all six honor rows unlocked. Rotation casts use the active spellbook and
native replacement spells.

PvE bots use class and specialization priorities for sustained damage, healing,
dispels and interrupts. PvP profiles add defensive cooldowns, crowd control,
burst and emergency ally support. PvP targeting weighs flag carriers, injured
opponents and threats to allies, with native visibility and line-of-sight checks.

### Automatic matchmaking

- **Dungeon Finder and Raid Finder.** After the configured wait, eligible
  same-faction bots fill roles in an existing player request. The native
  level, gear and dungeon locks still apply. The player accepts the normal
  proposal and the bots accept their own slots. The party must have enough
  eligible characters in its roster for the selected activity. Bot logins
  reserve a role, load character data asynchronously and recheck the active
  request when the data is ready.
- **Unranked PvP.** Bots can complete the initial faction counts in supported
  regular and Random Battleground queues and in native 2v2 skirmishes. They
  enter the same instance after the requesting player accepts. The PvP AI
  uses actual teams, native objective interactions and spirit-guide queues.
  Warsong Gulch, Twin Peaks and Arathi Basin have dedicated objective routes.
  The offline native PvP probe in `tools/tests/Test-LegionBotPvpNative.ps1`
  has `Queue`, `Combat` and `Objectives` stages. Run the stages with the
  realm stopped and a separate `-OutputDirectory` for each one. The probe
  uses local Legion data and temporary players. Full matches in the 7.3.5
  client still need a separate check.
- **Mythic+.** Form a party with `.lbot team` or `.lbot spawn <name>`, then
  enter the dungeon and start the keystone through the normal Legion flow.
  The activity profile is applied out of combat after entry.

### Temporary equipment

Bots roll a fresh temporary loadout from the 7.3.5 catalog. A server-controlled
login keeps saved inventory in the database and equips a temporary view.
Leaving the activity or dismissing the bot removes the temporary equipment.
Normal character login still uses the saved inventory.

Manually summoned player bots follow while they share the summoner's party.
Leaving that party, disbanding it, or removing one of its bots dismisses the
affected bots and clears their temporary equipment.

An automatic Dungeon Finder party retains its bots during a relog while the
requester is still a member. Leaving the party releases the bots and their
temporary equipment. The leader of an unfinished dungeon can remove a bot to
open a replacement request in the same instance. A full party of server bots
and one player incurs no Dungeon Deserter penalty when that player leaves.
Bots select trinkets with passive stats or automatic equip and combat effects.
Trinkets with any `On Use` effect are excluded in every activity.

| Activity | Level 110 ordinary gear ceiling |
| --- | --- |
| Open world | 835 |
| Normal dungeon | 850 |
| Heroic and advanced instances, including Raid Finder | 925 |
| Mythic+ | 955, plus a specialization artifact and up to two compatible Legion legendaries |
| Unranked PvP | 900, with Legion PvP stat scaling |

Lower levels use level-appropriate items. Mythic+ artifacts use the native
specialization and parent/child equipment metadata, including off-hand parents.
Weapon rolls try the strongest compatible Legion item level first across weapon
types. Heroic Dungeon Finder applies the normal minimum average item level.
Mythic+ tanks reserve one legendary slot for Prydaz, Xavaric's Magnum Opus,
whose absorb shield activates automatically.
Native unique-equipped restrictions and the realm legendary limit apply.

### Configuration and commands

1. Set `LegionBot.AccountId` to the ID of a dedicated bot-only account. On a
   fresh local Legion database, review [the account and starter roster SQL](sql/custom/legionbotai.sql).
2. For a larger roster, apply [the 72-character roster](sql/custom/legion_playerbot_roster.sql)
   while the server is offline. Set `@legionbot_account` for that SQL session.
3. Set `LegionBot.Lfg.Enabled = 1` and `LegionBot.Pvp.Enabled = 1` to enable
   automatic filling. The default waits are 15 and 20 seconds respectively,
   controlled by `LegionBot.Lfg.DelaySeconds` and `LegionBot.Pvp.DelaySeconds`.

| Command | Effect |
| --- | --- |
| `.lbot team` | Add the bundled four-bot faction team to your party. |
| `.lbot spawn <name>` | Add one character from the configured bot-only account. |
| `.lbot dismiss` | Remove your player bots and NPC companions. |
| `.lbot info` | Show the current bot team and state. |
| `.lbot level sync\|max\|<1-110>` | Choose level matching, the realm cap or a fixed level for manual companions. |
| `.lbot autogear` | Roll another temporary loadout for the current activity. |
| `.lbot assist full\|defend\|chill` | Set how manual companions respond to an engaged enemy. |
| `.lbot follow`, `.lbot stay`, `.lbot come`, `.lbot attack` | Issue a manual formation or attack order. |
| `.lbot log on\|off\|status` | Record or inspect the rotation trace under the runtime logs directory. |
| `.lbot creatures`, `.lbot tank\|healer\|dps` | Summon the separate NPC companions. |

From the console, `lbot <online-player> team` targets an online character.
`lbot loadcheck` checks Random Legion Heroic queue admission, Mythic+ equipment,
PvE talent rows, active rotation spells and healer dispels on the 72-character
roster when no players are online. `lbot loadcheck pvp` loads fresh PvP bots and
checks their ordinary talents, Honor activation and active PvP rotation spells.
`.lbot fieldcheck` checks terrain and line of sight around the
optional [GM Island rotation dummies](sql/custom/legionbot_rotation_dummies.sql).
Use [the rotation trace analyzer](tools/tests/Analyze-LegionBotRotation.ps1)
to inspect accepted casts, rejected casts and gaps. The
[implementation audit](docs/audits/legion-playerbots-2026-11-30.md) records the
native checks and remaining client traversal.

## Legion artifact and Mage Tower coverage

This fork includes class-hall artifact onboarding for all 36 Legion
specializations and the seven original Mage Tower artifact challenges. War
Councilor Victoria's gossip conditions, paid/free attempt paths and all seven
scenario entrances are present. The seven challenge maps contain their
creature, gameobject and SmartAI encounter data, and the 20 client-defined
scenario stages have progression events connected to their encounter actions.

Artifact weapon acquisition is not gated to level 110. The first weapon flow
is enabled from level 98 after the faction Legion introduction leads the
character through Dalaran to its class hall. A level 100 boosted character is
placed at the working Legion introduction hand-in and receives the appropriate
Alliance, Horde or Demon Hunter introduction quest, so it can begin the same
artifact route immediately after the boost; it does not need to level to 110
first. Once the player makes the class-hall weapon choice, the server credits
the selection and starts the matching acquisition quest for that class and
specialization. The artifact itself is awarded by the acquisition
quest/scenario rather than being granted directly by the selection handler.

After the boost tutorial's ship flight, the Broken Shore introduction's sixth
stage, *Raze the Black City*, has a progress bar. Opening either Legion Cage
variant (`240535` or `248819`) now grants its intended scenario event `53064`
once per cage during that stage. Demon kills also contribute. The event and
stage were checked against the extracted 7.3.5 criteria data, and the Release
server builds and starts with the fix. The percent change on a client still
needs an in-game check.

All 36 specialization routes are covered. The first selected artifact can be
acquired from level 98, while quests for the remaining specialization
artifacts follow the normal class-hall progression and become available from
level 102. Characters already at level 110 can still complete any eligible
unfinished acquisition routes. Mage Tower challenge appearances are separate
endgame content and retain their level 110 and prerequisite progression.

Shop artifacts can also be equipped from level 98. A new artifact with no
purchased traits shows the client's “Visit your forge” overlay until its first
trait is unlocked at the class-hall artifact forge for 100 Artifact Power.
This is independent of the level-110 Mage Tower requirements. For the 7.3.5
artifact window close-button fix, see
[client-patches/README.md](client-patches/README.md).

The healer challenge, **End of the Risen Threat**, contains the shared client
criteria event `56912`, displayed as **Your allies must survive**, in five
`ANY` criteria branches. This is a survival guard rather than a missing
alternate completion trigger. Crediting it directly can advance the wrong
stage because the same event is reused by several stages. The protected allies
instead enforce it by casting the encounter's `Restart` spell on the player
when an ally dies; the world update normalizes that restart path for Commander
Jarod Shadowsong, Granny Marl and Callie Carrington.

This coverage has been checked against the 7.3.5.26972 client criteria data and
the current world database. It still requires in-game completion tests for all
seven challenge variants before it should be described as fully gameplay
verified.

## Broken Isles world quests and Artifact Power

At level 110, the server rotates world quests with Artifact Power item rewards.
Completing one awards an item; use that item while the intended artifact is
equipped to add its power. The world database also has two level-98 zone quests
with direct Artifact Power rewards: Azsuna's `38237` and Val'sharah's `38688`.
Most ordinary leveling quests do not directly award Artifact Power.

The world updates restore reward templates for 18 valid Broken Isles world
quests that were present in `world_quest_update` but skipped by the loader:
two Highmountain epic quests, 14 Azsuna subzone quests and two Broken Shore
subzone quests. Nine Azsuna entries also receive explicit task areas matching
their target spawns. Suramar world quest `42209`, *Freeing the Taken*, now
awards its prisoner credit when a player uses a Containment Field. The
SmartGameObjectAI use hook now dispatches the existing gossip-use actions for
GOOBER objects, including that field's prisoner release script.

Azsuna world quest `44737`, *Helarjar Landing: Grey Shoals*, now has four
interactive Kvaldir supply objects among its existing targets. Using a weapon
rack or banner while the quest is active awards the virtual `115739` objective
credit (5% progress), then the object respawns after three minutes. `115739` is
only a credit template; it is not a creature to spawn. The 7.3.5 Release
worldserver builds and starts with these objects, but their placement and
interaction still need an in-game client check.

The current database and 7.3.5 client task/objective data were checked, and
the Release worldserver loaded all 710 positive-zone rotation entries with
reward templates. Another 31 `world_quest_update` rows use non-zone quest sorts
or non-world-quest info types and are outside this zonal rotation repair. Quest
completion and AP delivery still need client gameplay checks before the entire
rotation can be called fully verified.

## Argus campaign, world quests and Netherlight Crucible

The Argus campaign covers the Krokuun, Mac'Aree and Antoran Wastes progression,
including both mutually exclusive Antorus introduction variants. Quest `48203`
is the normal continuation after the completed campaign, while `49014` is the
fallback offered after the Netherlight Crucible finale when the normal
campaign prerequisite has not been rewarded. Both routes lead to the intended
Turalyon hand-in without allowing the two introductions to be taken together.

All 137 client-defined `QuestType = 3` tasks used by Krokuun, Mac'Aree, Antoran
Wastes and the Seat of the Triumvirate have world-quest rotation entries and
reward templates. This includes the restored special, profession, rare and
dungeon tasks as well as the Antorus introduction branch. The Alchemy quests
`48318` and `48323` retain their fixed rewards and grant the appropriate rank-2
recipe only when the player is eligible for it.

The Netherlight Crucible unlock requires level 110 and either account
achievement `12184` or completion of both finale quests `48559` and `48560`.
Relic insertion and Netherlight trait selection validate the artifact, relic
slot, trait branch and client-defined progression gates before changing player
data. The tier gates remain at artifact levels 60/63/66 and 69/72/75, and
artifact/relic changes are persisted and checked when items are transferred.

The client-data relationships, active world database and canonical Release
build have been validated. The full Argus campaign, rotating world-quest set,
reward delivery and Netherlight Crucible interaction still require end-to-end
in-game testing before they should be considered gameplay verified.

## Broken Shore building contributions

The Broken Shore contribution collector supports all three Legionfall
buildings: the Mage Tower, Command Center and Nether Disruptor. The server maps
the collector's client order index to the correct contribution, verifies the
collector NPC and client-defined player condition, and resolves the matching
hidden reward quest from the 7.3.5 DB2 data. Each accepted turn-in costs 100
Legionfall War Supplies through that reward quest, grants its configured items
and Armies of Legionfall reputation, and increments the matching personal
contribution tracker by exactly one. Full reward inventory validation happens
before the currency is removed.

The original retail accumulation target was realm-wide. For this private-server
environment it is scaled to 100 successful turn-ins per building, with each
turn-in adding one percent. A completed building follows the client-defined
lifecycle: two days Active, one day Under Attack, a short Destroyed transition,
and then a new Building cycle. Construction progress, current state and the
rotating occurrence are persisted as world states across restarts. Active
building buffs are applied from `ManagedWorldStateBuff` using their occurrence
and player-condition data and are refreshed when a player changes area.

Contribution access retains the client condition requiring completion of the
Broken Shore prerequisite quest `46286`, the Building state and at least 100 War
Supplies. The live database migration resets the three previously stuck building
states to a clean Building cycle. The DB2 relationships, SQL updates and Release
build have been validated, but an end-to-end client test of all three collector
buttons, rewards, state transitions and rotating buffs is still required.

## Class Hall, Legionfall and class mounts

The twelve Legion Class Hall campaigns lead into the level-110 Legionfall
campaign and its class-specific champion recruitment routes. The fifteen quests
required by **Breaching the Tomb** (`11546`) are present, including
**Champions of Legionfall** and its class campaign requirement. A level 100
boosted character can begin the Legion artifact and Class Hall progression, but
must reach level 110 and complete the Class Hall and Legionfall requirements
before starting its class-mount chain.

All twelve class-mount breadcrumbs now use **Breaching the Tomb** rather than
the unrelated **Broken Isles Pathfinder, Part One** achievement. Their complete
quest chains, quest-giver relations and final rewards are present. Death Knight,
Hunter, Monk, Paladin, Rogue, Shaman and Warrior receive their retail mount
items; Demon Hunter, Mage, Priest and Warlock learn their mounts from the final
reward spell. The Druid Lunarwing form is also learned immediately from its
final reward, with the existing login reconciliation retained for characters
that completed the quest before this correction. The formerly unguarded final
Warlock quest now requires its preceding quest and the Warlock class.

The class-specific scenario data and stage triggers were also audited against
the client criteria. Hunter's final feast stage is completed by its gossip
spell rather than a separate SmartAI credit. In the Death Knight **Lost
Glacier** scenario, collecting 100 **Essence of the Red** now completes the
third stage and exposes the client-defined **Life to Death** extra-action
button; using it advances the conversion stage, and turning in the final quest
casts the resurrection scene and completes the last stage.

The Paladin scenario currently has one functional set of six ally choices. The
client also defines six alternate-faction allies, but their creature templates,
spawn positions and faction phasing are not present in the world database.
Those NPCs must not be added as overlapping unconditional spawns; completing
that presentation requires reliable 7.3.5 spawn and phase data.

These relationships have been checked against the 7.3.5.26972 achievement,
criteria, quest, item-effect and mount data, and the canonical Release build has
been validated. Every class-specific scenario and the complete in-game hand-off
from Class Hall to Legionfall and the mount reward still require gameplay tests
before the twelve routes should be described as fully verified.

## Requirements

### Server and build dependencies

- Git.
- CMake 3.18 or newer.
- A 64-bit C++ toolchain. Visual Studio 2022 is the maintained Windows preset;
  the CI also exercises GCC 11 and Clang 14 on Ubuntu.
- Boost 1.78 or newer on Windows, or 1.74 or newer on other platforms.
- OpenSSL development libraries (OpenSSL 3.x is used by the Windows CI).
- MySQL-compatible client headers/libraries and a MySQL or MariaDB server.
- A legally obtained 64-bit World of Warcraft 7.3.5.26972 client.

The client, copyrighted game assets, extracted client data and preconfigured
local server credentials are not distributed by this repository.

### Verified local Windows environment

| Component | Version |
| --- | --- |
| Wampserver | 3.4.3 x64 |
| Apache | 2.4.71 x64 |
| PHP | 8.4.28 x64 (Apache module) |
| MySQL | 8.4.13.1 Wampserver package (server reports 8.4.13) |
| CMake | 3.27.9 |
| C++ toolchain | Visual Studio 2022, MSVC v143 x64 |

LegionCore and MoP 5.4.8 use the same local MySQL service at
`127.0.0.1:3306`, with separate database users and schemas. The Wampserver
MariaDB service is disabled. The previous MariaDB 11.4.9 and MySQL 5.7.44
data directories are available for rollback.

The verified game server builds link the MySQL 5.7.44 client library
(`libmysql.dll`).

## Building

### Windows x64

Install Visual Studio 2022 with the **Desktop development with C++** workload,
CMake support, Boost, OpenSSL and a MySQL-compatible client SDK. Then run:

```powershell
git clone https://github.com/ingussuveiks-dev/LegionCore-7.3.5.git
cd LegionCore-7.3.5
.\build.cmd
```

The script configures and builds the `default` CMake preset in Release mode.
Use `build-extractors/bin/Release` as the final runtime directory. The install
step also copies a package to `compiles`.

The equivalent explicit commands are:

```powershell
cmake --preset default
cmake --build --preset default
cmake --install build-extractors --config Release
```

Set `BOOST_ROOT`, `OPENSSL_ROOT_DIR` or `MYSQL_ROOT_DIR` when dependencies are
installed outside the locations detected by `cmake/WindowsDefaults.cmake`.

### Linux

Linux builds are covered by the GCC and Clang workflows in `.github/workflows`.
Install the equivalent compiler, CMake, Boost, OpenSSL and MySQL/MariaDB
development packages, then configure an out-of-source build. The exact package
names depend on the distribution.

## Databases

Four databases are used:

| Role | Base file |
| --- | --- |
| Authentication | `sql/base/auth_database.sql` |
| Characters | `sql/base/characters_database.sql` |
| World | `sql/base/LegionCore_full_735.26972_2024_10_23/LegionCore_world_735.26972_2024_10_23.sql` |
| Hotfixes | `sql/base/LegionCore_full_735.26972_2024_10_23/LegionCore_hotfixes_735.26972_2024_10_23.sql` |

Import the base schemas, copy the `.conf.dist` files to `.conf`, and configure
the four connection strings. Set `SourceDirectory` to the repository root if
the built-in updater should discover `sql/updates`. Review
`Updates.EnableDatabases` and `Updates.AutoSetup` before the first start, and
back up existing databases before applying updates.

Never commit real database passwords, private certificates or production
account data.

## Client data

Use the **26972** client and run the tools in this order:

1. `mapextractor`
2. `vmap4extractor`
3. `vmap4assembler`
4. `mmaps_generator`

The runtime data directory must contain the generated `dbc`, `maps`, `vmaps`,
`mmaps`, `cameras` and `gt` directories. Data extracted from another client
build is not a supported substitute.

## Configuration and startup

1. Copy `bnetserver.conf.dist` to `bnetserver.conf` and
   `worldserver.conf.dist` to `worldserver.conf`.
2. Configure database connections, `DataDir`, network bindings, certificates
   and `SourceDirectory`.
3. Start `bnetserver` first.
4. Start `worldserver` after the authentication service is ready.
5. Stop `worldserver` with `Ctrl+C` or the server shutdown command so pending
   database work and logs can be closed cleanly.

The executables search for their configuration beside the executable when no
explicit `-c` path is supplied.

## Known limitations

- Content coverage is uneven and inherited scripts/data include incomplete or
  unverified quests, encounters and class mechanics.
- Static DB2, SQL and source audits reduce invalid references but cannot replace
  in-game regression tests.
- Optional systems such as Warden, AHBot and Solocraft are not enabled by
  default and are not guaranteed to be correctly tuned for a public realm.
- Custom shop and boost flows require the matching current world database,
  current server binaries and the exact 7.3.5.26972 client.
- macOS is not currently covered by this fork's CI.

When reporting a bug, include the current commit hash, client build, database
update state, relevant `Server.log`/`DBErrors.log` lines, reproduction steps and
whether the problem also exists in the upstream project.

## Contributing

Keep fixes focused and reproducible. C++ changes should include a successful
build; SQL changes should be idempotent where practical and must preserve user
data. Gameplay fixes should cite the 7.3.5 client data or a reliable Legion-era
reference and document what was tested in game.

For inherited problems, review the
[upstream issue tracker](https://github.com/The-Legion-Preservation-Project/LegionCore-7.3.5/issues)
before opening a duplicate report.

## Credits and license

- [TrinityCore authors](https://github.com/TrinityCore/TrinityCore/blob/master/AUTHORS)
- [LegionCore contributors](https://github.com/dufernst/LegionCore-7.3.5/graphs/contributors)
- [The Legion Preservation Project](https://github.com/The-Legion-Preservation-Project/LegionCore-7.3.5)
- [LrdPsychoChains WOW HUB / LegionBotAI](https://github.com/psychochaingang/LrdPsychoChains-WOW-HUB/tree/main/projects/legionbotai)

See [COPYING](COPYING) for the core license text. The imported LegionBotAI
source is marked GPLv3 by its authors; see their
[LICENSE](https://github.com/psychochaingang/LrdPsychoChains-WOW-HUB/blob/main/LICENSE).

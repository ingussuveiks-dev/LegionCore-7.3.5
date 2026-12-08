# A Stolen Heart (36162 and 36248)

Both faction routes use the original objective entries and 22908 quest POIs. Azuka fights the garrison owner and their pet, then mounts and escapes when damage would bring her below 70% health. The threshold uses the damage after native scaling. Only the completed movement awards the original Defeat Azuka objective. An interrupted or abandoned escape releases its private Heart and resets the attempt. Lunarfall switches to the original Lieutenant Thorn receiver, and Frostwall uses its existing Warmaster Zog.

- [Alliance quest and receiver](https://warcraft.wiki.gg/wiki/A_Stolen_Heart_(Alliance))
- [Horde quest and receiver](https://warcraft.wiki.gg/wiki/A_Stolen_Heart_(Horde))
- [Contemporary description of the health threshold and rylak escape](https://forums.wow-petopia.com/viewtopic.php?p=529655)
- [Blizzard's original evade fix](https://worldofwarcraft.blizzard.com/en-us/news/16561637)

The original offers had no Azuka encounter. Corrected native tests exercised both released ranks per faction, a real scaled pet hit that would otherwise kill the boss, the private Heart, rejection of an early movement callback, actual spline arrival, abandonment and retry, visitor denial and the original reward. The retry fixture returns Azuka to her starting coordinates before the second pull. The timed client camera, exact flight path, and the original synchronized image of the rylak collecting the Heart were not recovered. The release uses the original mount display and a reconstructed departure. The quest's client playback remains unverified.

The Release linked the updated Shadowmoon Valley, Player, Unit and KillRewarder objects. The deployed worldserver SHA-256 is `A33A860C86ED3DC2E6EA31CB5554684C6D6E5B9B380137546B34E03A36BF6FB0`, and the link map is `A83294B0222F7D1A4CDDB23EB8402D72F3669E69D2E5BA617CA3032028C20AC0`. The migration applied twice idempotently in two isolated runs. The active schema reported RELEASED SHA-1 `F5823F699660FDF420EFDBA4F28E665F43AB1C77`, all nine placements and both original objective IDs. Both canonical processes reached readiness and exited gracefully with code 0. No new or changed crash, appended DBErrors, warning or assertion was observed on the passing runs.

The local archive `build-extractors/bin/Release/fixed/2026-12-08-garrison-a-stolen-heart/` contains 97 verified files. Manifest SHA-256 is `34B62CA2C1B2AA24569D2B7F9D9AA31CE9A1962C5DD436E4C35A717B33565561`. Cleanup removed 14 redundant files and reclaimed 1,513,659,717 bytes. The immediate rollback and mixed database log were retained.

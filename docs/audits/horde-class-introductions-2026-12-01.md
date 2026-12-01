# Horde class introductions at level 20

The audit flagged alternate trainers with quest relations and zero placements. The following introductions have working placed trainers and receivers in the current data.

| Quest | Verified starters | Receiver | Follow-up |
| --- | --- | --- | --- |
| `27281` Grezz Ragefist | Sark Ragetotem `3042` and Christoph Walker `4593` | Grezz Ragefist `3353` | `27365` A Fitting Weapon |
| `27298` Seek Out Master Pyreanor | Champion Bachi `16681` and Aponi Brightmane `43795` | Master Pyreanor `23128` | `27434` The Adept's Path |
| `27304` Follow the Sun | Aponi Brightmane `43795` | Sunwalker Atohmo `44725` | `27403` A True Sunwalker |

`Test-QuestObjectLootNative.ps1 -HordeClassIntroductions` passed all five starter routes on the private fixture. Each used a real acceptance packet and receiver reward packet, rejected the wrong class and an Alliance race, and required the introduction reward before admitting the next weapon quest. The live world data contains the same placed starters, receivers, and chain relations. The unplaced alternatives `43009` and `20406` received no new spawns.

No new or changed crash, appended server warning, or database error was observed. Evidence and verified hashes are kept under the ignored `build-extractors/bin/Release/fixed/2026-12-01-horde-class-introductions/` directory. Five regenerable build files totaling 361,195,221 bytes were removed. The follow-up dungeons and client dialogs remain separate checks.

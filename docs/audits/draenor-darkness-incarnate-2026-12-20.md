# Darkness Incarnate

Quest 39004 had a Khadgar end relation and no starter. Khadgar now offers it after the legendary ring ceremony of the player's faction. The existing Archimonde objective, raid flag, native encounter record and rewards remain in use. The faction ceremony repairs are tracked separately. [Original raid quest and prerequisites](https://warcraft.wiki.gg/wiki/Darkness_Incarnate)

## Verification

The private baseline reproduced the missing offer on both faction docks. The repaired probes used the normal accept and reward packets, denied the opposite faction prerequisite and denied turn-in before the encounter. Raid Finder, Normal, Heroic and Mythic each used the real Archimonde placement and native encounter completion. Iron Reaver granted zero objective credit. Archimonde credited both eligible raid members and excluded an untapped player with the same active quest. Normal and Mythic used player final blows. Heroic and Raid Finder used pets. The probe controlled the deaths and pumped the native deferred credit queue. Full combat mechanics, the outro and client presentation remain open.

## Deployment and diagnostics

World SQL 29 is `RELEASED` with SHA-1 `2EC24BB4E86CD8C1ABA892F25BE963E77B10F1AB`. The installed executable SHA-256 is `DA70196A7ABA0C1E317D3F3664CFFC2B0C9EEAADBF8CA15803866E9E2F372B58`. It reached readiness and shut down with exit 0. The final probes and canonical startup showed no new crashes, appended DB errors, server warnings or assertions. Earlier private runs exposed two missing fixture bindings, an obsolete conditions column and a test assertion that ran before the native delayed credit. The obsolete column was removed before deployment. The other issues were corrected in the test. The mixed historical `DBErrors.log` was preserved.

The archive `build-extractors/bin/Release/fixed/2026-12-20-draenor-darkness-incarnate` contains 97 verified files. Its manifest SHA-256 is `5640BBEC699ED559CFB0B8E0A589BDFC5C47912E6FFAF05BA2CA5F758480543E`. Removing three temporary build files reclaimed 66,856,566 bytes. The deletion manifest SHA-256 is `032ED637D2C85956D8E50D5DE6CC62E0BEAA9865830DCA4A53D34DC71B8BC4E9`.

Crystallized Fel now upgrades the selected legendary ring through its original item-use spell. [Ring infusion audit](draenor-ring-crystallized-fel-infusion-2026-12-27.md)

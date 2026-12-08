# Draenor Garrison Support beta quest 34213

The LegionCore database retains They Have My Son in quest sort -403. Arechron 77798 and Corki 77780 are unplaced level-one templates. The quest has no starter reference in the project data, no matching native objective rows in the extracted build 26972 data and no linked loot, vendor, or item offer for the Cage Key 109592. The 2014 preview includes the quest. A 6.1.2 Wowhead comment identifies it as beta content, and a 2016 API audit reports that quest ID absent from its 6.2.4 query. Together this supports treating the remaining local record as unreleased. The classifier still surfaces objective findings and defers to a real offer if one is added in the future.

Smash Blon'sky! 34217 appears in the same preview and API audit, and its local templates also lack a playable route. Those sources do not establish its release history as clearly as Corki's. Its audit findings remain open.

- [May 2014 Warlords quest preview](https://www.mmo-champion.com/content/?page=1491)
- [They Have My Son, contemporaneous comments](https://www.wowhead.com/quest%3D34213/they-have-my-son#comments)
- [2016 quest API review](https://www.wowhead.com/forums/topic/quest-wardrobe-not-updating-252275)

The audit tests passed all 16 cases, including exact quest and category matching, preservation of a real offer, and unchanged findings for 34217. The test recorded no new crash reports, appended database errors, warnings, or assertions. This change only affects the audit.

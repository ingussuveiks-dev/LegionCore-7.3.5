# Legacy starting items for two quests

| Quest | Available route in the Legion world | Historical starting item |
|---|---|---|
| 11196 Warlord of the Amani | Vol’jin 52924 offers and rewards the quest in Zul’Aman 568. The objective requires one Daakara 23863, who has a placement on that map. | 33102 Blood of Zul’jin came from the pre-4.1 raid. Patch 4.1 removed the drop while allowing retained copies to start the replacement quest. The 26972 item still points to 11196. [Patch history](https://warcraft.wiki.gg/wiki/Blood_of_Zul%27jin) |
| 29600 Snap Judgment | Zhang Yue 56802 offers and rewards the quest on map 870. The objective requires 16 Razorback Snappers 56832, with ten placements. | The 26972 item 73058 Mogu Pocket Lint points to 29600. The published quest data lists the item with no recorded location. [Item data](https://www.wowhead.com/mop-classic/item=73058/mogu-pocket-lint) [Quest location](https://pd.zroot.it/quests/29600) |

Both item-to-quest bindings were read from the matching Legion `ItemSparse.db2`. The current world returned zero sources for these IDs in creature loot, object loot, container loot, reference loot and vendor inventory. The source-data investigation classifies 33102 as historical and leaves the undocumented origin of 73058 recorded. Both ordinary quest routes already have the intended questgiver and targets. Player-controlled completion and item acceptance from a character that already owns one remain separate checks.

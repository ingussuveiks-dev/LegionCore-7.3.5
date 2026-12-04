# LegionBot queue state in player chat

The client displayed a `LegionBot … LFG state: 0` message for each bot after entering Black Rook Hold. The bot update loop used a player-facing system message to report numeric queue state changes. It now writes those changes at debug level under `scripts.custom.legionbot`.

`LegionBotAI.cpp` compiled in Release. The final linker map identifies the replacement `LegionBotAI.obj` and the Dungeon Finder party packet and group objects. A string scan of the linked binary confirmed that the debug format replaced the player-facing queue state format. The staged worldserver SHA-256 is `DA0FD8B8FAAB57C3B5B20DE38B99A44E8191E92FC4D6CF35CA9116405DBC2100`.

The user shut down both server processes before deployment at 12:54 local time. The canonical executable and linker map matched their staged SHA-256 values after deployment. The verified rollback pair and the client test's diagnostic baseline are in the ignored local investigation directory.

Verification for the live test workflow covered compilation, linking and binary inspection. The client chat check is pending.

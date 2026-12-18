# Boost tutorial airship PvE targets

The player reported that Rake and Shred were rejected with the client PvP-disabled message against Felblaze Infernal 112639 and Ambushing Fel Bat 111776 on the Alliance boost ship, map 1554. The same wave also spawns on Horde map 1557. Both creatures start with faction 2780. Its Legion DB2 flags are 0x821, so Creature initialization sets the PvP byte. The tutorial then changes the summons to faction 14, but `setFaction` only updates the faction field.

The tutorial now clears the inherited PvP byte when assigning faction 14 to its combat opponents, before the queued transport summon enters the map. This covers both ships and every opponent created through that path. The original creature templates, hostile faction, attack assignments, flying bat, player/PvP settings and kill-credit path are retained. The repair needs no SQL.

The pre-fix log shows a defender killed the infernal, the bat also died, and the player's departure reached the endpoint with a successful queue request. It does not record how the player overcame the client restriction. At that point the crash directory was empty and `DBErrors.log` remained 16,058 bytes.

The combined Release link map attributes the tutorial combat setup to the newly compiled `boost_experience.obj` and the separate Stormstrike fix to `Unit.obj`. The built SHA-256 is `5922F0936735AC880154B053A851C0095CA156C2295DC17A364C710FF17A0812`. Separate runtime and automated tests were skipped during user-led gameplay. Attacking both creatures with PvP disabled and the post-fix gameplay diagnostics remain pending a new wave on the updated server.

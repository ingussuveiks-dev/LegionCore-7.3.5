# Ashbringer scene and Balnazzar reveal

The player confirmed that Ashbringer appeared immediately, without the expected presentation or Balnazzar. Read-only data confirmed an owned carried copy in a saved bag while quest 38376 remained incomplete. At logout the worldserver recorded a non-deletable SpellEvent for 192145. The screenshot comparison at 11:06 shows the intended Balnazzar reveal. The video itself was inaccessible.

The installed 26972 spell 192145 uses aura 430 for scene 1087, with live package 1386. The prior storage path treated cast acceptance as delivery. It depended on one implicit area cast to publish the scene to the player and hit the hidden boss. The callback now requires the existing receipt for the actual owned weapon and original quest attempt, the original instance and nearby authored Balnazzar. It applies the existing scene aura directly to the player and only invokes the boss's existing reveal handler after the server records scene publication. This avoids creating the extra area SpellEvent. It does not award script-event credit or bypass the actual inventory/equip path.

The combined Release link succeeded. Client scene playback, boss appearance, domination, quest return and disappearance of the logout diagnostic remain unverified. Separate network diagnostics included two quest queries deferred during login and a later instance-connection timeout after five attempts. No new DBErrors entries or crash reports were found. Network diagnostics were retained for separate investigation.

The production executable was deployed offline with SHA-256 81690AD4612FAC855E81DA4FD2EBD7DBEF2923CBD64569FC4976C3D03ED82A10. The two paired migrations were applied and read back against the configured World schema. The startup and client replay are pending.

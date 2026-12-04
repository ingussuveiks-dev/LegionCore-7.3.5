# Black Rook Hold entrance visual

The public entrance at Black Rook Hold has one nearby portal visual, spawn 59952 and template 252248 on map 1220. Its database row required phase 20002. The world phase definitions provide no grant for that phase, and the equivalent public spawns of the same portal template use the base phase. The player's screenshot showed the entrance without the visual.

The data migration restores the base phase for that specific spawn on map 1220 in area 7659. Verification covered the phase definitions and equivalent portal spawns. At the next startup the world updater recorded the migration as `RELEASED` and the live spawn row had the base phase. The client rendering check is pending.

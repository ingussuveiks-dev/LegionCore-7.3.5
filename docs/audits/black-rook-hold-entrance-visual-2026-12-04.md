# Black Rook Hold entrance visual

The public entrance at Black Rook Hold has one nearby portal visual, spawn 59952 and template 252248 on map 1220. Its database row required phase 20002. The world phase definitions provide no grant for that phase, and the equivalent public spawns of the same portal template use the base phase. The player's screenshot showed the entrance without the visual.

The first migration restored the base phase for that specific spawn on map 1220 in area 7659. The world updater recorded it as `RELEASED`. The user subsequently walked into Black Rook Hold Heroic and confirmed that the entry worked while the violet visual remained absent.

Spawn 59952 was also registered to event 108, Star Hunter Watch Point (Alliance). At the time of the report the event was outside its six-hour active interval. The spawn loader only adds an event-owned object to the world grid while its event is active. The follow-up migration removes this exact registration from the entrance visual. The live predicate matched one registration out of 61 for this event.

The world updater subsequently recorded the follow-up migration as `RELEASED`. The live entrance row remained in the base phase and had zero event registrations. At 13:37 the user confirmed the violet entrance effect in the client and provided a screenshot while event 108 was still outside its active interval. The verification window had zero appended server warnings, errors or assertions. `DBErrors.log` remained at 6,021 bytes, and the crash inventory matched. The hash-verified server log segment is retained under ignored `build-extractors/bin/Release/fixed/black-rook-hold-entrance-2026-12-04/`.

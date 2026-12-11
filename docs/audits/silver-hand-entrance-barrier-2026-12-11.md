# The Silver Hand entrance barrier

## Stage 2 progression

The client reported 0/1 at the crypt entrance, with no gossip from Travard and an invisible obstruction. The supplied gameplay frames show the purple barrier still present after the entrance Masterless Faceless One dies at 5:09 and gone when Stage 3 begins at 5:12. The quest guide describes the entrance fight in Stage 2 and the following crypt fight in Stage 3. Only the supplied video frames and player description were reviewed. [Quest walkthrough](https://www.wowhead.com/quest=42120/the-silver-hand)

The entrance gossip is consumed when Travard starts 10993804. The first crypt barrier is gameobject 251349, spawn 134273 in phase 5738. Spawn 136650 at the same entrance belongs to phase 5737. The actual last waypoint of 10993804 at 2014.16, 2337.87, 75.2089 lies on the approach side of spawn 134273. The waypoint generator uses the stored spline points directly. A chase occupies the active movement slot and can suspend the route while its old target remains in world. Its lost-target branch stops movement and returns without expiring that chase. Travard's evade override deliberately leaves the stage and movement untouched. The production log did not record a rejected 50766 or an eligible-participant failure. The movement slot at the moment of the user's stall was not captured.

After selecting a combat target, Travard can now expire a stale active chase when his actual accepted 10993804 is still waiting in the idle slot. Live combat targets and higher-priority movement retain control. The original waypoint receipt and native 50766 still determine when Stage 3 starts. On acknowledgement, the scripted opening changes only spawn 134273 to the open door state and hides it using the existing phase transition. The instance restores the open state if that spawn reloads after the native transition.

## Validation and deployment

Both modified translation units compiled in Release. The staged final link uses the patched scripts archive with one member for each modified translation unit and the canonical game archive. The deployed world executable matches the staged SHA-256 `C844DBAC058F748DB61A3F417B141B76D049083EAD34D7ADD4E16E51955BF1BC`. Backups of the previous executable and link map were verified before promotion while both game-server processes were stopped. The inspected crash directory was empty. Existing DBErrors were retained. No character or scenario state was edited.

The active client workflow deferred standalone native, regression and startup tests. The client must still confirm that Travard resumes after the entrance fight, the barrier releases and *Keeper's Rest* begins. The exact barrier strike animation remains unidentified.

## Purple wall

The matching client supplies self auras 200181 (*Shadow Wall*) and 204891 (*Cosmetic - Shadow Wall Flame*). Travard already removed both during the opening. The phase-5738 visual actor 106094, spawn 361932, lies beside the first blocker and had neither a spawn addon nor inherited auras. The migration initializes these two auras only on that spawn and preserves any pre-existing addon fields and unrelated auras. MySQL prepared the migration statement successfully without executing it. The canonical world updater is enabled. Rendering and disappearance after the opening remain part of the client retest.

# Nothing Remains

The existing faction quests 38258 and 38573 both work from the upper Iron Docks to the player's own tier-three garrison. The native checks used the actual Roark placement, required the previous blueprint quest reward, cast the Garrison Hearthstone spell 171253, acknowledged its pending map transfer, and verified arrival in the owning player's garrison.

King Varian Wrynn and Vol'jin awarded the actual report and then accepted All Hands on Deck. The check rejected the construction quest before the report was delivered. It passed with both the original and the current canonical final-link inputs. The server and world data needed no repair for this handoff. The client Hearthstone presentation and the subsequent shipyard construction remain separate checks.

The first isolated probe reached both rewards, then failed while releasing a fixture instance save. Explicitly unbinding the temporary player and unloading its instance save resolved that shutdown fault. Both repeated checks exited 0 without new crashes, warnings, assertions, or database errors. The isolated fixture had no remaining instance bindings after four synthetic reward receipts were removed.

The 52-file archive at `build-extractors/bin/Release/fixed/2026-12-20-draenor-shipwright-nothing-remains/` has manifest SHA-256 `56B8CDE6069DE04D9D578FFD47496485907402D8B66A84F554BFED0DE9E0BD11`. Cleanup removed three temporary build files totaling 65,283,151 bytes. The tested canonical executable and the mixed runtime DBErrors log were preserved byte for byte.

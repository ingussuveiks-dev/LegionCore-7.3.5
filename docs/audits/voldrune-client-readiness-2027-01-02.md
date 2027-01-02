# Flamebringer client test readiness

The installed Legion client opened a separate World of Warcraft window and displayed the 7.3.5.26972 Release x64 login screen. The isolated worldserver and bnetserver reached readiness on loopback with the canonical Release executables, copies of the live world and hotfix data, and private login and character schemas. The data copy contained the released Flamebringer boarding and Torvald combat fixes.

The private realm had two new level-75 test characters with quests 12255 and 12259 already accepted near the original chained Flamebringer. The fixture used its own temporary account and used neither the player's account nor character data. The test stopped at the manual sign-in checkpoint. No character entered the world, so boarding, flight, Torvald's death and both turn-ins remain pending in the client. The prior server-side results are recorded separately. [Boarding](voldrune-flamebringer-2027-01-01.md) · [Combat and turn-in](voldrune-torvald-combat-2027-01-02.md)

The client closed through Quit. The two game servers and temporary MariaDB shut down with exit code 0. No new crash reports, server warnings, assertions, or database errors appeared. The installed client configuration and canonical game server binaries matched their pre-test hashes after cleanup.

The verified readiness evidence is in `build-extractors/bin/Release/fixed/2027-01-02-voldrune-client-readiness/`. Its manifest SHA-256 is `764D9D4A224611B330E4DFC17E7F9230777A26FE29F7D69E4775BB004F49DCE2`. Cleanup removed three superseded October rollback executables totaling 195,400,192 bytes. It also retired 3,147,297,544 bytes of temporary client copies, exports and scratch database files, including the temporary login file.

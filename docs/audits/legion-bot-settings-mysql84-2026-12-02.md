# Legion bot settings on MySQL 8.4

The first Legion bot settings access ran three MariaDB-style `ALTER TABLE ... ADD COLUMN IF NOT EXISTS` statements even on a current schema. MySQL 8.4.13 rejected the syntax with error 1064. The world server could reach readiness before any bot settings were read.

The bot settings loader now reads the columns from the selected character schema, adds only missing optional columns, and checks the resulting schema before loading a player's settings. Older settings rows keep their values. If schema initialization fails, the loader can retry, bot settings commands report the failure, and those commands cannot overwrite stored settings with defaults.

`Test-LegionBotSettingsSchema.ps1` exercised the SQL from the C++ source on isolated MySQL 8.4.13 and MariaDB 11.4.9 instances. A new table and all eight combinations of existing optional columns passed on each engine. Coverage includes legacy row preservation, defaults for missing columns, updates to existing rows, and repeated schema initialization. Both engines shut down normally with no new crash reports.

The first compiled build also included the in-progress Drakkensryd script from `f56673109`. Its missing database assignment produced a startup error. The raw socket probe in that run also logged connection resets as the probe disconnected. Those diagnostics are retained separately. The release candidate uses the Storm Peaks translation unit from the deployed baseline `8534eca44` and the newly compiled bot settings changes. Final-link receipts and executable strings verify those inputs.

The candidate and the installed `build-extractors/bin/Release/worldserver.exe` each reached readiness on the isolated MySQL 8.4.13 restore and exited normally. Both runs had empty game stderr, no new DBErrors entries, and no new crash reports. The installed binary SHA-256 is `3BAB856706433373DC9308E09A8B69D8C0F79F73310F0ED1C034C4DC16F009B8`. The Wampserver configuration and production databases stayed in service on their existing versions.

The verified diagnostics and previous executable and map are under ignored local `build-extractors/bin/Release/fixed/legion-bot-settings-mysql84-2026-12-02/`. The automatic execution review blocked the proposed temporary build and isolated database cleanup. The task-owned processes stopped, and the temporary files remain available locally.

The existing character and hotfix database update ledgers already record the two earlier MariaDB-style migrations as released. This check covers the current database copies. A fresh MySQL 8.4 installation still needs separate verification of its historical SQL migrations.

The Legion 7.3.5 client entered the world on the isolated MySQL 8.4 restore. The normal Legion bot console command for the online character added four real player bots, and the dismiss command removed all four. Server receipts confirmed entry and dismissal. The bot settings statements logged no errors, and the world, login, and MySQL processes exited normally without a new crash report. This run covers client login and manual bot lifecycle. Queue, combat, and full dungeon traversal remain separate checks.

Game diagnostics retained the previously recorded creature 120144 SmartAI error. The current world data links RESET event 1 to health event 2, which is not a LINK event. The client also sent `CMSG_SET_INSERT_ITEMS_LEFT_TO_RIGHT`, registered as unhandled in the Legion core. Both diagnostics remain open outside the bot settings repair. The client test files remain in the local test profile under `runs/Legion-20261202-164027-b406ac`.

The MoP 5.4.8 client also entered the world on the isolated MySQL 8.4 restore. The world, login, and MySQL processes exited normally, with empty DBErrors and game stderr and no new crash reports. The evidence is in `runs/MoP-20261202-164337-11663f` in the same local test profile. The production Wampserver services were outside both client tests.

# Impatience prayer book cleanup

Quest `27488` uses the real knelt opening `6478` for Open Prayer Book `205537`. Its loot entry `34714` yielded the one quest-only item `61318`. The quest lacked item-drop metadata for native abandonment cleanup. The counterfactual collected the genuine book, abandoned through the quest packet handler, and still had one book in inventory.

Migration `2026_12_01_16_impatience_prayer_book.sql` registers `61318` with amount one on the existing quest. The original objective, lock, object, chance and quest-only loot remain in use. The normal inventory cleanup now removes the book on abandonment. The native reward path combines the identical item objective and drop into a single removal.

After the repair, the Alliance probe looted the book, abandoned the quest and verified zero remaining books and no active item eligibility. On acceptance again the quest was incomplete until the player opened and looted the original object a second time. Tarenar accepted the book and consumed it at reward. Both factions completed the retained Eastwall chain, native private ride and Northpass follow-up. The diagnostic wrapper and captured stdout recorded no new crash, warning or database error. Client visibility remains a separate check for the static book.

The data-only migration is `RELEASED`. The same canonical `worldserver.exe` SHA-256 `173CE7513775C449BB17813C206CF259F3770DD52BADB0C1A2464EEB64F49CFA` started and shut down cleanly under task-owned PID `9792`. The private fixture PID `29772` also exited normally. The 55-file archive is `build-extractors/bin/Release/fixed/2026-12-01-impatience-prayer-book/`. Its manifest SHA-256 is `AC7EC561EC4A53E4691867AA1B9340016F5F8DD1385E0D647D992EA97E6DAE72`.

# The Firstborn Rises 42484

Thassarian 107554 Durotar atskaņo 2314, kad spēlētājs pieņem kvestu. Īstā darbība `213614 → 213633` izsauc transportu 107597 ar Nazgrim 107602 sēdeklī 0, publicē dialogu 2315 un dod ieskaiti 107719 caur 213679. Abi dialogi jau bija darba datos. Izsaukumi izmanto `SMART_ACTION_SUMMON_CONVERSATION`.

Dialoga 2315 aktieru ilgumi bija `5608 + 5608` ms. Kopā ar servera 5000 ms rezervi saruna beidzās pie 16216 ms. Tās pēdējā replika 4891 sākas pie 35562 ms, un transportu kopā ar pasažieri sāka noņemt jau pēc 30000 ms. No 26972 `ConversationLine`, `BroadcastText`, `SoundKit` un klienta CASC datiem pārbaudīti visi seši balss faili. Pēdējās replikas `FileDataID` 1416857 Vorbis straume satur 109482 paraugus pie 22050 Hz. Tās 4966 ms, sākuma nobīde 35562 ms un papildu 1000 ms dod sarunas ilgumu 41528 ms.

Migrācija 31 piešķir 41528 ms pirmā aktiera ilguma rindai un nulli otrajai. Serveris publicē 46528 ms termiņu. Transporta pazušanu pārbīda uz to pašu termiņu, pēc kura parastā transporta noņemšana iztīra arī Nazgrim. Piecas fināla replikas saglabā esošos sākuma laikus un runātājus. Kvesta ieskaiti joprojām dod sākotnējā burvestība.

Pārbaude `NativeNazgrimGrave.cpp` ielādē īsto Thassarian izvietojumu, abas sarunas, transporta sēdekļa datus un SmartAI rindas. Tā pārbauda abus dialogus, īsto Nazgrim sēdeklī, ieskaiti, darbības pogas pieejamību un aktieru pazušanu gan Alliance Human, gan Horde Orc. Režīms `NAZGRIM_DIALOGUE_BASELINE=1` ar sākotnējiem datiem reproducē priekšlaicīgo termiņu. Pārbaudītā migrācija ir atkārtoti izpildāma.

Migrācija piemērota darba MySQL. Atkārtoti nolasīti ilgumi `41528`, `0` un `46528`. Gan izolētā pārbaude, gan izvietošana pagāja bez jaunām avārijām, kļūdām vai brīdinājumiem. Kanoniskie izpildfaili palika izslēgti. `DBErrors.log` saglabāja 6256 baitus, un aktīvajā avāriju direktorijā nebija failu. Testa MariaDB korekti aizvērās ar kodu 0.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-07-nazgrim-dialogue/` pārbaudītas 134 failu kontrolsummas. Manifesta SHA-256 ir `68202EC1E75895F0A90F295BA4F1D6B1D087B9C5D96F8B79290683DFB27D60F3`. Dzēsti 14 pārģenerējami testa faili, atbrīvojot 202 699 475 baitus.

Atvērta sarunas un balss atskaņošana klientā un vēsturiskie atgriešanās vārti. *Return of the Four Horsemen* 42449 ceļš ved uz Durotar. [The Firstborn Rises norise](https://warcraft.wiki.gg/wiki/The_Firstborn_Rises) [Return of the Four Horsemen norise](https://warcraft.wiki.gg/wiki/Return_of_the_Four_Horsemen)

# The Firstborn Rises 42484

Thassarian 107554 Durotar atskaņo 2314, kad spēlētājs pieņem kvestu. Īstā darbība `213614 → 213633` izsauc transportu 107597 ar Nazgrim 107602 sēdeklī 0, publicē dialogu 2315 un dod ieskaiti 107719 caur 213679. Abi dialogi jau bija darba datos. Izsaukumi izmanto `SMART_ACTION_SUMMON_CONVERSATION`.

Dialoga 2315 aktieru ilgumi bija `5608 + 5608` ms. Kopā ar servera 5000 ms rezervi saruna beidzās pie 16216 ms. Tās pēdējā replika 4891 sākas pie 35562 ms, un transportu kopā ar pasažieri sāka noņemt jau pēc 30000 ms. No 26972 `ConversationLine`, `BroadcastText`, `SoundKit` un klienta CASC datiem pārbaudīti visi seši balss faili. Pēdējās replikas `FileDataID` 1416857 Vorbis straume satur 109482 paraugus pie 22050 Hz. Tās 4966 ms, sākuma nobīde 35562 ms un papildu 1000 ms dod sarunas ilgumu 41528 ms.

Migrācija 31 piešķir 41528 ms pirmā aktiera ilguma rindai un nulli otrajai. Serveris publicē 46528 ms termiņu. Transporta pazušanu pārbīda uz to pašu termiņu, pēc kura parastā transporta noņemšana iztīra arī Nazgrim. Piecas fināla replikas saglabā esošos sākuma laikus un runātājus. Kvesta ieskaiti joprojām dod sākotnējā burvestība.

Pārbaude `NativeNazgrimGrave.cpp` ielādē īsto Thassarian izvietojumu, abas sarunas, transporta sēdekļa datus un SmartAI rindas. Tā pārbauda abus dialogus, īsto Nazgrim sēdeklī, ieskaiti, darbības pogas pieejamību un aktieru pazušanu gan Alliance Human, gan Horde Orc. Režīms `NAZGRIM_DIALOGUE_BASELINE=1` ar sākotnējiem datiem reproducē priekšlaicīgo termiņu. Pārbaudītā migrācija ir atkārtoti izpildāma.

Migrācija piemērota darba MySQL. Atkārtoti nolasīti ilgumi `41528`, `0` un `46528`. Gan izolētā pārbaude, gan izvietošana pagāja bez jaunām avārijām, kļūdām vai brīdinājumiem. Kanoniskie izpildfaili palika izslēgti. `DBErrors.log` saglabāja 6256 baitus, un aktīvajā avāriju direktorijā nebija failu. Testa MariaDB korekti aizvērās ar kodu 0.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-07-nazgrim-dialogue/` pārbaudītas 134 failu kontrolsummas. Manifesta SHA-256 ir `68202EC1E75895F0A90F295BA4F1D6B1D087B9C5D96F8B79290683DFB27D60F3`. Dzēsti 14 pārģenerējami testa faili, atbrīvojot 202 699 475 baitus.

## Atgriešanās Acherus

26972 burvestība 220016 izveido objektu 252392, kura sākotnējā mijiedarbības burvestība ir 52751. Burvestības katalogā Durotar Nazgrim 107602 ir viens no tās lietotājiem. Vēsturiskajā norisē viņš izsauc vārtus savas pēdējās replikas laikā. Migrācija 32 sāk parasto metienu, kad sākas 4890 pie 28556 ms. Esošais transporta sēdeklis sākotnēji noraidīja šo metienu. Atļauja attiecas uz īsto Nazgrim sēdeklī 0, transportu no 213633 un tā Death Knight īpašnieku ar aktīvu, pabeigtu 42484 un faktisko 107719 ieskaiti. [Death Gate kataloga dati](https://www.wowhead.com/spell=220016/death-gate) [The Firstborn Rises norise](https://warcraft.wiki.gg/wiki/Quest:The_Firstborn_Rises)

Vārti pirms publicēšanas tiek piesaistīti spēlētāja pieņemtajam kvestam. Mijiedarbība pārbauda īpašnieku, ieskaiti, kvesta slotu, fāzi, attālumu un redzamības līniju. Sākotnējā burvestību ķēde ved uz Acherus pēc spēlētāja klikšķa. Kvesta pamešana iztīra vārtus. *Return of the Four Horsemen* 42449 ceļš ved uz Durotar. [Return of the Four Horsemen norise](https://warcraft.wiki.gg/wiki/Return_of_the_Four_Horsemen)

`NAZGRIM_GATE_BASELINE=1` ar veco izpildkodu un datiem reproducēja finālu bez vārtiem abām frakcijām. Starppārbaude ar pievienoto AI rindu atklāja sēdekļa atteikumu `SPELL_FAILED_DONT_REPORT`. Gala pārbaude abām frakcijām novēroja parasto metiena sākumu, vienus personīgus vārtus, atteikumu nepareizā fāzē, ārpus attāluma un citam Death Knight ar savu pabeigtu kvestu. Īstā objekta lietošanas pakete izveidoja pārejas pieprasījumu uz Acherus kartē 1220 pie `-1444.03, 1158.03, 275.26`. Ieskaite palika viena. Pārbaudīta arī vārtu redzamība, sadursme un iztīrīšana pēc kvesta pamešanas. Klientā vēl nav pārbaudīta saruna, Nazgrim kustība un pārejas ielāde.

Kanoniskajā `worldserver.exe` pārbaudīta metiena atļauja, objekta izveide, pieņemtā kvesta piesaiste, sadursme un klikšķa nosacījumi. SHA-256 `E74810856B7E137C66B403CC2C49576773EDD8C41981AEC5C50BB805A9E5D50C`. Migrāciju izolētajos datos piemēroja divreiz un pēc pārbaudes atjaunoja sākuma vērtības. Darba MySQL atkārtoti nolasīja vienu 107602 SmartAI metiena rindu un saglabātu 41528 ms dialogu. Abas darba programmas palika izslēgtas, privātā MariaDB aizvērās ar kodu 0. Gala pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. Esošais jauktais 6256 baitu `DBErrors.log` palika saglabāts.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-07-nazgrim-death-gate/` pārbaudītas 134 failu kontrolsummas. Manifesta SHA-256 `019193C5E6BDF8A0808121454B15A9D7DAF5B9E16DC84EDFD86FB0D36768DB33`. Noņemti 12 pārģenerējami faili, atbrīvojot 1 169 785 074 baitus. Iepriekšējais izpildfails, saišu karte un statiskā bibliotēka saglabāti `.codex/four-horsemen-gate-2026-12-07/rollback/`.

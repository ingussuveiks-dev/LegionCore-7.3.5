# Clear the Skies 42151

## Rotācija un ieskaite

2017. gada 14. aprīļa pasaules uzdevumu arhīvā ir rinda `(42151,86400,11624,1,21737)`. Legion 7.3.5.26972 izteiksme 19341 gaida `11624 = 1`. Apgabalu grupā 4487 ietilpst Felsoul Hold 7844, kur darba datos ir 48 *Sinister Shrieker* 101900 bez papildu fāzes prasības. Kvestam vajag divpadsmit ieskaites. Atjaunota tikai trūkstošā 24 stundu rotācijas rinda. [Legion kvesta apraksts](https://warcraft.wiki.gg/wiki/Clear_the_Skies)

## Servera pārbaude

Sākotnējos datos rotācijas izveidošana atgrieza tukšu rezultātu. Ar migrāciju serveris publicēja vēsturisko stāvokli un piedāvāja kvestu Felsoul Hold. Abām frakcijām tika pārbaudīti 110. līmeņa un *Uniting the Isles* nosacījumi. Ierašanās ārpus kvesta apgabala to nesāka. Alliance ieskaitīja divpadsmit tiešas nāves, Horde — divpadsmit mājdzīvnieka nāvējošos sitienus. Abas saņēma vienu rotācijas atlīdzību pēc divpadsmitās ieskaites. Atkārtota ieiešana atlīdzību neatkārtoja. Rotācijas izbeigšana noņēma uzdevumu un atgrieza stāvokli 11624 nullē. [Servera pārbaude](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `A53E1C8FF310EB50EAEEDDD3BD0A4B41FBCB6EE9`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Pēc pārbaudēm nebija jaunu servera kļūdu, brīdinājumu, avāriju vai `DBErrors.log` ierakstu.

## Atvērtā lielgabala pārbaude

Legion spēlētāju pieraksti apstiprina, ka ieskaiti dod arī tieša kauja. Lielgabala maršrutam darba datos ir 12 *Fel Cannon* 98862 ar transportlīdzekli 4434 un klikšķi 225477. *Abhorrent Artificer* 106339 laupījumā ir *Legion Ammunition* 141022. 26972 burvestība 225477 satur transportlīdzekļa vadības auru. *Fel Missile* 194541 uz palaišanas trajektorijas iedarbina 194557, kura efekts 165 nodara 100% no mērķa maksimālās dzīvības. Darba datos 98862 piešķirtās papildu burvestības ir 221332 un 224762, un klikšķim nav munīcijas nosacījuma rindas. Vēl jāpārbauda munīcijas prasība faktiskajā iekāpšanā, 194541 vadības joslas saite, trāpījums un sēdvietas īpašnieka ieskaite. Klienta kartes atzīme un pilna izspēle arī paliek pārbaudāma. [Tiešās kaujas un lielgabala apraksti](https://www.wowhead.com/quest%3D42151/clear-the-skies) · [Fel Missile](https://www.wowhead.com/spell%3D194557/fel-missile) · [Legion Ammunition](https://www.wowhead.com/item%3D141022/legion-ammunition)

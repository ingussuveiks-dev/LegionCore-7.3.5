# Flamebender’s Tome (36010) nedēļas laupījums

Darba datubāze apstiprināja, ka Flamebender Ka’graz (`76814`, vieta `501161`) dod vienu grāmatu `115493` visās četrās grūtības pakāpēs. Khadgars piedāvā kvestu pēc *Touch of the Kirin-Tor* nodošanas. Iepriekšējās būves pārbaudē pēc kvesta pieņemšanas un nedēļas ieskaites ielādes spēlētājs varēja saņemt grāmatu no atkārtotas uzvaras tajā pašā vai citā grūtības pakāpē. Tā pati Ka’graz ieskaite bloķēja rūnas. Vēsturiskās kvesta piezīmes apraksta grāmatas nepieejamību pēc jau iztērētas nedēļas iespējas. [Kvesta piezīmes](https://www.wowhead.com/quest=36010/flamebenders-tome)

Grāmata un rūnas tagad izmanto vienu Ka’graz nedēļas ieskaiti. Tiesīgie saņēmēji tiek noteikti cīņas beigās. Pilnu somu gadījumā sākotnējo līķi var atvērt atkārtoti, un saņemtā grāmata paliek piesaistīta konkrētajam spēlētājam. Datu migrācija nebija vajadzīga.

## Servera pārbaudes

- Normal, Heroic, Mythic un Raid Finder pārbaudīti spēlētāja un peta pēdējais sitiens, atsevišķs laupījums diviem tiesīgiem reida biedriem, grāmata kopā ar rūnām, atkārtota atvēršana pēc pilnām somām un nodošana Khadgaram. Vēls apmeklētājs ar aktīvu kvestu grāmatu nesaņēma.
- Reida dalībnieks, kas kvestu pieņēma pēc uzvaras, grāmatu nesaņēma no sākotnējā līķa. Nedēļas ieskaite saglabāta izolētajā datubāzē un ielādēta ar īsto pieslēgšanās vaicājumu. Atkārtota uzvara tajā pašā vai citā grūtības pakāpē grāmatu nedeva. Pēc atzīmētā nedēļas atiestatīšanas laika tā bija pieejama un nododama.
- Tajā pašā būvē atkārtoti izturēja *Heart of the Fury* un *Blackhand’s Secret* laupījuma pārbaudes. Iepriekšējās būves salīdzinājums un labotās būves testi noslēdzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa tēlu dati iztīrīti, un izolētā MariaDB beidza darbu ar kodu `0`.

Pārbaudes sākas pie reida bosiem. Pilnā cīņas gaita, Raid Finder rinda un laupījuma logs vēl jāpārbauda spēles klientā.

## Izvietošana un tīrīšana

Gala saitē izmantoti pārbūvēti `LootMgr.obj` un `Player.obj`. Izvietotajā binārajā failā apstiprināta grāmatas nedēļas pārbaude un piesaistītā priekšmeta saglabāšanas ceļš. Kanoniskā `worldserver.exe` SHA-256 ir `3D3154531FD7E28AD525FFC4F4C546A49B44581F1F5D51DD5905F247C4E3A26D`. Serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jauniem diagnostikas ierakstiem. Esošais jauktais `DBErrors.log` saglabāts.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-29-foundry-tome-lockout/` saglabāti 152 diagnostikas faili ar pārbaudītām kontrolsummām. Noņemti 15 pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 627 192 112 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie gala saites faili. Diagnostikas manifesta SHA-256 ir `BD70D3A8863500314DBABB180128863E3D928058C2DB6B85605F04F6583B01FC`. Dzēsto failu manifesta SHA-256 ir `5D1C7D059CF48EFEC19717C6F5AE275763E10768024B79CC26C02300E2BEBF21`.

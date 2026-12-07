# The Eye of Kilrogg 38274

## Eye Holder

Kartē 1464 saglabāti visi 26 Eye Holder 240570 izvietojumi. Veidnes `Data1=0` atvienoja jau esošo laupījuma tabulu. Atjaunota tās atslēga un prasība pēc aktīva kvesta. Saglabātie priekšmetu nosacījumi dod 122575, līdz somās ir piecas vadoņu acis, un nākamajā turētājā piedāvā 122574. Pirmajā posmā aktivizējas esošais `Summon Blood Spirit` 181626. Braknoth 91324 abām frakcijām piedāvā uzdevumu pēc 38272. [6.2 kampaņas secība](https://www.wow-pro.com/war-council/) · [Vadoņa acs un tās laupījuma avots](https://www.wowhead.com/ptr-2/item%3D122575/eye-of-a-bleeding-hollow-chieftain)

Kanoniskā personīgā laupījuma aizture konkrētajam turētājam tagad sākas pēc faktiskas acs ievietošanas somā. Iepriekš tukša atvēršana jau reģistrēja aizturi. Uzskaites tvērums ietver tikai izvietotus Eye Holder kartē 1464.

## Servera puses pārbaude

- Pirms labojuma īstais atvēršanas burvestības ceļš sasniedza turētāju ar laupījuma atslēgu 0. Starppārbaude ar piesaistītu laupījumu atklāja, ka spēlētājam bez kvesta tukša atvēršana liedza izmantot to pašu turētāju pēc kvesta pieņemšanas.
- Pēc labojuma divi vienas kartes spēlētāji ar atšķirīgām frakcijām pieņēma uzdevumu no Braknoth un no tiem pašiem sešiem turētājiem katrs saņēma piecas vadoņu acis un vienu Kilrogga aci. Nosacījums bez kvesta nepiešķīra priekšmetu vai aizturi un neizsauca sargu. Pirmajos piecos atvērumos izsaucās sargs, sestajā sargs neparādījās. Pilna soma neaizturēja turētāju, un pēc vietas atbrīvošanas tā paša priekšmeta paņemšana izdevās. Atkārtoti laupījuma pieprasījumi nepiešķīra otru priekšmetu. Rituāla mērķis palika atvērts.
- Regresijas avots ir `NativeEyeOfKilroggHolders.cpp`, un kopējā testa palaišanas slēdzis ir `-EyeOfKilroggHolders`. Šajā vidē pārbaude kompilēta ar portatīvo MSVC rīku ķēdi un palaista ar izolētu MariaDB datubāzi. Atkārtota migrācija saglabāja tos pašus ierakstus. Pēc regresijas datubāzē atjaunoti sākotnējie ieraksti, un izolētā MariaDB beidza darbu ar kodu 0.
- Darba MySQL reģistrēja `2026_12_07_09_eye_of_kilrogg_holders.sql` kā `RELEASED` ar SHA-1 `E15E7CA7B2CEB8BB55572B98883A1974BBC907E8`. Gala saite izmantoja aizvietotos `GameObject.obj` un `Player.obj` no pārbaudītās `game.lib`. Kanoniskā `worldserver.exe` SHA-256 ir `D18DDE8BC264BC091778B4400524E3B903E33BB4E4D3296D52B8E7566BA5293E`. Tas sasniedza gatavību un noslēdzās ar kodu 0. Pēc labojuma pārbaudēm nebija jaunu avāriju, servera brīdinājumu vai kļūdu. Esošais jauktais `DBErrors.log` palika 6 134 baitus garš.
- Diagnostika un izvietošanas pārbaudes saglabātas ignorētajā `build-extractors/bin/Release/fixed/2026-12-07-eye-of-kilrogg-holders/`. Arhīva `sha256.json` SHA-256 ir `0786508A4AC957A2F661255F7E039E6DADB1AE868640DBEA3EC5053A62C98E11`. `cleanup.json` uzskaita 1 128 045 960 baitus noņemto pagaidu būves failu. Saglabāta viena iepriekšējā izpildfaila, saišu kartes un bibliotēkas kopija atcelšanai.

## Rituāls un nodošana

Oriģinālais rituāla objekts 241611 izvietots kartē 1464 ar fāzi 2032. Tas pats veidnes ID izmantots arī kartē 1774. Kartes 1464 objekts lieto 189037, kas pēc četrām sekundēm izsauc 188440. Klienta 26972 datos 188440 satur notikumu 44281, kuram darba serverī nav atbilstošas darbības. Dati satur arī 181680, kas savieno divas `Visions of Kilrogg` auras, kā arī Gul’dan darbību sarakstu 9154200, 91475 un Ariok 182942. Vēl jāpārbauda sasaistes un izsaukumu dzīves cikls, tostarp privātums, atkārtota sākšana un kaujas ieskaite ar mājdzīvnieku. Faktiskā aina, kauja un nodošana klientā paliek atvērtas. [Rituāla secība](https://warcraft.wiki.gg/wiki/The_Eye_of_Kilrogg) · [188440 burvestības dati](https://www.wowhead.com/spell%3D188440/visions-of-kilrogg)

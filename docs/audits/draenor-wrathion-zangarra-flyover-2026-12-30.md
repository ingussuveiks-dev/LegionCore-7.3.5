# Wrathion pārlidojums Zangarrā — 2026-12-30

*Cooking the Books* `39003` izmanto sākotnējo Wrathion mazuli `94123`. Zangarras ārējais trigeris `10126` rāda privātu pārlidojumu abām frakcijām ar aktīvu kvestu pirms grāmatu nodošanas. Arī ielidošana trigera rādiusā var sākt pārlidojumu. Kvesta ierašanās ieskaitei joprojām vajadzīgs esošais nosacījums par ierašanos pa zemi. [Iepriekšējais kvesta audits](draenor-cooking-the-books-2026-12-20.md)

Vietējie 7.3.5 dati apstiprināja tēla veidni, ārējā trigera novietojumu un tā 20 jardu rādiusu, iekšējo trigeri `10193` un pastkastes `231824/126384` vietu. Pārbaudītajos vietējās datubāzes ierakstos, DB2 ainās, trajektorijās un TrinityCore arhīvu rindās netika atrasta šā tēla oriģinālā lidojuma punktu secība. Maršruts rekonstruēts no ēkas un pastkastes novietojuma un laikabiedru aprakstītā apļa. Izmantots esošais spēles modelis. [Wrathion tēla ieraksts](https://www.wowhead.com/npc=94123/wrathion) [Kvesta laikabiedru piezīmes](https://www.wowhead.com/quest=39003/cooking-the-books#comments) [Papildu novērojums](https://ptr.wowdb.com/quests/39003-cooking-the-books#comments)

## Servera pārbaudes

- Iepriekšējais būvējums ar izlaistajiem kvesta datiem abām frakcijām atkārtoja trūkstošo pārlidojumu. Salabotais izsauca vienu neuzbrūkošu, neizvēlamu tēlu, kas piesaistīts spēlētājam un viņa aktīvajam kvesta mēģinājumam. Turpat atkārtots trigera signāls nepārstartēja kustību. Attāls pieprasījums neko neiedarbināja. Horde pārbaudē simulēta ielidošana, kas iedarbināja pārlidojumu pirms ierašanās ieskaites uz zemes.
- Pirmais maršruts sadūrās ar kartes ģeometriju pēc pastkastes. Platākais maršruts izmantots gala pārbaudē. Serveris pārvietoja aktieri ar reāliem splaina atjauninājumiem un šūnu pārvietošanu, pārbaudot lidojuma posmus pret 7.3.5 VMap ģeometriju. Abos maršruta testos aktieris pārlidoja pastkasti, šķērsoja torņa aizmuguri un sasniedza tālāko punktu. Pabeigšanu atzīmē pēc faktiskās nokļūšanas galapunktā, ņemot vērā atlikto pārvietošanu starp šūnām.
- Aiziešana pirms galapunkta izņēma aktieri. Atgriešanās ārējā trigerī sāka jaunu pārlidojumu. Pilns pārlidojums tajā pašā aktīvajā sesijā vairs neatkārtojās. Pēc kvesta atmešanas un atkārtotas pieņemšanas parādījās jauns aktieris. Grāmatu nodošana pārtrauca vēl nepabeigtu pārlidojumu. Pārlidojuma atzīme ir sesijas līmenī, tādēļ pirms grāmatu nodošanas jauna pieslēgšanās var ļaut pārlidojumu redzēt vēlreiz.
- Abas esošās kvesta pārbaudes izgāja no Khadgara doku piedāvājuma līdz piecām grāmatām, Cordana atkāpšanās ieskaitei pēc spēlētāja vai peta sitiena un atlīdzībai dokos. Darba binārajā pārbaudē apstiprināta jaunā ārējā trigera piesaiste, nošķirtais aktieris un splains, kā arī esošā Felblind apstrāde.

## Izvietošana

Kamēr serveris bija apturēts, izvietots `worldserver.exe` ar SHA-256 `FD80E1381B10BFDCFF269E1DECDB1A0346F295BC7F470DE193010407A76E4E78`. Galīgajā saitē izmantots pārbūvētais `zone_talador.obj` ar SHA-256 `EE8C95FE92702FA30CA53E87C9F0FF70D0B235EC7A39DC3D495A0B8C20A43935`. Izvietošanai pietika ar izpildfailu un atbilstošo saišu karti.

Izvietotais serveris sasniedza gatavību un korekti beidza darbu ar izejas kodu `0`. Gala pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju, assert ziņojumu vai ierakstu `DBErrors.log`. Privātajā datubāzē iztīrīti seši testa atlīdzību ieraksti pēc salīdzinājuma būves un seši pēc gala pārbaudes. Izolētā datubāze korekti apstājās.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-wrathion` pārbaudītas 234 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `7330033C931F60CD64B49A6607A8B11B3B53C11BD6CE6A06121568415058C0F8`. Izdzēstas 12 liekas būves un aizstātas atjaunošanas kopijas datnes, kopā 528 768 253 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `C8B08E8CA81701D1B5DDE8AC4EE1BF7A32F12D447A4A1CFE81BDB90F882A5C95`. Divas jaunākās atjaunošanas kopijas, izvietotā būve un pārbaudītās sasaistes ievades saglabātas ar atbilstošām kontrolsummām.

Spēles klientā vēl jāpārbauda redzamība, animācija, precīzs lidojuma izskats un novērojums, atkārtoti pieslēdzoties. Pilna oriģinālā maršruta ieraksts nebija pieejams.

# Befriending Giants piedāvājums (14377)

Darba dati ļāva pieņemt abus Greely savākšanas kvestus un *Befriending Giants* bez iepriekšējām atlīdzībām. Atjaunoti pieņemšanas nosacījumi. *Mysterious Azsharite* `14370` un *A Gigantic Snack* `14371` atveras pēc *Segmentation Fault: Core Dumped* `14310` atlīdzības. *Befriending Giants* atveras, kad Greely pieņēmusi gan azšarīta paraugus, gan Mistwing liemeņus. Secību apstiprina abu kvestu apraksti un Dienvidu raķešceļa kvestu pārskats. [Southern Rocketway Terminus kvesti](https://warcraft.wiki.gg/wiki/Azshara_quests/Southern_Rocketway_Terminus) · [Befriending Giants](https://warcraft.wiki.gg/wiki/Befriending_Giants)

## Servera pārbaudes

- `NativeAzsharaGreelyCollections.cpp` sākotnējā pārbaudē abi savākšanas uzdevumi un `14377` bija pieņemami bez iepriekšējo kvestu atlīdzībām. Pēc migrācijas abi savākšanas uzdevumi bija slēgti līdz kodola atlīdzības ierakstam. Kodola nodošanas ieraksts tika uzstādīts tikai pēc sākotnējā atteikuma pārbaudes. Pašu kodola eskortu pārbauda atsevišķā zonde. [Kodola nodošanas pārbaude](azshara-fireliminator-2026-12-21.md)
- Ar īstām Greely kvestu paketēm pārbaudīts atteikums pēc kodola nodošanas vien, pēc paraugu atlīdzības vien un otrā testa tēla variantā pēc liemeņu atlīdzības vien. Pēc divām īstām nodošanām pārbaudītais tēls varēja pieņemt `14377` un saņēma vienu maltīti `49211`. Atmetot `14377`, parastā priekšmetu apstrāde izņēma maltīti. Gala zonde un privātā datubāze pabeidza darbu ar kodu `0`. Testa tēlu atlikumu nebija. Neradās jaunu servera brīdinājumu, kļūdu vai avāriju.
- Darba serveris ielādēja migrāciju `2026_12_21_99` ar statusu `RELEASED` un SHA-1 `DC290D22086D321FF9011F3C8E8FFC7057361C03`. Nolasījums apstiprināja četrus vajadzīgos atlīdzības nosacījumus. Darba serveris sasniedza gatavību un tiešā palaišanas pārbaudē izslēdzās ar kodu `0` bez jaunas kļūdu diagnostikas. Diagnostikas arhīva kontrolsummas glabājas savākšanas kvestu auditā. [Greely laupījuma audits](azshara-greely-collection-drops-2026-12-21.md)

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda, kad pie Greely parādās piedāvājumu marķieri, un maltītes saņemšana. Gormungan dialogs pieder nākamajam posmam.

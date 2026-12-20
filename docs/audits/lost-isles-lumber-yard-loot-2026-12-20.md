# Lost Isles rezerves daļu un siržu laupījums

| Kvests | Priekšmets | Serverī izmantotais avots |
| --- | --- | --- |
| 25201 The Ultimate Footbomb Uniform | 8 × 52530 Shredder Spare Parts | Lumber Yard lādes 202607 un 202608 |
| 25202 The Fastest Way to His Heart | 52531 Still-Beating Heart | Chip Endale 39363/343713 |
| 25243 She Loves Me, She Loves Me NOT! | 52559 Fickle Heart | Candy Cane 39426/242941 Slave Pits fāzē |

Pirmslabojuma pārbaudē pēc kvesta atmešanas somā palika daļēji savāktās rezerves daļas un abas sirdis no pabeigtiem, vēl nenodotiem kvestiem. Katrs priekšmets ir tikai viena kvesta priekšmeta mērķis, un visiem atrastajiem laupījuma ierakstiem nepieciešams aktīvais mērķis. Esošajai kvesta atmešanas apstrādei pievienoti trīs izņemšanas ieraksti ar katra mērķa daudzumu.

Servera regresija izmanto parastās pieņemšanas, laupījuma, atmešanas un atlīdzības paketes. Coach Crosscheck pārbaudē izmantotas deviņas īstas lādes, un Assistant Greely piedāvāja `25204` pēc abu Lumber Yard kvestu atlīdzības. Abas sirdis sākumā ieguva pēc spēlētāja pēdējā sitiena. Pēc atmešanas un atkārtotas pieņemšanas tās no jauna ieguva pēc īpašnieka mājdzīvnieka pēdējā sitiena. Izzy un Sassy pieņēma attiecīgo priekšmetu un piešķīra atlīdzību. Izolētajā pārbaudē iepriekšējo kvestu atlīdzības ir sākuma stāvoklis, un atkārtotiem cīņas mēģinājumiem izmantota servera pretinieka atjaunošana ar saglabātu laupījuma varbūtību. Izzy piedāvājuma pārbaude aptver abu Lumber Yard priekšnoteikumu grupu. [Servera regresija](../../tools/tests/NativeLostIslesLumberYardLoot.cpp)

Release izpildfaila SHA-256 ir `9A56B838C02250976B8A2F51E37247B2D2EEB0068C5788A6170C95900983223C`. Pārbaudītas trīs izņemšanas rindas gala sasaistē, iepriekšējais Rockin’ Powder servera scenārijs, ratiņu un raptora olas Release pārbaudes un 52 kataloga testi. Ievietotais darba serveris startēja un korekti izslēdzās ar kodu `0`. Avārijas, jauni servera brīdinājumi un papildinājumi `DBErrors.log` netika konstatēti. Sākotnējais mēģinājums apstājās pie Izzy piedāvājuma, jo testa sākuma stāvoklī bija izlaista viena no abu priekšnoteikumu atlīdzībām. Pēc tās pievienošanas atkārtota gan pirmslabojuma, gan labotā pārbaude.

Klienta izspēle, rezerves daļas no Shredder `39354`, pārējās lāžu vietas, grupu laupījums un abi alternatīvie nogalināšanas kvesti paliek atsevišķas pārbaudes. Katalogā izņemti trīs atmešanas pārbaudes kandidāti. Lāžu redzamības kandidāts `25201` paliek, jo katalogs aptver visas izvietojuma un laupījuma kombinācijas.

Arhīvā `fixed/2026-12-20-lost-isles-lumber-loot` saglabātas 108 diagnostikas datnes. Arhīva manifesta SHA-256 ir `4A45CF21BCE68BE89502698081527D2F38CF0938E7167B5D94F8E1285BA18504`. Atbrīvoti 620 373 652 baiti 14 pagaidu un vecākās atrites datnēs. Dzēšanas manifesta SHA-256 ir `F008650ED03101A93154B9BAC40140A12FB2D1A55A1CDDB9776B803E4138D11E`. Saglabāti divi jaunākie atrites pāri un gala sasaistes objektu faili.

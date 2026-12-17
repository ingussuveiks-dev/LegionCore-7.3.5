# Sākotnējo Uldum un Draenor saņēmēju atjaunošana

Septiņiem kvestiem bija saglabātas nodošanas saites, bet attiecīgie seši saņēmēji nebija novietoti. 22908 kvesta marķieri fiksē karti un X/Y koordinātas, un Legion 26972 kartes pārbaude noteica apgabalu un pareizo virsmu. Divas vietas nobīdītas par trim jardiem, lai NPC nepārklātos ar esošajiem aktoriem. Skata virzieni rekonstruēti pēc apkārtnes. Saglabātas esošās stāsta un frakciju saites. [Uldum migrācija](../../sql/updates/world/2026_12_17_05_uldum_quest_receivers.sql) · [Draenor migrācija](../../sql/updates/world/2026_12_17_06_draenor_campaign_receivers.sql) · [Draenor kvestu vēsturiskie maršruti](https://www.wow-pro.com/garrison-campaign/)

| Kvests | Atjaunotais saņēmējs | Pārbaudītais posms |
| --- | --- | --- |
| 27899 | Harrison Jones 46978, Obelisk of the Sun augšējā platforma | Pēc 27669 no Adarrah līdz atlīdzībai un 27900 pieņemšanai |
| 28198 | Salhet 46883, Ramkahen Legion Outpost | Pēc 27631 no Kamses līdz atlīdzībai un 28210 pieņemšanai |
| 34034 | Gazlowe 77928, Thunder Pass | Rokhan izsniedz 109747, Gazlowe saņem priekšmetu un piedāvā 34035 |
| 35837 | Jeanine Amrell 83051, Hidden Camp | No Bodrick Grey līdz atlīdzībai un 35838 pieņemšanai |
| 35861 un 35876 | Rexxar 77982, Darktide Roost | Alianses un Ordas uzdevumi no attiecīgajiem garnizona devējiem līdz atlīdzībai |
| 35988 | Archmage Khadgar 83823, Zangarra | Abu frakciju nodošana un 36157 pieņemšana |

[Izolētā servera pārbaude](../../tools/tests/NativeDeliveryReceivers.cpp) apstiprināja saņēmēju neesamību pirms migrācijas un astoņus sekmīgus ceļus pēc migrācijas. Izmantotas īstās pieņemšanas un atlīdzības paketes, pārbaudīts pareizais apgabals, augstums, fāzes pieejamība, agras nodošanas liegums pie devēja un 34034 priekšmeta patēriņš. Norādītie priekšnosacījumu atlīdzību stāvokļi sagatavoti, un tēli pārvietoti starp kartēm testa rīkā. Divas sākotnējas testa avārijas bija testa kartes veida un lokālo karšu objektu steka izmēra dēļ. Gala tests izmanto GarrisonMap un izvieto testā lietotās kartes dinamiskajā atmiņā. Spēles klienta ceļi paliek pārbaudāmi atsevišķi.

Abas migrācijas divreiz palaistas izolētajā datubāzē. Dzīvajā MySQL pārbaudīti seši GUID. Migrācija 05 ir RELEASED ar SHA-1 D9E5B57B1AED06975929DC632E27DD487843A416 un migrācija 06 ar SHA-1 53CE562C6A0CD946338B69571360CD45A884325D. Darba process 23760 sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Darba faila SHA-256 ir 701200F744AD75E0C4B515A73A650E405083AF00FFA9F9102108DC77A8AD9F53.

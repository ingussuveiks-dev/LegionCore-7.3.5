# Essence for the Engines (10224)

Chief Engineer Trep 19709 pēc *Report to Engineering* 10225 pieprasa septiņas *Mana Wraith Essence* 28527. Visām 37 Mana Wraith 18864 darba datu vietām precīzi sakrīt koordinātas ar vietējā TDB 735.00 world arhīva izvietojumiem. Arhīvā tām nav atsevišķas fāzes. Darba datos fāze 5001 paslēpa radījumus no kvesta spēlētāja. Mana Wraith laupījuma iespēja bija 32,8936%, un ļoti reti esenci deva arī Disembodied Vindicator un Sundered Rumbler.

Migrācija `2026_12_22_22_mana_wraith_essence.sql` atjauno visu 37 izvietojumu normālo fāzi, arhīvā rakstīto 80% iespēju pie Mana Wraith un līdz septiņu vienību izņemšanu pēc kvesta atmešanas. Tā izņem abas neparedzēto avotu rindas. Divkārša piemērošana pagaidu MySQL tabulās saglabāja sākotnējās koordinātas, kustību un pārējo laupījumu.

## Serveris

Zonde ar sākotnējiem datiem parādīja neredzamu Mana Wraith un atsevišķi atkārtoja esences palikšanu somā pēc atmešanas. Ar labotajiem datiem pārbaudīts redzams Mana Wraith sākotnējā vietā, laupījuma liegums bez kvesta, mājdzīvnieka un spēlētāja pēdējais sitiens, viena vienība no līķa un atteikums to paņemt atkārtoti. Atmešana izņēma gan daļēji savāktu krājumu, gan visas septiņas esences. Pie pilna mērķa cits līķis vairs nedeva astoto. Trep pieņēma septiņas esences pēc atkārtotas savākšanas.

Paplašinātajā zondē Rocket-Chief Fuselage izsniedza 10225 kristālus, Trep tos saņēma, un tikai tad bija pieejams 10224. Pēc 10224 nodošanas Trep pieņēma 10226 un izsniedza vienu *Elemental Power Extractor* 28547. Atmetot 10226, neizmantotais priekšmets tika izņemts. Atsevišķā 10226 izpētē vietējie klienta dati apstiprināja 34520 iedarbību un to, ka 34525 publicē *Elemental Power* 183933. Dzīva mērķa marķējuma, vēlākas nāves, kastes laupījuma un grupas tiesību secība paliek atvērta.

Darba serveris abas migrācijas ielādēja un aizvērās ar kodu 0 bez jaunām servera kļūdām, brīdinājumiem vai avārijām. Darba datubāzē 10224 migrācija ir `RELEASED` un atbilst SQL SHA-1. No 23 748 kataloga kvestiem mainījās tikai 10224 un 10290. Atvērtie laupījuma priekšmetu izņemšanas atradumi samazinājās no 2 858 līdz 2 856.

Abu labojumu lokālajā arhīvā `build-extractors/bin/Release/fixed/2026-12-22-netherstorm-raw-farahlite-mana-wraith/` saglabātas 219 datnes. Diagnostikas manifesta SHA-256 ir `899749D93EE044AF4F5D91E064BD5EF4612C6F047687C7BAF3FF412539624C6C`. Noņemti trīs pagaidu būves faili ar 66 644 351 baitu. Dzēšanas manifesta SHA-256 ir `C52C652CAD132DF42DD5FEF5750147D89A7556C74A3115D24D862103C3A5E020`. Pēc tam sakrita 194 aizsargāto datņu kontrolsummas.

## Klients

Atvērtas redzamības, cīņas, laupījuma loga un faktiskās nodošanas pārbaudes klientā.

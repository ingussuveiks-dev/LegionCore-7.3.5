# Shadowfen Village 42076

## Rotācijas atjaunošana

2017. gada 14. aprīļa pasaules uzdevumu arhīvā ir rinda `(42076,86400,11565,1,22594)`. 26972 klienta izteiksme 19236 gaida `11565 = 1`, un apgabalu grupa 4618 uzdevumu sasaista ar Shadowfen 7666. Migrācija atjauno 24 stundu rotāciju, izmantojot esošos pretiniekus, laupījuma tabulas un Val’sharah atlīdzības. Stāsta kvestam *Wormtalon Wreckage* 41707 ir savs piedāvājums un atšķirīgi mērķi. [Abu kvestu vēsturiskā secība](https://warcraft.wiki.gg/wiki/Wormtalon_Wreckage)

## Servera pārbaudes

Pirms migrācijas parastais rotācijas mehānisms 42076 nevarēja izveidot. Pēc atjaunošanas tas publicēja 11565 un piedāvāja kvestu Shadowfen. Abām frakcijām pārbaudīts 110. līmeņa un *Uniting the Isles* nosacījums, kā arī atteikums citā apgabalā.

Ar sākotnēji izvietotajām *Wormtalon Witch* un *Wormtalon Huntress* pārbaudīta viņu kopīgā kaujas ieskaite un 20 *Shadowfen Valuables* paņemšana no līķiem ar parastajām laupījuma paketēm. Saglabāta esošā izkrišanas iespēja. Zonde izmantoja esošo radījumu atjaunošanos, lai pārbaudītu turpinājumu pēc pirmā kauju apļa. Atkārtota tā paša laupījuma pakete priekšmetu nedublēja. Atlasītajā pārbaudē Alliance savāca 20 priekšmetus 25 kaujās, Horde 32 kaujās ar mājdzīvnieka nāvējošajiem sitieniem. Abas frakcijas pēc Grelda the Hag ieskaites saņēma vienu rotācijas atlīdzību, kas patērēja 20 kvesta priekšmetus. Rotācijas noņemšana dzēsa piedāvājumu un atgrieza 11565 nulles stāvoklī. [Servera zonde](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

Klienta kartes atzīme, konkrētās kaujas vizuālie efekti un pilna klienta izspēle vēl jāapstiprina. [Grelda alas un uzdevuma apraksts](https://www.wowhead.com/quest%3D42076/shadowfen-village)

## Izvietošana un diagnostika

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `705BA58062464189061D1072AD1CBABA35CB9D18`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Izolētā MariaDB noslēdzās ar kodu 0 pēc abu kvestu testa tēlu priekšmetu un ieskaišu tīrīšanas.

Arhīvā `fixed/2026-12-10-recovered-world-rotations/` saglabātas 98 abu uzdevumu diagnostikas kopijas. Pirmajā Shadowfen zondes mēģinājumā atkārtotais aplis mēģināja izmantot līķus pirms pilnas atjaunošanās. Tas izraisīja nepabeigtu laupījuma skaitītāju un zondes priekšmetu tīrīšanas kļūdu. Pēc atjaunošanās secības labošanas pilnais mēģinājums abām frakcijām pabeidzās bez jaunas diagnostikas. Arhīva manifesta SHA-256 ir `3CF41A2100517F5C4AA4517B3ACC1EE0C9C7158DBF10B97A983BF988E1134AE1`. Dzēsti četri pagaidu būves faili, atbrīvojot 192 501 448 baitus. Dzēšanas manifesta SHA-256 ir `3BD37B40EE8C6F52A3029D9E7FB4D941FEF4E1A24D907DFB17AECD1DA691632C`.

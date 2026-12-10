# Twisted Souls 42511

## Rotācijas atjaunošana

2017. gada 14. aprīļa pasaules uzdevumu arhīvā ir rinda `(42511,86400,11735,1,22594)`. 26972 klienta izteiksme 19486 gaida `11735 = 1`. Apgabalu grupa 4472 uzdevumu sasaista ar Nor’Danil Wellspring 7341. Migrācija atjauno šo 24 stundu rotāciju. Tiek izmantoti esošie pretinieki un Azsuna atlīdzību tabula. [Legion uzdevuma apraksts](https://warcraft.wiki.gg/wiki/Twisted_Souls_%28quest%29)

## Servera pārbaudes

Sākotnējos datos parastais rotācijas mehānisms 42511 nevarēja izveidot. Pēc atjaunošanas tas publicēja 11735 un piedāvāja kvestu Nor’Danil Wellspring. Abām frakcijām pārbaudīts 110. līmeņa un *Uniting the Isles* nosacījums. Ierašanās Azsuna apgabalā ārpus Nor’Danil Wellspring uzdevumu nesāka.

Abas frakcijas saņēma ieskaiti no četriem sākotnēji izvietotiem *Vengeful Soul* variantiem un paša Lord Tash’irel 107696. Alliance pabeidza divpadsmit dvēseles pirms bosa. Horde izmantoja mājdzīvnieka nāvējošos sitienus un pārbaudīja arī bosa sakāvi pirms dvēselēm. Katrā secībā tika piešķirta viena rotācijas atlīdzība pēc abiem mērķiem. Rotācijas noņemšana dzēsa piedāvājumu un atgrieza 11735 nulles stāvoklī. [Servera zonde](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

Klienta kartes atzīme, kaujas attēlojums un pilna klienta izspēle vēl jāapstiprina. [Lord Tash’irel atrašanās vietas apraksts](https://www.wowhead.com/quest%3D42511/twisted-souls)

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `E41D37E32587D08AAEDF843DB4DE226F0BAB33A4`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.

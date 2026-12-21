# Farewell, Minnow piedāvājuma nosacījumi (14392)

Darba datos Azuregos piedāvāja kvestu abām frakcijām bez iepriekšējām atlīdzībām. Pievienoti četri `SourceType 19` nosacījumi vienā grupā. Piedāvājums tagad prasa Horde un visas trīs atlīdzības par *Fade to Black*, *Ice Cold* un *Pro-liberation*. Esošos uzdevumus var nodot ar sākotnējo Sorata atlīdzības pieprasījumu. [Vēsturiskā kvesta secība](https://www.wow-pro.com/source-code-azshara/) · [Agrākie spēlētāju ziņojumi](https://www.wowhead.com/ptr-2/quest=14392/farewell-minnow)

## Servera pārbaudes

Kontrolpārbaudē spēlētāji bez vēstures pieņēma kvesta piedāvājumu. Salabotajā `NativeAzsharaFarewellMinnow.cpp` zondē katra no trīs atlīdzībām tika izlaista atsevišķi un uzdevuma pieņemšana tika noraidīta. *Fade to Black* zonde pabeidza ar īstiem kaujas mērķiem un Kalec atlīdzības pieprasījumu, bet *Ice Cold* un *Pro-liberation* atlīdzības iestatīja kā jau izpildītu iepriekšējo progresu. Ar visām trim atlīdzībām Alliance tēls tajā pašā zemes Azuregos fāzē nesaņēma kvestu. Goblin tēls pieņēma kvestu un pie Sorata `36210/146770052` saņēma vienu Faded Wizard Hat `53057`. Atkārtots nodošanas pieprasījums nedeva papildu cepuri. Pirms labojuma pieņemts uzdevums bija nododams arī bez jaunajiem pieņemšanas nosacījumiem. [Azuregos fāzes audits](azshara-farewell-azuregos-phase-2026-12-21.md)

Darba serveris ielādēja `2026_12_21_99f_azshara_farewell_admission.sql` ar statusu `RELEASED` un SHA-1 `4ABA816E9F8F221EF34827B1A14FFA4D9851D818`. Darba datos nolasīti visi četri nosacījumi, Sorata nodošanas saite un sākotnējā cepures atlīdzība. Darba serveris sasniedza gatavību un izslēdzās ar kodu `0`. Atkārtotā zonde ar jau ielādētajām darba migrācijām izgāja bez jaunām avārijām, kļūdām vai brīdinājumiem. Testa datubāze izslēdzās ar kodu `0`, un testa tēlu ierakstu atlikumu nebija.

Kopīgajā arhīvā `build-extractors/bin/Release/fixed/2026-12-21-azshara-farewell/` pārbaudītas 120 diagnostikas kopijas. Manifesta SHA-256 ir `E236D463C1267412D60A987C14BD0F5EA1F749A57AEC12B7FF7F90C4050173F3`. Noņemti trīs pagaidu būves faili ar kopā 66 327 656 baitiem.

## Spēles klients

Vēl jāpārbauda Azuregos piedāvājuma marķieris un Sorata atlīdzības logs spēles klientā.

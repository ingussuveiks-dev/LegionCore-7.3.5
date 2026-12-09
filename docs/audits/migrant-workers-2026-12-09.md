# Migrant Workers

Lunarfall Foreman Zipfizzle 81912 dod pavēles iespēju līdz *Migrant Workers* 34778 mērķa izpildei. Sarunas atvēršana atstāj mērķi neizpildītu. Sākotnējās izvēlnes 16609 pavēle ieskaita kredītu 81660, atskaņo esošo iziešanas repliku un aizver izvēlni. Elodor Zipfizzle piedāvā atlīdzību un pēc tās atver *Circle the Wagon* 34779. Abiem aktieriem saglabāti esošie novietojumi, 351769 Lunarfall kartē 1158 un 352621 Elodor kartē 1116. Vēsturiskajā TDB abām attiecībām ir tas pats 81912. Kvesta apraksts un tā laika ceļvedis apstiprina, kur jāizdod pavēle un kur jāsaņem atlīdzība. Video ir pieejams kā atsauce ar rakstisku ceļvedi, kura pārejas pārbaudītas pret servera datiem. [Migrant Workers](https://www.wowhead.com/quest=34778/migrant-workers) · [Ceļvedis](https://www.youtube.com/watch?v=QeP6tpNUHxE)

## Servera pārbaudes

Salīdzinājumā ar iepriekšējiem datiem sarunas atvēršana uzreiz ieskaitīja mērķi un Lunarfall aktieris bija pieejams kā atlīdzības saņēmējs. Ar labojumu native servera pārbaude apstiprināja īsto Maraad piedāvājumu, darbības pieejamību tikai pēc pieņemšanas un ieskaiti pēc izvēles. Elodor saruna un atkārtota atlases pakete nepiešķīra papildu ieskaiti. Atkārtoti pieņemts uzdevums pēc atmešanas atjaunoja izvēli. Lunarfall atlīdzības pieprasījumu noraidīja, un Elodor izsniedza 25 Garrison Resources un atvēra *Circle the Wagon*. Turpmākā pajūga pavadīšana vēl jāpārbauda.

`Test-QuestObjectLootNative.ps1 -MigrantWorkers` sekmīgi pabeigts ar darba bibliotēkām. Pirmajās testa sagatavošanas reizēs sašaurinātai datubāzei trūka pārējo kvestu, lasāmo lapu un citu burvestību darbību rindu. Testa ielāde papildināta ar faktiskajiem datiem; atkārtotajās pārbaudēs šo diagnostikas ierakstu vairs nebija. Servera pārbaude aptvēra esošo pirmā līmeņa Lunarfall izvietojumu. Augstāko garnizona līmeņu aktieri, garnizona karavānas kustība, ikonas un skaņa spēles klientā vēl jāpārbauda.

## Izvietošana un diagnostika

Migrācija `2026_12_09_10_migrant_workers.sql` atkārtota izolētajā datubāzē bez brīdinājumiem. Darba MySQL reģistrēja stāvokli `RELEASED` un SHA-1 `13D32BCDCB92467F03C8A645333FA579726CF94E`. Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Avāriju mape tukša. Jaunu servera brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu nebija.

`fixed/2026-12-09-migrant-workers/` saglabāti 117 diagnostikas faili. Arhīva manifesta SHA-256 ir `545EC541642865112E90EB3FC9D76AF8BE2C32F842F217B4EA9B3B5B03051D54`. Noņemti 28 pagaidu būves faili ar 1 853 336 458 baitiem. Dzēšanas manifesta SHA-256 ir `1087660C6A2A35A81FF54EB3FFB11896E407CDB2A2ABCA5E4E704245A6636005`.

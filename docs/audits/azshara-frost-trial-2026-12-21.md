# The Trial of Frost un Glutton for Icy Punishment

Darba datos ledus lodes 195651 un Frost Rune 195345 izmantoja klienta 26972 datos neesošas burvestības `329662` un `329610`. Vietējie TrinityCore 735 un 1210 arhīvi abiem objektiem norādīja attiecīgi `68189` Essence of Ice un `66746` Summon Frost Burst Bunny. Eye of Frost 35064 lomu klienta dati un kvesta apraksts sasaista ar rotējošo Frostburn konusu un Chilled Ground. [The Trial of Frost](https://warcraft.wiki.gg/wiki/The_Trial_of_Frost), [Eye of Frost](https://warcraft.wiki.gg/wiki/Eye_of_Frost)

Atjaunota savākšana pēc pietuvošanās visām 22 novietotajām lodēm. Vienu lodi konkrētajā reizē saņem viens spēlētājs, un tā atjaunojas pēc astoņām sekundēm. Šis intervāls ir rekonstrukcijas izvēle, kas balstīta uz izspēles aprakstiem par atkārtoti savācamām lodēm. Visas 15 novietotās rūnas izmanto dzimto 35076 izsaukumu, un `66743` uzsviež tikai rūnas aktivizētāju. Trīs novietotie Eyes griežas, izmantojot agrākā pagriezienu saraksta vidējo ātrumu. Dzimtā `66748` aura izsauc `66731` Frostburn ik pēc 500 ms. [Vēsturiskās izspēles piezīmes](https://www.wowhead.com/cata/achievement=5546/glutton-for-icy-punishment)

Frostburn trāpījums noņem vienu Essence of Ice steku un atbilstošo ieskaiti nepabeigtajam kvestam 24478. Tas pārtrauc sasnieguma 5546 tīro sēriju. Kvestam vajag 20 stekus. Sasniegumam vajag 20 faktiskus Essence of Ice trāpījumus pēc pēdējā pārtraukuma, tādēļ nākamā lode var ieskaitīties sasniegumā arī pie auras 20 steku robežas. Dalībai sasniegumā der abas frakcijas. Pabeigto kvestu var nodot pie Xylem 36336.

## Servera pārbaudes

- Sākotnējā zonde apstiprināja, ka pietuvošanās esošajai lodei nepiešķir Essence of Ice un Eye of Frost trūkst Frostburn auras. Agrīnajā kandidātā papildu redzamības līnijas nosacījums bloķēja pietuvošanos pie novietotas lodes, un zondei trūka objektu sagatavošanas atjauninājuma. Atjaunota dzimtā telpiskā tuvuma pārbaude, un zonde atkārtota ar pilnu objekta atjaunināšanu.
- Kandidāta un izvietoto datu zondes izmantoja 22 novietotās lodes un pārbaudīja lodes faktisko atjaunošanos otram spēlētājam, 15 rūnu veidni un novietotas rūnas dzimto lēcienu, visu trīs Eyes aktivizēšanos, īstu konusa trāpījumu un blakus spēlētāja drošību ārpus konusa. Pārbaudīta sērijas pārtraukšana, atteikšanās un atkārtota pieņemšana, atsevišķie 20 steku un 20 tīro trāpījumu sliekšņi, abu frakciju sasniegumi un Xylem izsniegtā atlīdzība.
- Kanoniskās būves SHA-256 ir `C84D0AD6A34B540E9A5410AE4A9FC7264ACBDFC943C88F37BE1D1B960AAEB8EE`. Migrācijas 99m stāvoklis ir `RELEASED` ar SHA-1 `7C85CFFA8751D69B4D7A490AD7CF7868C2354777`. Serveris sasniedza gatavību un pabeidza darbu ar kodu 0. Gala zondē un palaišanā nebija jaunu servera kļūdu, brīdinājumu, avāriju vai DBErrors rindu.
- Saglabāti 169 diagnostikas faili mapē `build-extractors/bin/Release/fixed/2026-12-21-azshara-frost`. Manifesta SHA-256 ir `B91780228079B71A930F98DDDEECA8F13E834BF939B45B1ADFB32619DF2F88C2`. Izdzēsti septiņi lieki būves faili, kopā 428 146 271 baits. Paturētas kopijas pirms šī labojuma un pirms Fire sasnieguma labojuma.

## Klienta pārbaudes

Klientā vēl jāpārbauda ledus lodes parādīšanās, konusa attēls un redzamā rotācija, lēciena izvairīšanās iespēja un sasnieguma paziņojums izspēles laikā. Trial of Shadow kvests un sasniegums paliek atvērti.

# Circle the Wagon

*Circle the Wagon* 34779 sākotnējais kontrolieris 88274 pie avarējušā pajūga izsauc Maraad, Akama un četrus pavadošos aktierus ar to pašu sešu burvestību secību un sākotnējiem izvietojumiem. Kvesta īpašnieks saņem pajūga atrašanas ieskaiti pēc karavānas izsaukšanas. Ja personīgie aktieri ir pazuduši, kontrolieris var tos atjaunot, saglabājot kvesta progresu. Aktieri un ceļa pretinieki ir piesaistīti īpašnieka pieņemtajam kvestam. Abi ceļa turpināšanas trigeri pārbauda sava spēlētāja dzīvos pretiniekus. [Circle the Wagon](https://www.wowhead.com/quest=34779/circle-the-wagon)

## Servera pārbaudes

Iepriekšējā būve atrada pajūgu un izsauca karavānu, bet pēc aktieru pazušanas jau ieskaitītais *Locate the Missing Wagon* aizliedza atkārtotu izsaukumu. Ar labojumu divi spēlētāji vienlaikus sāka katrs savu karavānu. Viena spēlētāja atkārtotā darbība neveidoja dublikātus. Kvesta atmešana iztīrīja tikai viņa aktierus. Atgriežoties pēc karavānas pazušanas, iepriekšējā ieskaite palika spēkā un jaunā karavāna tika izsaukta.

`Test-QuestObjectLootNative.ps1 -CircleTheWagon` izpildīja sākotnējā skripta nometnes aizstāvību, ceļa posmus, sešus ceļa pretiniekus, tostarp mājdzīvnieka pēdējos sitienus, un noslēguma ieskaiti ceļa 8185002 sestajā punktā. Cita spēlētāja dzīvais pretinieks ceļa turpinājumu neaizturēja. Atlīdzība saņemta pie īstā Exarch Akama novietojuma 352617. Testā sagatavota sākotnējā 5082 fāze un izmantota servera kustība. Spēlētājs testa laikā pārvietots līdzi aktieriem un veicis dzimtās nogalināšanas darbības. Klienta kamera, sarunu skaņa, cīņas līdzsvars un ceļa attēlojums vēl jāpārbauda. Ar darba bibliotēkām atkārtoti izpildīta arī `-EmbaariYrel` pārbaude.

## Izvietošana un diagnostika

Migrācija `2026_12_09_13_circle_the_wagon.sql` atkārtota izolētajā datubāzē bez brīdinājumiem. Darba MySQL reģistrēja stāvokli `RELEASED` un SHA-1 `87FB6E7250402D2BAD96F430470211CA24F3225E`. Darba `worldserver.exe` SHA-256 ir `7FD863CC9F4817A78B17857169A970B3170B6BD755420B412EEDCD74399A4D6C`. Pārbaudīta izsaukšanas un ceļa nosacījumu sasaiste ar jauno `game.lib` un kontroliera sasaiste ar jauno `scripts.lib`. Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Avāriju mape tukša. Jaunu servera brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu nebija.

`fixed/2026-12-09-circle-the-wagon/` saglabāts 151 diagnostikas fails. Arhīva manifesta SHA-256 ir `8B6454330830762412B7770EBC5D42BE1F863389888C0C89FFE5DDD4D335F076`. Noņemti 32 pagaidu būves faili ar 2 869 822 574 baitiem. Dzēšanas manifesta SHA-256 ir `8EB9F41AB366582A9E19148AF79150B2304C963F28AF0564431E4A67895E21A4`. Saglabāta iepriekšējās darba būves atkopšanas kopija.

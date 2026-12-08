# Catch and Carry 33022

Sungshin jau izsniedza Grain Catching Sack 102372. Tā sākotnējo sagatavošanās efektu 146349 varēja ieslēgt, taču nebija maisu noķeršanas un nodošanas darbību. Efekts tagad piesaistās spēlētāja aktīvajam kvestam un somā esošajam maisam. Katrs metiens izmanto sākotnējo jumta Granary Vandal 66205, izvietojumu 206640 un klientā esošo graudu maisa metiena modeli 27768. Cīņas laikā vandalim metieni apstājas. Ieskaiti saņem tikai spēlētājs, kas nogādā graudus vagonā.

Trīs krišanas punkti izvēlēti uz ceļa vēsturiskās norādes 52,63 tuvumā. Kartes 870 sadursmju dati pārbaudīja brīvu metiena līniju, sausu virsmu un ejamu maršrutu līdz vagonam. Punkti atrodas ārpus vandāļa parastā uzbrukuma attāluma. Šie ir rekonstruēti punkti un intervāli. 2013. gada video pārbaudīti atsevišķi kadri visā attiecīgajā secībā no maisa lietošanas līdz nodošanai. Tie parāda somu, krišanas vietas pie rampas, krājumus virs spēlētāja un graudu nodošanu pašā vagonā. [2013. gada spēles video](https://www.youtube.com/watch?v=2K1MHGu6ovw) · [2013. gada maršruta apraksts](https://www.wowdb.com/quests/33022-catch-and-carry) · [Vandāļa un vagona norādes](https://warcraft.wiki.gg/wiki/Catch_and_Carry)

Noķertie maisi izmanto sākotnējo 146357 kaudzi ar piecu maisu robežu. Sitieni, arī absorbētie, iztukšo kaudzi. Jājamais un druīda lidojuma forma aizver savākšanu. Nodošana izmanto sākotnējo vagonu 213756 un tā saņēmēju 73309. Tā ieskaita tik daudz maisu, cik spēlētājs atnesa. Sasniedzot divdesmit, kvestu var nodot Sungshin.

## Pārbaudes bez izspēles

- Iepriekšējā datu stāvoklī faktiskā priekšmeta lietošanas pakete ieslēdza maisu, un 15 sekundēs tā nevarēja savākt graudus. Labotajā būvē pārbaudīts metiena ilgums, cits spēlētājs, nepieejams vandālis, parasts un absorbēts sitiens, jājamais, kvesta pamešana, atkārtota pieņemšana un priekšmeta īstā atdzišana.
- Četras piecu maisu piegādes pabeidza uzdevumu. Stāvēšana zem vagona ieskaiti nedeva. Atkārtota nodošana bez maisiem un cita spēlētāja klātbūtne ieskaiti nedublēja. Faktiskā atlīdzības pakete nodeva kvestu Sungshin, iemācīja recepti 145038 un aizvāca maisu un tā efektu.
- Migrācija piemērota divreiz izolētā tabulā. Gala pārbaudēs nebija avāriju, jaunu DBErrors ierakstu vai neizskaidrotu servera ziņu. Agrīnajā pārbaudē izsaukums uz bojājuma apstrādi avarēja, jo pašā otrreiz lietotajā testa vidē nebija ielādētas standarta burvestību reakciju tabulas. Pēc to ielādes abi bojājuma ceļi sekmīgi pārbaudīti. Izvietojuma pārbaude salīdzināja arī jau uzliktos Sunsong reģistrus.
- Izvietotais `worldserver.exe` ar SHA-256 `DEFA41C6C5D78C146971691C76FD05AB2D8CEE055687BD7784201132B4AD26D4` satur jauno reģistrāciju, personīgo vizuālā efekta paketi un standarta ieskaites izsaukumu. Pārbaudītas arī Halfhill scenārija, Ravencrest, Ashran, PvP kolekcijas un Obsidian Deathwarder saites. Migrācija reģistrēta kā `RELEASED` ar SHA-1 `5C58267E7172D77D196A6DE39DD8F1732432ECF7`. Abi spēles serveri palika izslēgti.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-halfhill-catch-and-carry/` ir 224 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `3097FC3A29A0F5049F6CC2780FE4D5C241D0F83DF9F91A2126937A28E2C5C70A`. Iztīrīti 1 275 815 955 baiti pagaidu būvēs. Iepriekšējā darbīgā izpildfaila un skriptu bibliotēkas kopija saglabāta atjaunošanai.

Klienta pārbaudei paliek maisa trajektorijas attēlojums un faktiskā pārvietošanās starp rampu un vagonu. Oriģinālo piezemēšanās putekļu un zaļās vagona bultas piesaistes vēl nav identificētas.

## Pilnais darba serveru starts

Lietotāja startā `spell_halfhill_catch_grain` validācija meklēja maisa vizuālo efektu tabulā `SpellVisual`, kas darba būvē netiek ielādēta. Tāpēc skripts netika piesaistīts 146349. Tagad validācija izmanto ielādēto `SpellXSpellVisual` ierakstu 56101. Tas sasaista oriģinālo metiena burvestību 130207 ar vizuālo efektu 27768. Pārbaude joprojām prasa gan graudu nēsāšanas burvestību, gan precīzo efekta saiti.

Izolētā regresija tagad izsauc arī `ValidateSpellScripts`. Pēc tās ar īsto maisu pārbaudīta noķeršana, bojājums, absorbēts sitiens, jājamais, pamešana, 20 maisu ieskaite un atlīdzības pakete pie Sungshin. Kanoniskās būves pārbaude apstiprināja gan jauno validācijas izsaukumu, gan septiņas iepriekšējās skriptu saites.

Kanoniskā `worldserver.exe` SHA-256 ir `7072E5B720258FD6DD368EC4750B65DC8A5A1A7D4B2DA0119E6EB70987E4C167`. Abi darba serveri sasniedza gatavību un korekti aizvērās ar kodu 0. Pilnajā startā validēja 4302 skriptus. Nebija jaunu servera brīdinājumu, kļūdu, avāriju, stderr vai `DBErrors.log` ierakstu. Izvietotās SQL migrācijas 33 un 34 atkārtoti nolasītas kā `RELEASED`. Abi spēles serveri pēc pārbaudes palika izslēgti. Graudu trajektorijas attēlojums joprojām jāpārbauda klientā.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-quest-startup-repairs/` saglabāti oriģinālie ziņotā starta žurnāli, pārbaudes un abu procesu diagnostika. Pārbaudīti 63 faili. Manifesta SHA-256 ir `B8B5C2292618F5B7142C665F6F521ED1182E59CB3B8A3351AA62034ABA28D952`. Atbrīvoti 1 075 981 805 baiti. Aktīvais 7 053 baitu jauktais `DBErrors.log` saglabāts, jo tajā ir arī agrāki ieraksti.

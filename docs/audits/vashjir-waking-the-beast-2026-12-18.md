# Vashj’ir. Waking the Beast

Alliance 25922 un Horde 25996 darba datos bija abi sākotnējie mērķi, taču pie Duarn nebija oriģinālās izvēles un pie Swiftfin nebija brauciena izpildes. Kontroles pārbaude pēc īstā piedāvājuma pieņemšanas reproducēja abas nepilnības.

Atjaunota Duarn izvēle ar 41605. Tās burvestība `77945` izsauc reālos 41801 un 41788 aktierus ar `77959` un `77936`. Abi aktieri ir saistīti ar konkrētā klausītāja pieņemto kvestu un pieejami tikai viņam. Pēc Nespirah un Erunak sarunas Duarn mērķis iegūst parasto ieskaiti. Erunak iziet maršrutu līdz īstajam Swiftfin nārstam 41776/161779 un tur aicina iekāpt.

TDB 735.00 atjaunotais klikšķis `86358` izmanto sākotnējo `77927` ar attiecīgās frakcijas izsaukumu `77920` vai `77915`. Izsaukuma efekts nodod tālāk īsto izvēlēto Swiftfin aktieri. Leģiona datos trūkst arhīvā norādītā transportlīdzekļa 235. Tā vietā izmantots ar to pašu 32500 modeli jau izmantotais Leģiona transportlīdzeklis 1178 un tā sēdvieta 8687. `77901` izpilda īsto iekāpšanu. `77927` dod otro ieskaiti tikai pēc sēdvietas apstiprinājuma. Pēc pārtraukta brauciena turpat var iekāpt atkārtoti. Izkāpšanas notikums atjauno parasto spēlētāja vadību.

Precīzā vecā kustības līkne nebija pieejama. Maršrutu rekonstruēju no sākuma aktiera, abu īsto saņēmēju novietojuma un izvilktās 7.3.5 kartes sadursmju datiem. Pārbaudīti visi posmi pa īstajām alu ieejām, ieskaitot katra punkta sasniegšanu nākamajā pasaules atjauninājumā. TDB sarunas izsaukuma punkti atrodas tālu no šajā serverī izvietotā Duarn. Abi runātāji novietoti pie esošās sarunas vietas. Publiskajos spēles ierakstos atlasīti kadri no piedāvājuma līdz Tranquil Wash atlīdzībai, un 2018. gada dialoga pierakstā salīdzināta sākuma izvēle un Horde galamērķis. [2015. gada Alliance video](https://www.youtube.com/watch?v=k1DD0NW1m24) [Jaunāks Alliance video](https://www.youtube.com/watch?v=gy14mnhHT9c) [Abu frakciju pieraksts](https://warcraft.wiki.gg/wiki/Waking_the_Beast)

## Servera pārbaudes

Abām frakcijām pārbaudīta pieņemšana, izvēles pieejamība, privātie aktieri, agras ieskaites noraidīšana, telpas atstāšana, atmešana un jauns mēģinājums. Erunak sasniedza īsto Swiftfin. Oriģinālā klikšķa pakete neielaida blakusstāvošo un pirms sarunas pabeigšanas neizsauca jūraszirdziņu. Abām frakcijām apstiprināts īsts `Vehicle` pasažieris, pirmā brauciena pārtraukšana, atkārtota iekāpšana, izpildīts maršruts, izkāpšana pie faktiskā saņēmēja un atlīdzība no Captain Taylor vai Legionnaire Nazgrim. Ar tiem pašiem objektiem atkārtoti pārbaudīts *Breaking Through* abās frakcijās.

Sākotnējā brauciena zonde konstatēja, ka izejas kustības līkne vēl turpinājās pēc izkāpšanas. Zonde tagad sagaida tās noslēgumu pirms atkārtotas tuvošanās. Pirmajā pilnā braucienā ceļa paziņojumu varēja saņemt pirms kartes pārvietošanas rindas izpildes. Nākamais posms tagad sākas pēc paziņojuma un faktiskās pozīcijas pārbaudes, ko abas pilnās zondes apstiprināja.

Klientā vēl jāpārbauda kameras un mājdzīvnieka atgriešanās attēlojums, efekti, runas un peldējuma vizuālā atbilstība. *Losing Ground* priekšposteņa maršruts un citi blakus kvesti paliek atsevišķi atvērti gadījumi.

## Izvietošana un diagnostika

Migrācija 84 ar SHA-1 `86527E2BFD6728A547E1EF051D1882D697292B3F` ir `RELEASED`. Darba datubāze apstiprināja izvēli, astoņas replikas, sešus nosacījumus, klikšķa ierakstu un abas skriptu saites. Gala saistītājs izmantoja jaunos `zone_vashjir.obj`, `Map.obj` un `SpellEffects.obj`, kā arī iepriekš pārbaudīto `Player.obj`. Kanoniskās `worldserver.exe` SHA-256 ir `0FF60618DF4177A55DFC0C087D2499BAE4A61654BB506A94DFD268B68525C131`.

Darba serveris pabeidza ielādi un aizvērās ar izejas kodu 0. Kontroles pārbaudē, abos gala maršrutos, paturētajās pārbaudēs un darba servera palaišanā nebija jaunu avāriju, `DBErrors.log` ierakstu vai neizskaidrotu servera brīdinājumu un kļūdu. Izolētais MariaDB process beidzās ar kodu 0, un pārbaude apstiprināja, ka sešu sintētisko varoņu pārbaudītajās tabulās vairs nav ierakstu.

`build-extractors/bin/Release/fixed/2026-12-18-vashjir-waking-the-beast/` arhivētas 242 datnes ar pārbaudītām kontrolsummām. Noņemti 23 pagaidu būvju un vecākas atrites faili ar 1 344 902 060 baitiem. Dzēsto failu saraksts ir `deleted-build-files.json`. Saglabātas divas jaunākās atrites kopijas un gala saistīšanai vajadzīgās objektu datnes.

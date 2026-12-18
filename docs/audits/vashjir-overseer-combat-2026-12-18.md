# Vashj’ir. Overseer Idra’kess

## Serverī pārbaudītā cīņa

Alliance 25921 un Horde 25995 izmanto vienu kopīgu cīņu. Sākotnējā darba servera novietojumā Idra’kess 41731 atradās vairāk nekā 80 jardu no abām 41795 rituāla dalībniecēm. Kontroles pārbaudē spēlētājs viņu nogalināja ar vienu sitienu un saņēma mērķa ieskaiti, kamēr abas dalībnieces vēl bija dzīvas.

Migrācija 83 atjauno TDB 735.00 priekšnieka vietu tā paša `161763` nārsta ietvaros. Tā ir apgabalā 4962, 35,18 un 36,84 jardus no īstajiem `164197` un `164202` nārstiem. Visiem trim atjaunots vēsturiskais divu minūšu atdzimšanas intervāls. Astoņas no 7.3.5 arhīva atjaunotās kaujas darbības izmanto oriģinālās burvestības. Priekšnieka 41731, abu dalībnieču 41795 un viņu īsto nārstu pārbaudes saglabā 41455 Battlemaiden vīzijas aktieri.

Īsta spēlētāja tuvošanās sāk rituālu. Sākotnējais `77841` vairogs iegūst pa vienam slānim par dzīvu dalībnieci. `77899` izvēles rādiuss palielināts no 10 līdz 60 jardiem, lai nokļūtu līdz īstajam priekšniekam no abām arhīva vietām. Ja dalībniece cīņas laikā aizvilkta tālāk un sākotnējais spēka burvestības mērķis nav sasniegts, pēc tās īstās nāves priekšnieks atkārtoti lieto vietējo `77897`. Bez šādas nāves `77897` slāni nenoņem. Kamēr palicis kaut viens slānis, noapaļošanas aizsardzība saglabā dzīvu priekšnieku arī tad, ja mājdzīvnieks nodara letālu kaitējumu līmenim pielāgotā mērogā.

Atstājot augšējo kambari bez dzīviem spēlētājiem, rituāls tiek atiestatīts. Atgriežoties vai pēc nārsta atjaunošanās, tiek skaitītas reāli dzīvas dalībnieces. Kad aizsardzība noņemta, tikai priekšnieka īstā nāve dod parasto mērķa ieskaiti. Duarn atlīdzība atver *Waking the Beast* 25922 vai 25996.

## Pierādījumi un atvērtās darbības

- Izolētā 7.3.5 servera pārbaudē abām frakcijām apstiprināta īstā pieņemšana, divi `77841` slāņi, noraidīta tieša noņemšanas burvestība bez nāves, mājdzīvnieka lielais sitiens, atgriešanās pēc atkāpšanās, abu īsto dalībnieču atšķirīgas nāves, viena slāņa noņemšana katrā reizē un dabiskais progress pēc priekšnieka nāves. Horde zondē viena dalībniece pārvietota ārpus 60 jardiem, lai pārbaudītu tāla nāves signāla atgūšanu. Nāvē ieskaiti saņēma mājdzīvnieka īpašnieks un tiesīgs grupas biedrs, bet nesaņēma blakusstāvošais. Pārbaudīta Duarn atlīdzība, nākamā uzdevuma pieņemšana un jauna divu slāņu cīņa pēc parastās atdzimšanas.
- 2015. gada Alliance ierakstā vizuāli izskatīts ceļš no ieejas un cīņa līdz Duarn atlīdzībai un *Waking the Beast* piedāvājumam. Pirms pirmās dalībnieces nāves redzams aktīvs vairogs, pēc tās vairogs kļūst vājāks, pēc otrās tas pazūd, un spēlētājs cīņu pabeidz ar parastiem uzbrukumiem. Dialoga un paziņojumu ID ir paņemti no 7.3.5 datiem. Vairoga ierosināšana pēc tuvošanās un atiestatīšanas ilgums ir rekonstrukcija. Arhīva pamācības atšķiras par precīzo vairoga iedarbināšanas brīdi. [2015. gada izspēle](https://www.youtube.com/watch?v=C5lFEeQdLrE) [Vēsturiskās cīņas apraksts](https://warcraft.wiki.gg/wiki/Overseer_Idra%27kess_%28quest%29)
- Nespirah Fluid izvēles uzbrukums vēl jāizseko līdz oriģinālajai eksplozijas burvestībai un tās izpildītājam. Darba datos tas nebija piesaistīts priekšniekam, un video apstiprina cīņas pabeigšanu arī bez tā. Spēles klientā joprojām jāpārbauda vairoga un staru attēlojums, runas un vairāku spēlētāju cīņa. *Waking the Beast* aizbēgšana un *Losing Ground* turpinājums paliek atvērti.

## Izvietošana un diagnostika

`build-extractors/bin/Release/worldserver.exe` SHA-256 ir `4E5C806AFAA087DDCCAE42956DBFA9C30D7C48576749382AB307DC5496B9F1B2`. Pārbaudīta faktiskā saistītāja komandrinda un jaunās trīs reģistrācijas gala kartē, kā arī iepriekš pārbaudītie `Map.obj` un `Player.obj` ievades faili. Darba serveris pabeidza ielādi un tika aizvērts ar izejas kodu 0. Darba datubāze apstiprināja visus trīs nārstus, astoņas kaujas darbības, deviņus dialogus un abas izpildes saites. Migrācijas 83 SHA-1 `9F1D70B2A3305451236422DCE514E2715CE030A0` ir `RELEASED`.

Kontroles un remonta pārbaudēs, kā arī kanoniskajā palaišanā nebija jaunu vai mainītu avāriju, pievienotu `DBErrors.log` ierakstu, neizskaidrotu servera brīdinājumu, kļūdu vai `assert` atteiču. Iepriekšējais jauktais žurnāls saglabāts ar SHA-256 `CA9B56AFAE3229E47F3C294451B432A77F615D5FEB23F9D722B6F9A486E27DBC`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-18-vashjir-overseer-combat/` ir 187 pārbaudītas diagnostikas datnes. Noņemtas 16 aizvietotas zondes, saistītāja izvades un vecās atrites datnes ar 949 382 461 baitu. Dzēsto failu saraksts ir `deleted-build-files.json`. Saglabātas divas jaunākās atrites kopijas un gala saistīšanai vajadzīgās objektu datnes.

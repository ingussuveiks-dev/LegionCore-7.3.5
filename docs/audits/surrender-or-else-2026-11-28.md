# Surrender or Else! 24868

Megs `38432` pieņemšanas notikums sūtīja `DATA 1,1` parastajam Ace `38441`. Šim tēlam ir vairāki novietojumi un atsevišķs kredīts kvestā `25122`. Kvesta pavadoņa dialogi ir pie cita tēla `38455`. Vecā ķēde piecas reizes izsauca `38457` vienā punktā un piesēja mazuļus tuvākajam `38441`.

Izvilktajos 26972 datos `72001` ir kvesta pieņemšanas burvestība. Tā izsauc `72085` un `72086`. Otrā burvestība sāk `72058` ar īpašībām `492` Ace tēlam un `72073` ar īpašībām `2907` naga mazuļiem. `72073` izsaukšanas efekta bāzes vērtība ir 12. Abi native izsaukumi izmanto beztermiņa ilgumu. Esošais maršruts satur 20 punktus no Megs nometnes līdz Faceless, un tajā ir 5., 8., 11., 17. un 19. punkta dialoga posmi.

Iepriekš pārskatīti divi iziešanas ieraksti visā garumā piecu sekunžu kadros. Vienā redzama Ace saruna un mazuļi jau pie pieņemšanas, otrā spēlētājs dodas pie Faceless tieši no braucamrīka. Precīzu starpposmu repliku secību no šiem kadriem nevar pilnībā nolasīt. [Ace un mazuļu ieraksts](https://www.youtube.com/watch?v=7R13SpIk3mU), [Tiešais ceļš pie Faceless](https://www.youtube.com/watch?v=eh75O9PvOD0)

## Labojums

- Megs pieņemšanas notikums tagad izmanto `72001`. Native izsaukumi pārbauda sākotnējos tēlu un summon īpašību ID, aktīvu `24868`, dzīvu spēlētāju un Lost Isles karti. Pirms ievietošanas kartē abi tēlu veidi iegūst konkrētā pieņemtā kvesta personīgo piesaisti. Izsauc vienu Ace un līdz 12 mazuļiem. Iepriekšējo piecu minūšu robeža tagad attiecas uz visu pavadoni un tā mazuļiem.
- Ace izmanto esošo maršrutu `38441` un jau saglabātos sākuma, sarunas un aiziešanas tekstus. Pievienotas divas atsauces uz 26972 tekstiem `38374` un `38380`. Starpceļa teksti piesaistīti vecās secības punktiem. Šis piesaistījums ir rekonstrukcija no servera maršruta un saglabātajiem tekstiem. Mazuļi seko tieši savam Ace.
- Aiziešanas repliku ieslēdz tikai Faceless esošais draudu notikums attiecīgā spēlētāja tuvumā. Ace sagaida arī konfrontācijas maršruta punktu. Atmetot kvestu, tiek noņemti tikai šī mēģinājuma tēli. Atkārtots native izsaukums nedublē aktīvos tēlus. Ja Ace ir pazudis, jaunais izsaukums aizstāj viņam sekojušos atlikušos mazuļus. Pieņemot kvestu no jājamzirga vai transportlīdzekļa, saglabājas tiešais ceļš uz Faceless. Kvesta mērķi dod esošā `38448` kaujas beigu ieskaite.

## Pārbaudes

- Privātajā MariaDB galīgo migrāciju izpildīja divreiz. `Test-QuestObjectLootNative.ps1 -SurrenderOrElse` izmantoja Megs īsto kvesta pieņemšanas paketi un sākotnējos Megs un Faceless novietojumus. Pārbaudīts native izsaukums ar un bez aktīva kvesta, pieņemšana simulētā jāšanas stāvoklī, divu spēlētāju izolācija, visi mazuļu sekošanas uzdevumi, atkārtota izsaukuma noraidīšana, zaudēta Ace aizvietošana, atmešana, maršruta starts un visas astoņas dialoga grupas. Maršruta punktu un Faceless kustības ierašanās signāli testā ievadīti kontrolēti. Faceless skripts atskaņoja ievadu, un tēlam varēja uzbrukt arī pa tiešo ceļu. Ierašanās un dialogi nepiešķīra kaujas kredītu.
- Saglabātā `-PoolPony` pārbaude izturēja mazuļu vākšanu, īpašnieka klikšķi, faktiskas sirēnas nāves apstrādi no pavadoņa, kvesta izpildi un priekšmeta noņemšanu nodošanas laikā.
- Agrīnajā vietējā pārbaudē trūka priekšmetu inicializācijas. Vēlāk Faceless vairoga izpilde testa procesā avarēja, jo netika ielādēti burvestību bonusi. Pievienota abu resursu grupu ielāde. Privātās MariaDB pārtrūkušie savienojumi sakrita ar šo testa avāriju. Gala pārbaudes beidzās ar kodu 0 bez jaunām avārijām, brīdinājumiem un `DBErrors.log` ierakstiem. Privātā datubāze korekti izslēgta.

## Uzstādīšana

Release saistīšanai izmantotas pārbaudītās `game.lib` un `scripts.lib`. Abas jaunās pavadoņu klases apstiprinātas gala saistīšanas kartē. Uzstādītā `worldserver.exe` SHA-256 ir `C9CAA0F2D4809D7DB280D6166F106FDDAC527C3CC09692E3F33CA89A0CBD1476`. Kanoniskais serveris ielādēja migrāciju ar statusu `RELEASED` un SHA-1 `87511BAD4BAC94335968A1D5E16CFFD84A837601`, sasniedza gatavību un izslēdzās ar kodu 0. Dzīvajā datubāzē pārbaudīts pieņemšanas notikums, tēlu reģistrācija, astoņas teksta grupas, 20 maršruta punkti un sākotnējais Faceless mērķis.

Diagnostikas oriģināli ar pārbaudītām SHA-256 kontrolsummām saglabāti vietējā `build-extractors/bin/Release/fixed/2026-11-28-surrender-or-else/`. Izdzēsti 24 atjaunojami testa un būves faili, atbrīvojot 1 607 529 452 baitus. Vietējā `cleanup.json` saglabāts dzēšanas saraksts. Pārbaudītas kanonisko failu kontrolsummas un avāriju mape. Saglabāta iepriekšējā kanoniskā servera kopija un jauktais kļūdu žurnāls.

Klientā vēl jāpārbauda viss 20 punktu skrējiens, naga uzvedība maršrutā, tekstu precīzais laiks un redzamība, reāla Faceless cīņa, pavadoņa nogalināšanas ieskaite un atgriešanās pie Megs. Iepriekšējam `25122` saglabāta sava Ace loma.

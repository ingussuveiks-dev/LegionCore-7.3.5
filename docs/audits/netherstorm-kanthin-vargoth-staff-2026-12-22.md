# Summoner Kanthin’s Prize (10209)

Vietējā TDB 735.00 world arhīvā *Glacius’s Stone* 28479 vienmēr dod Summoner Kanthin 19657. Darba datos viņam bija 49,5732%, un akmeni retos gadījumos deva arī Sunfury Conjurer un Sunfury Bowman. Pēc kvesta atmešanas akmens palika somā. Kvesta izsniegtais zizlis tika izņemts, un Ravandwyr esošajai aizstāšanas sarunas izvēlei trūka darbības. Bez zižļa spēlētājs nevar atkārtoti izsaukt kvesta devēju.

Migrācija `2026_12_22_18_kanthin_glacius_and_vargoth_staff.sql` atjauno Kanthin garantēto laupījumu un akmens izņemšanu pēc kvesta atmešanas. Ravandwyr 19217 saglabā savu sarunas izvēli un piešķir vienu zizli ar esošo SmartAI inventāra darbību. Vēsturiskā aizstāšanas burvestība 35378 vietējā 26972 katalogā nav pieejama. Izvēles attēlošanai un izpildei ir vienādi stāsta nosacījumi. Zizlis nedrīkst jau atrasties somā vai bankā. Pēc Kanthin nodošanas aizstāšana vēl pieejama, kamēr *Ar’kelos the Guardian* 10176 nav nodots, jo arī pēdējo kvestu piedāvā izsauktais tēls.

## Serveris

Zonde izmantoja Ravandwyr sākotnējo kvesta pieņemšanu, īsto priekšmeta lietošanas paketi un burvestības 34372 izsaukto Vargoth tēlu. Pārbaudīja priekšnosacījumu, laupījuma liegumu bez kvesta, mājdzīvnieka pēdējo sitienu, akmens un zižļa izņemšanu atmetot, aizstāšanu, atkārtotu pieņemšanu, spēlētāja pēdējo sitienu un nodošanu. Pēc tam zonde atkal dabūja zizli, pieņēma 10176 no izsauktā tēla, nogalināja īsto Ar’kelos 19494 un nodeva kvestu pie īstā Vargoth 19481. Pārbaudīts, ka nederīga vai atkārtota sarunas izvēle nedod otru zizli un ka aizstāšana pēc 10176 nodošanas ir slēgta. Bankas nosacījums pārbaudīts datubāzes rindās.

Pirmajā labotajā zondē 10176 atlīdzības atzīmei līdzās bija aktīvs testa kvesta ieraksts. Pāreja uz īsto Ar’kelos cīņu un nodošanu novērsa šo testa kļūdu. Nākamajā reizē pagaidu laupījuma tabulai trūka Ar’kelos rindu. Ar pilno attiecīgā radījuma laupījumu gala zonde pabeidzās bez jaunas avāriju, servera vai datubāzes kļūdu diagnostikas. Pirmais MySQL mēģinājums atklāja `INSERT … SELECT` sintakses kļūdu, pēc kuras labotā migrācija izturēja divkāršu piemērošanu.

Darba serveris ielādēja migrāciju un aizvērās ar kodu 0 bez jaunas diagnostikas. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Katalogā mainījās 10209 un seši saistītie zižļa ķēdes kvesti. Atvērtie laupījuma priekšmetu izņemšanas atradumi samazinājās no 2 861 līdz 2 860.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-22-vargoth-staff/` saglabātas 144 datnes ar pārbaudītām kontrolsummām, tostarp abu laboto zondes kļūdu sākotnējā izvade. Diagnostikas manifesta SHA-256 ir `00509B00A44CD91FDE5994A856C8F4D3A9D0E8E1666BACEC3E477DFC582F7F7C`. Noņemti trīs pagaidu būves faili ar 66 592 905 baitiem. Dzēšanas manifesta SHA-256 ir `7C9661DE6FCDA77D85606A99FD70C4BBAB4BC2409571F8EA1182345AB45224DF`.

## Klients

Atvērtas faktiskā zižļa sarunas, inventāra un izsaukuma attēlojuma, cīņas un nodošanas pārbaudes. Pagaidu native zondē nebija pārbaudīta pilna soma vai bankas darījums.

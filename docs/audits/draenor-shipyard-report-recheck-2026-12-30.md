# Shipyard Report piedāvājums un nodošana

Alliance `39422` pēc *The Assault Base* `38445` atlīdzības piedāvā Exarch Yrel (`90309`). Horde `39423` pēc `37935` atlīdzības piedāvā Draka (`90481`). Tests abām frakcijām ieguva priekšnoteikuma atlīdzību parastajā servera ceļā un pārbaudīja attiecīgā ziņojuma piedāvājumu komandiera kvesta izvēlnē. Serveris atteica pieņemšanu tēlam bez priekšnoteikuma un tēlam, kurš jau nodevis savas frakcijas *Naval Commander*.

Pieņemtais ziņojums bija gatavs nodošanai pie doku būvdarbu vadītāja. Komandieris Tanaan atlīdzību neizsniedza, un pēc kvesta atmešanas komandieris ļāva pieņemt ziņojumu vēlreiz. Servera kartes piekļuves pārbaude liedza ieeju pretējās frakcijas dokā. Pārbaudīti abi pretējās frakcijas NPC izvietojumi, un katram bija piesaistīta tikai sava ziņojuma nodošana.

Pēc parastās kartes pārejas Alliance nodeva ziņojumu Merreck Vonder (`93822`) Lunarfall (`1473`), Horde nodeva ziņojumu Rolosh Wavechaser (`94789`) Frostwall (`1474`). Abi ziņojumi parādījās attiecīgā saņēmēja kvesta izvēlnē. Atkārtots atlīdzības pieprasījums papildu naudu nepiešķīra. Abas kvesta atlīdzības apstiprinātas izolētajā datubāzē, pēc tam izņemtas astoņas testa atlīdzības rindas. Testa kuģubūvētavām izmantots iepriekš pārbaudītais apmaksātās būves stāvoklis.

Darba servera datubāzē pārbaudītas abas izlaistās migrācijas un Horde angļu noklusējuma teksts ar saglabātu krievu tulkojumu. Darba servera labojums nebija vajadzīgs. Marķieru un dialoga attēlojums vēl jāpārbauda spēles klientā.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Servera testā un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-report-recheck` pārbaudītas 58 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `D0B084A9B7230B042E9DE8BBFE29F34A463047C9AF9157388F9E476308453C98`. Izdzēsti trīs lieki testa būves faili, kopā 67 014 910 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `A85F9D87E563CF45C653187A35BA76D4B7BD0CDAB923FA7C9E0D0042B1B565AC`.

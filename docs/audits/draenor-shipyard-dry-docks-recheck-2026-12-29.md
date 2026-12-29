# Let’s Get To Work un Shipbuilding abās kuģubūvētavās

Lunarfall Shipyard (`1473`) kvestu *Let’s Get To Work* (`39082`) piedāvā Architect Merreck (`93822`). Frostwall Shipyard (`1474`) atbilstošo kvestu (`39236`) piedāvā Foreman Rolosh (`94789`). Vajadzīga attiecīgā *All Hands on Deck* atlīdzība un ierašanās savā kuģubūvētavā. Solog Roark (`94429`) pieņem ziņojumu un piedāvā katras frakcijas *Shipbuilding* (`39054` vai `39241`). Servera tests pārbaudīja atteikumu pirms apmaksātās būvniecības, ārpus sava doka un otras frakcijas rasējuma kvestam.

Kvestu pieņemot un mēģinot to nodot būvdarbu vadītājam, testa tēlam palika sākotnējie 37 Oil. Nodošana Roarkam pievienoja tieši 300 Oil (`1101`). Atkārtots atlīdzības pieprasījums atstāja 337 Oil.

Ar pilnām somām serveris atteica *Shipbuilding* pieņemšanu. Atbrīvojot vienu vietu, spēlētājs pieņēma kvestu un saņēma vienu rasējumu `127268`. Roark atteica nodošanu, kamēr rasējums vēl bija neizlasīts. Atmetot kvestu, rasējums no somām pazuda, un atkārtota pieņemšana deva vienu jaunu eksemplāru. Parastā priekšmeta lietošanas apstrāde ar burvestību `186231` patērēja rasējumu un ierakstīja vienu ieskaiti Alliance kritēriju kokā `43994` vai Horde kokā `43771`. Roark pieņēma pabeigto kvestu abos dokos.

Pirmais tests apstiprināja atlīdzības apjomu atmiņā. Testa sesijas režīms, kas nepieciešams izolētajai kartes pārcelšanai, bija atslēdzis valūtas saglabāšanu. Pēc pārcelšanas tests tagad atjauno parasto saglabāšanu. Atkārtotā pārbaude datubāzē atrada abiem tēliem 337 Oil un abus katras frakcijas atlīdzības ierakstus. No privātās datubāzes izņemtas astoņas testa atlīdzības un divi valūtas ieraksti. Darba servera labojums nebija vajadzīgs. Klientā vēl jāpārbauda kvesta marķieri, dialogs un rasējuma lietošanas attēlojums.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Noslēdzošajā testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-dry-dock-recheck` pārbaudītas 92 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `CD82AF6D4BD760DC0B8F5C59458E876F0A098CE25388183724A4F9AA9177FA6E`. Izdzēsti trīs lieki testa būves faili, kopā 65 951 383 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `3F29C24C2F60E35E2DFA79684906D267C53DA64477FB280E5370D537988D11EE`.

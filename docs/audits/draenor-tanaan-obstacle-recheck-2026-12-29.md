# Obstacle Course dokumentu secība un atkārtošana

Alliance `38436` pie Yrel un Horde `37890` pie Draka ir pieejams pēc attiecīgās *The Invasion of Tanaan* atlīdzības. Katrā no abiem servera testiem divi vienas frakcijas spēlētāji izmantoja vienus un tos pašus dokumentus. Oriģinālie objekti ir *Letter from Kilrogg* (`240888`, izvietojums `117092`) un *Magril’s Journal* (`240889`, izvietojums `117101`).

Pirmais spēlētājs sāka ar vēstuli, otrais ar žurnālu. Abās frakcijās abi objekti piešķīra savu vienu ieskaiti gan caur objekta lietošanu, gan caur lietošanas apstiprinājumu. Atkārtoti klikšķi skaitu nemainīja, un dokumenti palika pieejami nākamajam spēlētājam. Viena dokumenta ieskaite atstāja kvestu nepabeigtu. Pirms pieņemšanas un ārpus objekta darbības attāluma ieskaite netika piešķirta.

Atmetot kvestu pēc pirmā dokumenta, abi mērķi jaunajā mēģinājumā sākās no nulles. Abi spēlētāji katrā frakcijā pabeidza un nodeva kvestu pie attiecīgā izlūka `91923` vai `90238`. Datubāzē apstiprināta katra spēlētāja atlīdzība. Izlūki saglabā *In, Through, and Beyond!* piedāvājuma saites. No privātās datubāzes izņemtas astoņas testa atlīdzības rindas.

Darba servera labojums nebija vajadzīgs. Dokumentu un marķieru attēlojums vēl jāpārbauda spēles klientā. Fel Defense Cannon secība ir nākamais audita gadījums.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Servera testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-obstacle-recheck` pārbaudītas 59 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `2238D3E1FA2DF723917090739FC0C50404150B543335AAC11D7692B1C9E982C7`. Izdzēsti trīs lieki testa būves faili, kopā 66 142 388 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `C11EFF899F2472911EA9EEA43844414190868759878EAB18536A975A67EDE9FB`.

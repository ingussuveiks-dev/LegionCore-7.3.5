# The Train Gang lādiņi un detonatori Iron Docks

Darba datubāzē Alliance kvestam `38255` un Horde kvestam `38571` ir trīs lādiņu mērķi `93199`, `93209` un `93210`. Tie attiecīgi izmanto burvestības `184593`, `184604` un `184605`. Katram mērķim vajadzīga viena ieskaite. Abu frakciju detonatori atrodas pie sliedēm Iron Docks zonā `7520`.

Servera tests abām frakcijām caur `CMSG_SPELL_CLICK` pārbaudīja katra lādiņa ieskaiti visās astoņās kombinācijās. Visās septiņās nepilnajās kombinācijās abi detonatora pieprasījumi (`CMSG_GAME_OBJ_USE` un `CMSG_GAME_OBJ_REPORT_USE`) atstāja sprādziena un Roarka mērķus bez ieskaites. Alliance divi gatavi spēlētāji uz vienas kartes katrs saņēma savu ieskaiti, un atkārtots klikšķis to nedublēja.

Kad bija novietoti visi trīs lādiņi, Alliance detonators `240525` ar burvestību `181691` ieskaitīja sprādzienu un Roarku. Horde detonators `241428` ar burvestību `183148` sāka notikumu `44220` un atvēra kravas vagona durvis `117211`. Roarka ieskaite `91333` parādījās pēc sākotnējās 29 sekunžu aiztures, un notikums noņēma auru. Abas frakcijas nodeva uzdevumu attiecīgajam Roarkam `91242` un pieņēma *Hook, Line, and... Sink Him!* (`38256` vai `38572`).

Horde kvesta atmešana noņēma auru. Iepriekšējā mēģinājuma aizturētais notikums jaunajam mēģinājumam ieskaiti nepiešķīra. Pēc atkārtotas lādiņu novietošanas un detonēšanas jaunais mēģinājums saņēma vienu Roarka ieskaiti. Izolētajā datubāzē izņemtas četras testa atlīdzības rindas. Darba servera kodam un datiem labojums nebija vajadzīgs. Sprādziena un ainas attēlojums, skaņa un pārvietošanās starp lādiņiem vēl jāpārbauda spēles klientā.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Pārbaudēs un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-train-gang-charges` pārbaudītas 93 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `AB12F888D6B20BA7AEA920CE92AE4B6DB8602978BAD0B824BA033B02089A8B8E`. Izdzēsti trīs lieki testa būves faili, kopā 66 000 135 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `98A999CB062E8C9A5A642409EC40958FD0C6EA07086C7D63BF49FE9A64F9D8D2`. Saglabātas abas jaunākās atkāpšanās versijas.

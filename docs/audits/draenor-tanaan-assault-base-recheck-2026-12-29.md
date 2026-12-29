# The Assault Base pavadoņa un karoga atjaunošana

Alliance `38445` un Horde `37935` serverī atvērās pēc attiecīgā *In, Through, and Beyond!* atlīdzības. Pieņemšana izsauca Naielle (`91929`) vai Mutumba (`90466`). Pavadoņi izgāja sākotnējo servera maršrutu un izveidoja karogu savā vietā. Karogs izmantoja pavadoņa privāto redzamību un sadursmes ģeometriju. Otrs testa spēlētājs pie tā nevarēja palaist ainu.

Alliance karogs `241036` palaida ainu `1022`, Horde karogs `240006` ainu `1021`. Parasts ainas notikums, atcelšana un vecais pabeigšanas pieprasījums karogu neieskaitīja. Horde pārbaudē kvesta atmešana ainas laikā atcēla veco pavadoni, karogu un ainu. Atkārtoti pieņemot kvestu, pavadonis izgāja maršrutu no jauna.

Pēc ainas atcelšanas testā izņēma sākotnējo karogu un saglabāja maršrutā nopelnīto pavadoņa ieskaiti. Jaunā testa sesijā serveris ar parasto kvesta ielādi atjaunoja pavadoņa ieskaiti un gaidāmo karoga mērķi. Atkārtoti ieejot apgabalā, serveris atjaunoja privāto karogu. Jaunās ainas pabeigšana deva vienu ieskaiti `90374`. Yrel `90309` un Draka `90481` pieņēma attiecīgā kvesta nodošanu. Privātajā datubāzē pārbaudītas abas atlīdzības, pēc tam izņemtas četras testa atlīdzības rindas.

Pirmajā pārbaudē testa ielādē trūka abu nākamā *Shipyard Report* kvesta veidņu jau ielasītajām nodošanas saitēm. Pēc veidņu pievienošanas tests atkārtots ar to pašu spēles loģiku. Darba servera labojums nebija vajadzīgs. Ainas atskaņošana, bāzes attēlojums un pilns klienta pieslēgšanās cikls vēl jāpārbauda spēles klientā.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Atkārtotajā servera testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-assault-base-recheck` pārbaudītas 89 datnes, ieskaitot sākotnējo ielādes diagnostiku. Saraksta `diagnostics-manifest.csv` SHA-256 ir `9B40D5069695BB70BF140AF721E026E36C4A42D1EAB670A80E82BEA5D2A6C58A`. Izdzēsti trīs lieki testa būves faili, kopā 67 018 855 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `F921D5A7768B1E101F5D9223CFF3A896F34CEB6AFD034C779D0D3A5292FB7377`.

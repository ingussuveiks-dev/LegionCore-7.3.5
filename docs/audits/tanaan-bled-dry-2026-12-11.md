# Tanaan ievada Bled Dry

Horde kvestam 34421 un Alliance kvestam 35240 atjaunota abu Heartblood būru atvēršana un ieskaite. Dienvidu būris 229352/105871 izsauc 159127 un ainu 625, austrumu būris 229353/105872 izsauc 159126 un ainu 624. Horde saņem 85141 un 78529. Alliance saņem 82871 un 85142. Abi objekti atrodas kartē 1265, zonā 7025 un fāzē 3209.

## Cēlonis un labojums

26972 `Lock.db2` rindā 93 ir atvēršanas prasība 12. Burvestības 6477 efektam 2266 ir atvēršanas darbība 33 ar atbilstošo vērtību 12. Izolētā sākotnējā pārbaudē parastā `CMSG_CAST_SPELL` pakete aktivizēja būri, bet ainas un mērķa skaitītāji palika nullē. Standarta goober ceļš izsauca `GameObject::Use`, savukārt būru skripts izpildīja atbrīvošanu tikai no `GossipHello(true)`.

Pēc parastās slēdzenes validācijas 6477 izsauc esošo atbrīvošanas skriptu tikai abiem sākotnējiem būriem. Skripts pārbauda dzīvu spēlētāju, fāzi, attālumu un nepabeigtu savas frakcijas kvestu. Pēc veiksmīga ainas burvestības izsaukuma būris dod savu mērķi vienreiz. Būra paziņojuma un tiešās lietošanas paketes ir pārbaudītas arī bez atvēršanas burvestības. Datu migrācija šim labojumam nebija vajadzīga.

## Pārbaudes

Izolētais `NativeDraenorLevelingCombat` pārbaudīja abu frakciju piedāvājumu un abus sākotnējos būrus. Pārbaudīta atvēršana pirms kvesta pieņemšanas un no 35 jardiem, tieša un report-use pakete, pareizā atvēršana, katras ainas publicēšana, vienreizēja ieskaite pēc atkārtotas atvēršanas un viena Khadgar atlīdzība. Shēma bija izolēta. Iepriekšējās Tanaan un Draenor maršrutu pārbaudes atkārtotas ar tām pašām bibliotēkām. Klientā vēl jāapstiprina atvēršanas animācija un abu ainu attēlojums.

Gala worldserver būvē sasaistīti jaunie `SpellEffects.obj` un `dark_portal.obj`. Pēc izvietošanas `worldserver.exe` SHA-256 bija `490665398F94A425F21A2130794113315993744BA97AE417B95443B3F017BEB0`. Darba worldserver un bnetserver sasniedza gatavību un korekti aizvērās ar kodu 0. Nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`. Pierādījumi un pagaidu būvju noņemšanas saraksts glabājas `build-extractors/bin/Release/fixed/2026-12-11-draenor-quest-batches-tenth`.

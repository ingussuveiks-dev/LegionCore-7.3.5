# Lost Isles — Up, Up & Away! (14244)

## Labojums

Rocket Sling 196439/101262 atver sākotnējo izvēlni 10808 spēlētājam ar aktīvu kvestu. Izvēle izsauc raķeti 36505 ar sākotnējām burvestībām 68806/68804 un iesēdina tās izsaucēju sēdvietā 0. Šī sēdvieta neizmanto transportlīdzekļa vadības efektu, tāpēc agrākais skripts pēc izkāpšanas neatdeva spēlētājam vadību.

Raķete saglabā savu astoņu punktu maršrutu. Sasniedzot astoto punktu, tā izmanto šī punkta koordinātas izkāpšanai, atdod vadību spēlētājam un pēc izkāpšanas piemēro sākotnējo burvestību 66127, kas ieskaita mērķi 50046. Ieskaiti saņem dzīvs raķetes izsaucējs, kurš joprojām atrodas sēdvietā 0 un pilda to pašu kvesta mēģinājumu. Ja spēlētājs atsakās no kvesta vai agrāk zaudē sēdvietu, raķete tiek aizvākta bez ieskaites. Dzīvs spēlētājs, kas joprojām atrodas kartē un kam jau nenotiek pārvietošana, tiek atgriezts raķetes starta vietā.

## Servera pārbaudes

- Pirms labojuma spēlētājs izkāpa un saņēma ieskaiti, bet vadība palika pie raķetes. Atsakoties no kvesta lidojumā, spēlētājs palika sēdvietā un izsauktā raķete nepazuda.
- Pēc labojuma pārbaude pieņēma Farewell, For Now (14445) pie Thrall 36188/190064, nodeva to sākotnējai Sassy Hardwrench 36425/190086 un pieņēma 14244. Īstā palaišanas izvēlne iesēdināja spēlētāju īstajā raķetē. Pēc lidojuma serveris konstatēja vienu ieskaiti un atjaunotu spēlētāja vadību 0,85 jardu attālumā no maršruta beigu punkta. Foreman Dampwick 36470/240739 pieņēma kvesta nodošanu.
- Pārbaudē ar atteikšanos no kvesta lidojuma laikā vecā raķete pazuda un spēlētājs atgriezās startā ar atjaunotu vadību. Pēc atkārtotas pieņemšanas palaišana izveidoja citu raķeti ar nulles progresu. Priekšlaicīga servera izsēdināšana aizvāca šo raķeti un atstāja kvestu aktīvu ar nulles progresu.
- Atkārtoti izpildījām iepriekšējā Warchief’s Revenge maršruta un 53 kvestu kataloga pārbaudes. Pārbaudījām izpildfailā sasaistīto raķetes kodu gan pirms uzstādīšanas, gan kanoniskajā worldserver.exe. Pēc pārbaudēm nebija jaunu avāriju, datubāzes kļūdu vai servera brīdinājumu.
- Kanoniskais worldserver sasniedza gatavību un pabeidza darbu ar kodu 0. Pierādījumi saglabāti lokāli mapē build-extractors/bin/Release/fixed/2026-12-21-lost-isles-sling. Ar SHA-256 pārbaudīti 177 arhivētie faili. Dzēsti 12 lieki testa būvju un vecas atkāpšanās kopijas faili, atbrīvojot 559 045 077 baitus. Dzēšanas saraksts ir deleted-build-files.json.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda kameras pārslēgšanās, lidojums, piezemēšanās, vadības atgūšana un saruna ar Foreman Dampwick. Servera pārbaude izmantoja parasto izsēdināšanas ceļu, lai atveidotu sēdvietas zaudēšanu. Atvienošanās un atkārtota pieslēgšanās lidojuma laikā klientā vēl nav pārbaudīta.

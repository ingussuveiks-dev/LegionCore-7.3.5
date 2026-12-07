# Armory 36058 bezmaksas zīmogs

Kristen Stoneforge 77377 Lunarfall un Grun’lek 79815 Frostwall piedāvā vienu bezmaksas *Seal of Inevitable Fate* (1129), ja spēlētājam pieder aktīva trešā līmeņa Dwarven Bunker vai War Mill ēka. Saruna izmanto sākotnējo klienta teksta ierakstu 87548, kas darba hotfix datos ir ar būvi 26124. 36058 saglabā slēpto iknedēļas kvīti. Kvīti ar pašu zīmogu saglabā vienā transakcijā. Bezmaksas zīmogs izmanto vienu no trim iknedēļas iespējām, un 20 zīmogu atlikuma dēļ sarunas izvēle nav pieejama. [Blizzard Legion labojumi](https://worldofwarcraft.blizzard.com/en-gb/news/20195220/patch-hotfixes-august-12) · [Garnizona atlīdzība](https://www.wowhead.com/guide/raiding/gear/acquiring-seals-of-inevitable-fate-for-tier-18-bonus-rolls)

26972 `GarrBuilding`, `GarrPlotBuilding` un `GarrSiteLevelPlotInst` dati apstiprina ēku 10 un divus lielos laukumus 23 un 24 abām frakcijām. NPC novietojumi rekonstruēti no četriem saglabātajiem otrā līmeņa novietojumiem, pārbaudot grīdu un tuvāko redzamo pieeju ar faktiskajiem trešā līmeņa ēku modeļiem 224550 un 230409. Precīzie vēsturiskie trešā līmeņa stāvpunkti arhīvos nav atrasti.

| Garnizons | Laukums | NPC augstums | Tuvākās pārbaudītās pieejas augstums |
| --- | --- | --- | --- |
| Lunarfall 1159 | 23 | 79,8602 | 79,8715 |
| Lunarfall 1159 | 24 | 79,8578 | 79,8886 |
| Frostwall 1153 | 23 | 132,562 | 132,726 |
| Frostwall 1153 | 24 | 132,700 | 132,969 |

Serveris pārbauda NPC identitāti un piederību konkrētajai ēkai, garnizona īpašnieku, līmeni, attālumu un redzamības līniju. Izvēlei jāatbilst tieši izsniegtajai NPC sarunai. Šo kvīti nevar saņemt ar parasto kvesta pieņemšanas vai atlīdzības pieprasījumu. Abu aktieru `Scraps of Iron` un `Scrap Meltdown` saites saglabājas.

## Servera pārbaudes

- Iepriekšējais izpildfails ar sākotnējiem datiem visos četros laukumos izveidoja trešā līmeņa ēku bez kvesta NPC. Izlabotais servera tests izveidoja ēku un NPC ar `Plot::CreateGameObject` un izmantoja parastās sarunas atvēršanas un izvēles paketes. Katrā no četriem gadījumiem saņemts viens zīmogs bez maksas, saglabāta 36058 kvīts un saglabājies tukšs kvesta žurnāla slots.
- Pārbaudīti 99. līmenis, otrā līmeņa ēka, garnizona viesis, neaktīva ēka, NPC, kas vairs nepieder laukumam, izvēle bez piedāvājuma, tieša kvesta atlīdzības pakete, atkārtota sarunas izvēle, pilns zīmogu atlikums un kopīgais nedēļas limits. Izolētā datubāzē pārbaudīta kvīts un valūtas saglabāšana, īstais nedēļas kvīšu ielādētājs pēc atkārtotas pieslēgšanās un piedāvājuma atjaunošanās pēc nedēļas atiestatīšanas.
- Atkārtoti izpildīta Sealing Fate pārbaude visām deviņām maksas pakāpēm katrai frakcijai. Atkārtota Armory migrācijas pielietošana izolētajos datos deva identisku nolasījumu. Izolētie oriģinālie dati atjaunoti, testa tēlu ieraksti iztīrīti un MariaDB korekti apturēta ar kodu 0.
- Agrīnajos mēģinājumos pārbaudē trūka garrison misiju un sarunu kartes punktu ielādes atkarību. Tās ielādētas, un atkārtotā sākotnējā un izlabotā pārbaude pabeigta bez jaunām avārijām, servera brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem. Pirmais pieejas mērījums pie Lunarfall 23 trāpīja paaugstinātā virsmā. Testā pārbaudīti grīdas un redzamības nosacījumi vairākos virzienos, un pārējās derīgās pieejas apstiprinātas visās četrās vietās.
- Pagaidu `worldserver.exe` SHA-256 ir `9217C6814F7310F1C8BC505C848771CE7199CCF71DDE60BFB78CD4C0358BB579`. Pārbaudīti gala saites izsaukumi no `Player.obj`, ieskaitot saglabāto nedēļas kvīti un iepriekšējās Ashran pirkumu pārbaudes.

## Izvietošana

Pēc spēlētāja serveru izslēgšanas pārbaudītais izpildfails un saites bibliotēka tika pārcelti uz darba vidi. Kanoniskās būves SHA-256 ir `9217C6814F7310F1C8BC505C848771CE7199CCF71DDE60BFB78CD4C0358BB579`. MySQL reģistrēja migrāciju `2026_12_07_15_armory_seal.sql` kā `RELEASED` ar SHA-1 `EB62361560D1BB21034166880020F6D8C659286F`. Pārlasīti visi četri ēkas 10 NPC izvietojumi, 36058 atlīdzība un iepriekšējās četras NPC piedāvājumu saites. Kanoniskajā izpildfailā pārbaudīti Armory izsaukumi, serveris sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem.

137 izolētās diagnostikas faili saglabāti `build-extractors/bin/Release/fixed/2026-12-07-armory-seal-staged/`. Manifesta SHA-256 ir `83F74630024FA97507A09CC55EC6CAD46279FEEF5C9060A5BCBE69B16168FD4A`. Noņemti septiņi testa faili, atbrīvojot 740 027 056 baitus. Pēc izvietošanas vēl 23 diagnostikas faili arhivēti zem `fixed/2026-12-07-armory-seal-deployed/`. Manifesta SHA-256 ir `8ADB5BF1198C718DD6B56C8CF953714E8C27761EA79D39CDD85AB2193704676E`. Noņemtas trīs pagaidu būves kopijas, atbrīvojot vēl 388 369 430 baitus. Saglabātas iepriekšējās darba būves atjaunošanas kopijas un esošais jauktais 6 256 baitu kļūdu žurnāls.

Piedāvājuma loga attēlojums un faktiskā pieiešana pie NPC vēl jāpārbauda klientā.

# 90.–100. līmeņa kvestu sākšana un nodošana

Atjaunoti četri piedāvājumi, salīdzinot darba datubāzi ar TDB 735.00 saitēm, izvietojumiem, mērķiem un laikabiedru maršrutiem.

| Kvests | Atjaunotais piedāvājums | Esošā nodošana |
| --- | --- | --- |
| *Nithogg’s Tribute* 42445 | Intact Greatstag Antler 250536 pēc `Plight of the Blackfeather` 42444 | Cukkaw 107498 |
| *Moist Around the Hedges* 42857 | Moist Grizzlecomb 251425 Grizzleweald | Old Grizzleback 109631 |
| *The Southern Wilds* 35444 | Farmer Gehaar 82256 | Prelate Reenu 76200 |
| *Bringing the Bass* 37961 | Drix Bassbolter 91072 Frostwall | Drix Bassbolter 91072 |

*Nithogg’s Tribute* un *Singed Feathers* var pieņemt pēc `Plight of the Blackfeather` un nodot jebkurā secībā. *Dances With Ravenbears* piedāvājumam vajadzīgas abas atlīdzības. Pārbaudīti izvietoti lielbrieži, ērgļi un pazemes grelli ar kvesta priekšmetiem. *Moist Around the Hedges* savācams no grelliem. Abos TDB arhīvos atradās savācamā augļa 251419 veidne. Sākotnējās izkaisīto augļu stāvvietas šajos arhīvos un klienta kartes objektu datos neatradās. [Stormheim ceļvedis](https://www.wow-pro.com/stormheim-horde/) · [Val’sharah ceļvedis](https://www.wow-pro.com/valsharah-neutral/)

Fermerim bija piesaistīts Luari variants 35450. Luari piedāvājums un Lunarfall variants 35459 saglabāti. *Crippled Caravan* 33786 tagad pieņem jebkura no trim variantiem saņemtu atlīdzību, ieskaitot iepriekš saņemtu 35450 atlīdzību. [WoD maršruts](https://www.wow-pro.com/alliance-shadowmoon-valley-draenor-source-code/) · [2015. gada pieraksts ar trim atšķirīgām sākšanas vietām](https://www.wowinterface.com/forums/archive/index.php/index.php/t-51498.html)

*Bringing the Bass* abām frakcijām ir savs esošais Garnizona aktieris. Pārbaudīti abi izvietotie priekšmetu objekti un trīs pretinieku laupījuma avoti. Horde piedāvājumam izmantots esošais Frostwall izvietojums un kvesta rasu maska. Alliance piedāvājums 38356 palika pie Fix “Smallie” Biggswrench. [6.1 piedāvājuma un atlīdzības pieraksts](https://www.wowhead.com/news/garrison-jukebox-and-music-roll-guide-ethereal-apexis-items-in-6-1-iron-docks-6-246359)

*Huge Stormrays* visi trīs izvietojumi, 12 stundu ieraksti, fāzes un laupījums pārbaudīti darba datubāzē. Iepriekšējās abpusējās servera regresijās izmēģināti visi trīs izvietojumi līdz atlīdzībai. [Makšķerēšanas audits](legion-fishing-world-quests-2026-12-05.md)

## Datu atlase un diagnostika

Atkārtoti izlasīti 5 545 aktīvi un 13 atspējoti kvesti. Salīdzinājumā ar iepriekšējo atlasi izsekoti 22 LFG un 19 scenāriju atlīdzības ieraksti, kuru mērķis ir tieša instances atlīdzība. Šiem ierakstiem bija atzīmēta gan trūkstoša sākšana, gan trūkstoša nodošana. Scenāriju pārbaudē izmantoti 7.3.5 beigu un bonusa posmi, spēkā esošie labojumi un servera izņēmumi manuālajai nodošanai. Pēc šo ierakstu izsekošanas un četru piedāvājumu atjaunošanas paliek 2 110 sākšanas un 308 nodošanas ceļi, kuriem vajag papildu pierādījumus. Pārbaudes apjoms ietver 132 vēsturiskās piedāvājumu vai nodošanas saites ar pašlaik izvietotiem aktieriem vai objektiem. Saites uz agrāku režīmu un vēsturiskajiem ierakstiem prasa atsevišķu izvērtēšanu.

Sekmīgas 15 auditora pārbaudes. SQL regresijā pārbaudītas 16 datu pazīmes sākotnējā stāvoklī, pēc pirmās migrāciju piemērošanas un pēc atkārtotas piemērošanas pagaidu tabulās. Tās pašas 16 pazīmes apstiprinātas darba datos. Agrīnā testa vaicājumā laupījuma režīms 0 bija izlaists. Vaicājums koriģēts pēc servera laupījuma apstrādes, kas 0 pieņem jebkurai grūtībai. Atkārtoti nolasīti seši pretinieku un divi lāžu priekšmetu avoti.

Darba MySQL migrācijas 03, 04 un 05 reģistrēja kā `RELEASED`, un SHA-1 sakrita ar repozitorija failiem. Kanoniskais `worldserver.exe` ar SHA-256 `F68EC19523DB29FC424204EED7D2B82F8C5CAECF2BBA98C68D8912257F9A158A` sasniedza gatavību un noslēdzās ar kodu 0. Netika konstatētas jaunas avārijas, servera kļūdas, brīdinājumi vai `DBErrors.log` ieraksti. Izpildfailu un konfigurācijas kontrolsummas sakrita pirms un pēc pārbaudes. Diagnostikas kopijas un manifests saglabāti `fixed/2026-12-06-quest-offer-routes/`. Manifesta SHA-256 ir `888646473472667163B9FDC2CE43B7049BE423BA61B7C633BA7B41E3652C2BE0`. Šajā reizē pagaidu servera izpildbūves neveidoja. Faktiska jauno piedāvājumu atvēršana, pārvietošanās, loms un kvesta atlīdzība spēles klientā vēl nav novērota.

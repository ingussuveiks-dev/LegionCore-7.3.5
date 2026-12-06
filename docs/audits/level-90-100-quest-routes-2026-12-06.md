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

## PvP atlīdzības un vēsturiskās kvestu ķēdes

`pvp_reward` un `Battleground::PlayerReward` saista 24 aktīvus ierakstus ar mača atlīdzību. Katram pārbaudīta frakcija, uzvaras vai zaudējuma iznākums un konfigurētais 110. līmeņa PvP slieksnis. Audita atlasē šie ieraksti nokļuva kvesta veidnes minimālā līmeņa 90 dēļ. Serveris izmanto atlīdzības ierakstu tieši pēc mača, tāpēc pārbaude šiem ierakstiem vairs nemeklē piedāvājuma un nodošanas NPC.

Izsekoti arī 18 Pandaria un 13 Draenor `A Worthy Challenge` ieraksti ar Challenge Mode kvestu tipu 85 un deviņi Pandaria leģendārā apmetņa ķēdes ieraksti. Blizzard apraksta abu Challenge Mode sezonu un apmetņa ķēdes slēgšanu pirms Legion. Audits atzīmē 40 pārbaudītos ierakstus kā vēsturiskus un saglabā parastos pārbaudes signālus, ja tiek atrasts darbojošs piedāvājums vai tieša atlīdzība. [6.0.2 izmaiņas](https://worldofwarcraft.blizzard.com/en-gb/news/16279304/the-iron-tide-602-patch-notes) · [Draenor Challenge Mode beigas](https://wow-site-bwa-production-eks-prod-use1-01.worldofwarcraft.blizzard.com/en-gb/news/20175676/times-running-out) · [Apmetņa ķēdes slēgšana](https://worldofwarcraft.blizzard.com/en-us/news/15910699/legendary-cloak-quest-last-chance-black-prince-buff-extended)

Jaunajā tikai lasāmajā atlasē paliek 2 046 sākšanas un 284 nodošanas ceļi, kuriem vajag papildu pierādījumus. Pārbaudīti visi 24 PvP ieraksti un atšķirīgie Alliance un Horde zaudējuma lauku nosaukumi. Visas 17 auditora pārbaudes sekmīgas. Pēc atkārtotās atlases nebija jaunu servera kļūdu vai avāriju. [Grizzleweald augļu izvietojums](grizzleweald-fruit-2026-12-06.md)

## Zvejas rotācijas un vēsturiskās atlīdzības

Atjaunotas trīs `Lively Stormrays` rotācijas un seši papildu zvejas varianti. Visi deviņi izturēja servera puses pārbaudi no kvesta atbloķēšanas līdz atlīdzībai ar vienu sākotnējo baru katrai frakcijai. Atkārtoti pārbaudīta ielāde kanoniskajā serverī. [Makšķerēšanas audits](legion-fishing-world-quests-2026-12-05.md)

Golden Lotus 5.4 salīdzinājumā izsekoti astoņi vecās reputācijas ķēdes un 15 veco elites dienas uzdevumu ieraksti. Aktīvie Setting Sun Garrison dienas uzdevumi paliek parastajā audita atlasē. Nosaukumi, precīzie ID un spēles režīmi sasaista vēl 36 Pandaria un 33 Draenor ierakstus ar agrāko Challenge Mode medaļu vai mierinājuma atlīdzībām. Legion `Challenge` apbalvošana lieto jaunā režīma lādes, mantu skaitu un atslēgas, un tiešas atlīdzības saites auditā joprojām ir ar prioritāti. [Blizzard 5.4 izmaiņas](https://wow-site-bwa-production-eks-prod-use1-01.worldofwarcraft.blizzard.com/en-us/news/10624922/patch-54-destruction-of-the-vale-of-eternal-blossoms) [5.4 saglabātie dienas uzdevumi un agrāko uzdevumu saraksts](https://www.wowhead.com/guide/wowheads-guide-to-the-golden-lotus-and-5-4-changes-1661) [Pandaria sezonas beigas](https://worldofwarcraft.blizzard.com/en-gb/news/16279304/the-iron-tide-602-patch-notes) [Draenor sezonas beigas](https://wow-site-bwa-production-eks-prod-use1-01.worldofwarcraft.blizzard.com/en-gb/news/20175676/times-running-out)

Slēpto 36184 atzīmi izsauc 36179 nodošana Engineer Gazwitz. Esošais SmartAI notikums liek īstajam nodevējam izpildīt burvestību 168974, kuras 7.3.5 efekts 16 uzliek atzīmi. Blakus gadījumam 35028 ir vienreizējs NPC redzamības notikums ar papildu ainas un izsaukuma efektiem. Tam paliek nepieciešama atsevišķa pārbaude vairākiem spēlētājiem.

Pēc zvejas pārbaudes eksportā palika 1 944 sākšanas un 215 nodošanas maršruti, kuriem vēl jāatrod pierādījumi. Visas 21 auditora pārbaudes sekmīgas. Klienta makšķeres darbība un fāžu attēlojums joprojām ir pārbaudāms spēlē.

Pēc `Fjarnskaggl Cluster` 41296, `Flourishing Fjarnskaggl` 41299 un `Bushy Aethril` 41529 atjaunošanas darba datu eksportā paliek 1 941 sākšanas un 215 nodošanas kandidāti. Tie ietver arī slēptus tehniskus ierakstus. Abas frakcijas izpildīja visus trīs labotos uzdevumus ar 7.3.5 servera mijiedarbību. *Slippery Stormrays* 41278 paliek atvērts. Visa 2016. gada video secība rāda Boom Bait savākšanu, papildu darbības pogu, sprādzienu, 24 atsevišķu zivju savākšanu un atlīdzību. Apstiprināti arī 7.3.5 burvestību ID. Precīzi zivju baru izvietojumi un servera mijiedarbības vēl jāatjauno. [Servera vākšanas pārbaude](legion-fishing-world-quests-2026-12-05.md#herbalism-rotācijas-41296-41299-un-41529) [Slippery Stormrays izpēte](legion-fishing-world-quests-2026-12-05.md#slippery-stormrays-41278)

Pēc 29 profesiju pasūtījumu rotāciju atjaunošanas audita kandidātu skaits ir 1 912 sākšanas ceļi un 215 nodošanas ceļi. Visiem 29 pārbaudīti atšķirīgie 7.3.5 pasaules stāvokļi, faktiskais nodošanas apgabals un servera atlīdzība abām frakcijām. [Profesiju pasūtījumu pārbaude](legion-profession-work-orders-2026-12-05.md#29-trūkstošās-pasūtījumu-rotācijas)

## Stormheimas iebrukuma elites

*Arkuthaz* 46006 un *Shel’drozul* 46017 bija sākotnējie pretinieka, kvesta mērķa un fāzes ieraksti. Izvietojumi 11298958 un 11298964 sakrīt ar 7.3.5 fāzēm 7502 un 7504. Rotācijām izmantots pārējo Stormheimas iebrukuma kvestu sešu stundu ilgums. Tās izmanto iebrukuma pasaules stāvokli 13005 un abu `QuestV2CliTask` izteiksmju stāvokļus 13074 un 13083. Fāzēm saglabāts `QUESTTAKEN` un pievienota aktīvas rotācijas prasība.

Izolētā sākotnējā pārbaude apstiprināja, ka abi mērķi un fāzes ir pieejami datos un abām rotācijām trūkst grafika. Migrācija piemērota divreiz ar vienādu iznākumu. Ar `NativeLegionAssaultObjectives.cpp` režīmu `LEGION_ASSAULT_STORMHEIM_ELITES` pārbaudīta iebrukuma aktivizēšana, 7.2 piekļuve, sasnieguma 11473 prasība, fāzes, abu frakciju atlīdzības un fāžu noņemšana, beidzot rotāciju. Sekmīgi 12 atlīdzības gadījumi. Katrā uzdevumā un abām frakcijām izpildīts spēlētāja, mājdzīvnieka un izsauktā pavadoņa pēdējais sitiens. Atkārtoti sekmīgas arī *Zagmothar*, *Shipwreck Cove* un *Farondale* pārbaudes. Pirmais mēģinājums atklāja, ka testā nebija ielādētas abu pretinieku esošās laupījuma tabulas. Pēc to ielādes pārbaude izdevās bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.

Kanoniskais `worldserver` ar PID 29436 ielādēja migrāciju ar SHA-1 `737F794AB6133B2C9DD4CFAF3B8B5CFC44874CE8`, sasniedza gatavību un noslēdzās ar kodu 0. Darba MySQL šis SHA-1 ir reģistrēts ar `RELEASED` un nolasītās rindas sakrīt ar testa datiem. Darba izpildfailu un konfigurācijas kontrolsummas sakrita pirms un pēc pārbaudes. Pēc diagnostikas arhivēšanas un pārbaudes izdzēsti četri pagaidu būves faili ar 191 142 559 baitiem. Diagnostikas un dzēšanas manifests ir `fixed/2026-12-06-stormheim-elite-assaults/`. Arhīva manifesta SHA-256 ir `4044696D20F32ECE0E3B649808C1D3681D740875BE067720ACAE569956C1B85F`.

Jaunajā tikai lasāmajā atlasē *Arkuthaz* un *Shel’drozul* sākšanas un nodošanas ceļi ir izsekoti. Atlase vēl rāda 1 910 sākšanas un 215 nodošanas kandidātus, ieskaitot slēptus, vēsturiskus un tehniskus ierakstus. Faktiska cīņa, pasaules stāvokļu attēlojums kartē un atlīdzības paziņojumi klientā vēl nav novēroti.

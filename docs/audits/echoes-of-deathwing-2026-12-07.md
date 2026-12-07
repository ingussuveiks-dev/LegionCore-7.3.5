# Echoes of Deathwing 39576

Atjaunoti septiņu mērķu ieskaites daudzumi un svari Neltharion’s Vault bonusa uzdevumam. Vietējais 26972 `QuestObjective.db2` apstiprina mērķu ID un daudzumus. TDB 735.00 un 1210.26091 arhīvos sakrīt arī visu septiņu mērķu svari. Līdzšinējās rindas par vienu darbību ieskaitīja mazāk. [Echoes of Deathwing mērķi](https://www.wowhead.com/quest%3D39576/echoes-of-deathwing)

| Mērķis | ID | Daudzums | Punkti par ieskaiti |
| --- | ---: | ---: | ---: |
| Azureback Broodmother | 108014 | 10 | 10 |
| Great Cavernbat | 96287 | 20 | 5 |
| Azureback Broodling | 108009 | 40 | 2,5 |
| Vault Credit | 96588 | 7 | 15 |
| Coldscale Deatheye | 98957 | 10 | 10 |
| Obsidian Deathwarder | 104733 | 10 | 10 |
| King Azureback | 96021 | 7 | 15 |

26972 `QuestV2CliTask` ieraksts prasa pabeigtu *The Path of Huln* 39575, nosacījumu 38892 un 98.–109. līmeni. `AreaGroup` 4401 aptver 7806 un 8096. Pirmais izolētais tests atklāja, ka testa tēlam nebija stāsta atlīdzības. Gala pārbaude vispirms apstiprināja atteikumu bez tās un 110. līmenī, tad pārbaudīja parasto apgabala uzdevuma sākšanu. [Highmountain zonas maršruts](https://www.wow-pro.com/highmountain-neutral/)

Abās frakcijās vienādi 16 faktiski izvietoti Vault pretinieki sākotnēji deva 52 punktus. Pēc labojuma tie sasniedza 100 punktus un izmaksāja 200 Order Resources tieši vienreiz. Pārbaudīti spēlētāja un peta pēdējie sitieni, ieskaite atbilstošam grupas biedram, aiziešana no apgabala un atgriešanās. Tests izmantoja faktiskos servera nāves un atlīdzības ceļus. Klientā vēl jāpārbauda alas maršruts un progresa joslas attēlojums.

Ar vietējo 26972 burvestību kataloga lasītāju atrasts Vault Credit 96588 avots. Burvestības 191346 efekts 90 piešķir šo ieskaiti, un divas darba objektu veidnes 243948 un 243950 izmanto burvestību laukā `Data10`. Darba datos un pārbaudītajos arhīvos šīm veidnēm neatradās atbilstoši izvietojumi, un darba datos nav arī Obsidian Deathwarder 104733 izvietojuma. Abu izvēles avotu darbība paliek nepārbaudīta. Pārbaudītais kaujas maršruts sasniedz atlīdzību ar piecām izvietotajām pretinieku sugām.

Izolētā migrācija piemērota divreiz ar identisku rezultātu. Izolētie oriģinālie dati atjaunoti, testa tēlu ieraksti iztīrīti, un MariaDB korekti aizvērās. Darba MySQL reģistrēja migrāciju 16 kā `RELEASED` ar SHA-1 `C478AF61834C9AC26B7270CB5D6D54AB6877BC0D`. Kanoniskais serveris palaidās un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Atkārtoti nolasīti visi septiņi ieskaites ieraksti. Darba izpildfails saglabāja SHA-256 `9217C6814F7310F1C8BC505C848771CE7199CCF71DDE60BFB78CD4C0358BB579`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-07-echoes-of-deathwing/` saglabāti 105 pārbaudīti diagnostikas faili. Manifesta SHA-256 ir `49545C18650504FBDB76F8537EE1B5CB39F6B0542FD9142BCB2616B7864255DE`. Izdzēsti astoņi pārģenerējami testa faili, atbrīvojot 162 407 247 baitus. Esošais jauktais 6 256 baitu `DBErrors.log` saglabāts.

## Abu izvēles avotu turpinājums

Abi izpētes objekti atkārtoti atvērti ar 26972 parasto slēdzenes 93 burvestību 6477. *Used Sphere of Power* un *Proto-dragon Claw* katrs iedeva vienu personīgu ieskaiti kontrolētā alas punktā. Atkārtota pakete ieskaiti nedublēja, un ārpus attāluma pakete tika noraidīta. Atkārtoti izpildīts arī esošais 16 pretinieku ceļš abām frakcijām ar spēlētāja un peta pēdējo sitienu. Pēcpārbaudē nebija jaunu servera kļūdu, brīdinājumu vai avāriju.

26972 `GameObjects.db2` nesatur ne abu objektu ID, ne to displeju 4891 un 7922 izvietojumus. 39576 kartes dati satur kopējos apgabala laukumus un Broodmother, bet tajos nav 96588 objekta izvietojuma. 21154 kartes datu rindas saista 104733 ar agrākajiem 41757 un 41758 variantiem un kopēju septiņu punktu laukumu. Punkti apraksta mērķa reģionu un nesniedz radījuma novietojumu vai augstumu. Tajās pašās beta rindās 41757 ir atsevišķs objekts 248467 bez atbilstošas veidnes vai apstiprinātas saites ar pašreizējo 39576. Pašreizējās alas objektiem un 104733 vēl trūkst droši sasaistāmu spēles izvietojumu. [Obsidian Deathwarder varianti](https://warcraft.wiki.gg/wiki/Obsidian_Deathwarder)

**Vault Credit 96588.** Abas oriģinālās GOOBER veidnes saglabā savu `Research` darbību, slēdzeni 93, notikumu 46293 un burvestību 191346. Tās pārbaudītas kontrolētos punktos pie faktiski izvietota Great Cavernbat. Ar veco izpildkodu īstā objekta lietošanas pakete deva ieskaiti arī 40 jardu attālumā. Labojums abiem objektiem pārbauda aktīvo kvesta žurnāla slotu, spēlētāja stāvokli, objekta gatavību, fāzi, attālumu un redzamības līniju 1220 kartes apgabalos 7806 un 8096. Pēctests apstiprināja, ka klikšķi bez aktīva kvesta un ārpus attāluma nedod ieskaiti un derīgs klikšķis katrai veidnei dod vienu personīgu ieskaiti ar efektu 90. Tūlītēja atkārtota pakete ieskaiti nedublēja. Blakus esošais grupas biedrs saņēma ieskaiti no savas mijiedarbības. Abu objektu sākotnējo novietojumu un atjaunošanās ciklu spēlē vēl nevar apstiprināt.

**Obsidian Deathwarder.** Mērķim 282758 26972 datos ir tieši NPC 104733. Tā agrākais ieraksts no būvējuma 22566 saglabāts ar neitrālu klasifikāciju, draudzīgu frakciju un 1. līmeni. Vēlākā 26124 radījuma veidne 125951 izmanto to pašu modeli 68688, bet ir 110. līmeņa retais pretinieks ar kartes marķieri 2055, atsevišķām četrām kaujas burvestībām un Curio of Neltharion laupījumu 141708. Darba datos un abos vietējos TDB arhīvos 104733 vai 125951 izvietojumu šim bonusam neatradu. Abiem vietējā radījumu katalogā `KillCredit1/2` ir nulle, un neatradu apstiprinājumu, ka 125951 dotu 104733 ieskaiti 98.–109. līmeņa uzdevumā. Kopienas 125951 atzīme saistīta ar vēlāku `UiMap` 658 un slēpto 48381. Vecās Highmountain kartes pin pārveidojas par aptuvenu alas apkārtnes pozīciju, kas neapstiprina precīzu stāvu, augstumu vai 104733 identitāti. 104733 mērķis paliek atvērts un jauni izvietojumi nav pievienoti. [104733 avots](https://www.wowhead.com/npc%3D104733/obsidian-deathwarder) · [125951 variants](https://www.wowhead.com/ptr/npc%3D125951/obsidian-deathwarder) · [125951 kartes ieraksts](https://github.com/kemayo/wow-handynotes-legiontreasures/blob/master/zones/Highmountain.lua)

Saglabātā 16 pretinieku pārbaude atkārtoti sasniedza 100 punktus un vienu 200 Order Resources atlīdzību abām frakcijām ar spēlētāja un peta pēdējiem sitieniem. No sākotnējām testa gaidām izņemta automātiskā grupas ieskaite par pētīšanu pēc tam, kad 26972 efekts 90 un servera dispečers apstiprināja personīgo ieskaiti. Izolētie kvestu dati atjaunoti, testa tēlu ieraksti iztīrīti, un MariaDB noslēdzās ar kodu 0.

Pārbaudīti gan būves, gan kanoniskā PE attāluma, redzamības un kvesta slota izsaukumi. Vecais PE neizturēja kvesta slota pārbaudi. Atjauninātā `worldserver.exe` SHA-256 ir `73F17CF9D336962D7A973E52E6A92F54717A2D965EEAD8F45D377E161DE3E8F6`. Kanoniskais process sasniedza gatavību un noslēdzās ar kodu 0. Pēc kvestu testiem un kanoniskās startēšanas nebija jaunu avāriju, kļūdu vai brīdinājumu, un esošais 6 256 baitu `DBErrors.log` palika saglabāts.

Vienlaikus ar izolētās MariaDB darbību lietotāja iepriekšējā serverī plkst. 15.04 atkārtojās atsevišķā klienta pieslēgšanās kļūme. Servera žurnālā bija nosūtīti 48 sveiciena baiti, nulle saņemtu baitu un atteikums pēc pieciem mēģinājumiem. Tas atbilst agrāk izsekotajam gadījumam. Oriģināli paliek `.codex/vault-sources-2026-12-07/fixture-lifetime/` un servera aktīvajā žurnālā. Klienta klusuma cēlonis paliek atvērts. [Pieslēgšanās audits](instance-login-handshake-2026-12-04.md)

Kopīgajā `build-extractors/bin/Release/fixed/2026-12-07-vault-and-cove/` arhīvā ir 254 diagnostikas faili ar pārbaudītiem kontrolsummu pāriem. Manifesta SHA-256 `ABE0E7997C8B8B57C0E8295DDDDA66C3DF0E1CB682669D8B04562980B9C4AA33`. Dzēsti 32 pārģenerējami būves artefakti, atbrīvojot 1 302 791 940 baitus. Dzēšanas manifesta SHA-256 `5FA04EB30D37A85ADBB5AC710BCBC91406DF752465059A1220C92E73B04A706E`. Iepriekšējais izpildfails un saistītie saišu faili saglabāti lokālajai atritei.

## Izvietojumu vēsturiskie avoti

Septiņpadsmit atšķirīgās pirmsizlaiduma `GameObjects` datnēs no lokālā klienta arhīva nav ID 243948, 243950, 248467 vai 237469. Atsevišķais 26972 nolasījums arī neatrada abu izpētes objektu ID vai modeļu izvietojumus. Pirmsizlaiduma mērķu datnēs 41757 rindā 282749 ir 248467 ar daudzumu 13 un progresa svaru 10. Šī saite dod vēl vienu beta mērķa apliecinājumu, un tai joprojām trūkst objekta koordinātu vai saites ar pašreizējiem avotiem. [26972 izpētes pārbaude](#abu-izvēles-avotu-turpinājums)

Kopienas alas vēsturē norādīts, ka *Expended Orb of Domination* un divi citi priekšmeti izņemti pirms izlaiduma. Agrīnā alas apskatā redzama cita Brann un Wrathion secība. Nosaukuma līdzība atbalsta saiti ar 243948, bet ar to nepietiek, lai noteiktu, ka tie ir viens objekts. 243950 novietojumu izlaistajā spēlē arī neizdevās apstiprināt. Abas veidnes saglabā pārbaudīto izpētes ieskaiti, bet to pastāvīgie izvietojumi paliek atvērti. [Alas vēsture](https://warcraft.wiki.gg/wiki/Neltharion%27s_Vault) · [2015. gada apskats](https://www.wowhead.com/news/highmountain-zone-spotlight-treasure-demons-peaceful-murlocs-kobolds-battle-pets-250275)

Atsevišķi atjaunots izlaistās spēles 125951 *Obsidian Deathwarder* pie Obsidian Overlook. Pārbaudītā atrašanās vieta, cīņas sākšana un *Curio of Neltharion* laupījums izsekoti retā pretinieka auditā. 104733 bonusa mērķim joprojām trūkst apstiprināta izvietojuma un saites ar 125951. [Obsidian Deathwarder izvietojums](obsidian-deathwarder-2026-12-07.md)

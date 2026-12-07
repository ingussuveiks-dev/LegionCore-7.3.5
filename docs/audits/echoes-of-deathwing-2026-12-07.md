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

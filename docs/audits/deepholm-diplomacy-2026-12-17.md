# Diplomacy First pārbaude

**Diplomacy First** (26247) ir salabots. Atvērti paliek **93** gadījumi. [Iepriekšējais audits](needlerock-catapult-2026-12-17.md)

| Iepriekšējā kārta | Vēl atvērti |
| --- | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 60 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 31 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 |

7.3.5 TDB saglabā izvietojumu `27` kuģim `204018`, un Legion klienta datos ceļš `2222` satur 18 punktus Deepholm kartē `646`. Darba datos trūka gan šā izvietojuma, gan Stormcaller Mylra `42684` pasažieru kartē `747`. Mylras precīzā klāja vieta atjaunota no 12.1 arhīva novietojuma `354084`. Vietējā fāžu konfigurācijā Mylra izmanto kopīgo Deepholm redzamību kā citi tuvākie stāsta NPC. Abām frakcijām sākums paliek pie Maruut pēc *Captain's Log*. [Kvesta secība un klāja apraksts](https://warcraft.wiki.gg/wiki/Diplomacy_First) · [Kuģa atrašana](https://www.wowhead.com/quest=26247/diplomacy-first)

Atsevišķā sākotnējā pārbaudē, kurā kuģa dati bija atjaunoti, serveris izmantoja klāja relatīvās koordinātas kā pasaules koordinātas. Tagad statiska kuģa NPC un tā sākuma pozīcija tiek publicēta pārveidotajās pasaules koordinātās. Klāja nobīde saglabāta turpmākajai kustībai un pārlādei. Atjaunoti arī priekšnosacījumi, lai `26248` un `26249` atvērtos pēc nodošanas Mylrai un `26250` pēc `26248`.

Servera regresijā abas frakcijas pieņēma kvestu pie Maruut, uzkāpa uz kuģa ar oriģinālo pārvietošanās paketi, kustējās līdzi kuģim, nodeva kvestu Mylrai un atvēra `26248` un `26249`. Pārbaudīta faktiskā augšējā klāja sadursmes virsma, redzamība Deepholm kopīgajā fāzē, nodošanas atteikums no Tempļa, vēlākā kvesta uzņemšanas ierobežojumi, nokāpšana un Mylras atkārtota ielāde. Testa pārvietošanās sākās tieši pirms nolaišanās. Pilns lidojums no Tempļa, kuģa attēlojums un nākamo uzdevumu izspēle spēles klientā vēl jāpārbauda. [NativeDeepholmDiplomacy.cpp](../../tools/tests/NativeDeepholmDiplomacy.cpp)

Esošās starpkaršu un tāspašas kartes transporta ASAN pārbaudes izgāja, un gala izpildfailā pārbaudīti pārvietošanas zaru izsaukumi. Sasaistes kartē `CreateNPCPassenger` ir no jaunā `Transport.obj`. Darba servera izpildfaila SHA-256 ir `F974EA228BB9E6C9D6AC1E2ED089FB7B2AEE5AE1B81AEE214F1B0ECBA1E23A4D`. Migrācija `2026_12_17_16_deepholm_diplomacy.sql` ir `RELEASED` ar SHA-1 `E0672CF3DD911FE500EBBE0296284217F8A5BB73`. Darba serveris ielādēja 23 kontinenta transportus, sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Izolētā MariaDB pabeidza darbu ar kodu 0.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-94/diagnostics` saglabāts 131 fails. Evidences manifesta SHA-256 ir `B41216E7A606A9701D29C04501280ED1C6242932FF5A471A5A9448CCAE85442D`. Dzēsti seši aizstāti būvējuma faili ar kopējo lielumu 353 883 762 baiti un seši ASAN būvējuma faili ar kopējo lielumu 31 019 608 baiti. Pirmā dzēsto failu manifesta SHA-256 ir `7BBF4C8B6DF2D471B90E63AE3F738D9CDE75326A3F815E061BA73AEF887DF92B`. ASAN dzēšanas ierakstā failu kontrolsummas nav saglabājušās.

Sakopšanas skriptā saglabājies iepriekšējās pārbaudes arhīva ceļš, tādēļ šīs pārbaudes manifests sākotnēji pārrakstīja *Keep Them off the Front* dzēšanas manifestu. Ceļš izlabots, un abu pārbaužu diagnostikas faili atjaunoti ar to sākotnējām kontrolsummām. Iepriekšējā dzēšanas manifesta atsevišķo failu kontrolsummas paliek neatjaunotas. Abu būvējumu atjaunošanas kopijas ir saglabātas.

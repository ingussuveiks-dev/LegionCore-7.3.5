# Draenor 90.–100. līmeņa kvesti, nākamās desmit grupas

Atlasīti 100 Draenor kvesti desmit grupās ar minimālo līmeni 90–100. Izslēgti iepriekšējo 10 × 10 tabulu kvesta ID un agrāk auditētās ķēdes. Četri kvesti serverī pārbaudīti no pieņemšanas līdz atlīdzībai abām frakcijām. Pārējiem 96 tabulā norādīta vajadzīgā pārbaude. Darba dati nolasīti tikai lasāmā MySQL sesijā.

Katram ID salīdzinātas sākšanas un nodošanas saites ar abu vietējo TrinityCore arhīvu rindām. TDB 735.00 un 12.1.0.26091 atlasītajiem kvestiem satur vienādas 205 sākšanas un nodošanas saites. Skaitlis pie aktiera vai objekta norāda tā statisko izvietojumu skaitu 1116 kartē. Nulle atstāj atvērtu izsaukšanas, instances vai aizstājēja ceļu. Fāzētām, izsauktām un instancēs esošām lomām vajadzīgs atbilstošais stāsta solis. Mērķu saraksti un priekšmetu tiešie laupījuma avoti nolasīti no darba MySQL. Norādītajiem laupījuma kandidātiem vēl jāpārbauda īstā paņemšana, nosacījumi un iespējamie stāsta aizvietotāji. Pārbaude līdz atlīdzībai norādīta tikai rindās, kur servera zonde izpildīja pieņemšanu, visus mērķus un nodošanu.

## 1. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33917 Disrupting the Flow | 78482 (1 v.) → 78482 (1 v.) | objekts 229139 × 4 (4 v.) | **Pārbaudīts līdz atlīdzībai.** Pieņemšana un nodošana pie Vindicator Nobundo, četri Burning Resonator abām frakcijām. [Kvesta audits](talador-burning-resonators-2026-12-10.md) |
| 33579 What the Draenei Found | 75311 (1 v.) → 75469 (1 v.) | objekts 224825 × 1 (1 v.) | Ancient Prism 224825 ir raktuvēs (123604). Veidnei nav ne notikuma, ne burvestības vai skripta saites. Atrasta Raksi 75469 teleportēšana pēc nodošanas. Jāatgūst prizmas izraisītā Raksi/Iskar ierašanās un pārvērtības secība. [Kvesta gaita](https://www.wowhead.com/quest%3D33579/what-the-draenei-found) |
| 35022 Lighting The Darkness | 80864 (1 v.) → 80864 (1 v.) | objekts 231210 × 6 (7 v.) | **Pārbaudīts līdz atlīdzībai.** Abām frakcijām pārbaudīts savs Spiritual Matters priekšnoteikums, izsniegtā lāpa, seši ugunskuri un atlīdzība pie Gar’rok. [Kvesta audits](nagrand-lighting-the-darkness-2026-12-10.md) |
| 35085 Through the Nether | 233263 (7 v., objekts) → 233263 (7 v., objekts) | objekts 232147 × 1 (3 v.) | Piedāvājumam jābūt pēc abiem 35083 un 35084. Trīs Nether Beacon 232147 lieto 162427 ar fāžu grupu 1063. Jāpārbauda fāzes uzlikšana un sasniedzamā Shamanstone 233263 versija pēc tās. [Kvesta gaita](https://www.wowhead.com/quest%3D35085/through-the-nether) |
| 35087 The Nether Approaches | 233263 (7 v., objekts) → 233263 (7 v., objekts) | objekts 231892 × 6 (7 v.) | Darba datos ir septiņi Void Portal 231892 ar burvestību 164541, nepieciešami seši. Jāpārbauda portālu redzamība pēc 35085, sabrukšana un Shamanstone nodošana ar saglabātu Twisting Nether fāzi. [Kvesta gaita](https://warcraft.wiki.gg/wiki/Quest%3AThe_Nether_Approaches) |
| 34889 Orbs of Power | 80390 (2 v., fāzēts) → 80389 (0 v.), 80390 (2 v., fāzēts) | objekts 230960 × 5 (7 v.) | Ir septiņi Astral Ward 230960, burvestība 162316 un divi fāzēti Magister Krelas 80390 izvietojumi. Jāizseko pāreja uz oriģinālo Kirin Tor Magus 80389 nodošanas variantu. [Horde ceļvedis](https://www.wow-pro.com/horde-talador-guide-source/) |
| 34911 Orbs of Power | 80608 (2 v., fāzēts) → 80608 (2 v., fāzēts), 80617 (0 v.) | objekts 230960 × 5 (7 v.) | Ir septiņi Astral Ward 230960 un divi fāzēti Magister Serena 80608 izvietojumi. SmartAI 80617 satur izsaukšanas, burvestības un nodošanas ierakstus. Jāapstiprina secība pēc 34913 līdz 80608/80617. [Alliance ceļvedis](https://www.wow-pro.com/alliance-talador-source-code/) |
| 33581 Forbidden Knowledge | 75323 (1 v.) → 75323 (1 v.) | priekšmets 107391 × 6 | Darba laupījuma kandidāti priekšmetam 107391 no objekta 224836, objekta 225505, objekta 225506 un vēl 5. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33724 Vol. X Pages ? | 75924 (1 v.) → 75941 (1 v.) | priekšmets 107843 × 20 | Darba laupījuma kandidāti priekšmetam 107843 no NPC 75747, NPC 75749, NPC 75794 un vēl 4. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Darba pieņemšanas nosacījumi 8/34948. |
| 33734 Pieces of Us | 75896 (1 v.) → 75913 (1 v.) | priekšmets 107851 × 1, priekšmets 107856 × 1, priekšmets 107859 × 1 | **Pārbaudīts līdz atlīdzībai.** Trīs oriģinālo priekšmetu paņemšana un izvēlētā atlīdzība no komplekta 432 pie Crystal-Shaper Barum abām frakcijām. [Kvesta audits](talador-aruuna-objects-2026-12-10.md) |

## 2. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33735 In Short Supply | 75808 (3 v.) → 75808 (3 v.) | priekšmets 107855 × 6 | Darba laupījuma kandidāti priekšmetam 107855 no objekta 225731. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33761 Barum's Notes | 225778 (1 v., objekts) → 75913 (1 v.) | objekts 225773 × 1 (6 v.), objekts 225774 × 1 (6 v.), objekts 225776 × 1 (6 v.), priekšmets 107923 × 1 | **Pārbaudīts līdz atlīdzībai.** Grāmatas pieņemšana, trīs kristālu ieskaite un nodošana pie Crystal-Shaper Barum abām frakcijām. [Kvesta audits](talador-aruuna-objects-2026-12-10.md) |
| 33873 Cure of Aruunem | 76665 (1 v.) → 76665 (1 v.) | priekšmets 108655 × 60 | Darba laupījuma kandidāti priekšmetam 108655 no objekta 226888. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33920 The Heart of Auchindoun | 78519 (1 v.) → 78519 (1 v.) | priekšmets 108733 × 1, NPC 76876 × 1 (1 v.) | Darba laupījuma kandidāti priekšmetam 108733 no objekta 229269. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. Darba pieņemšanas nosacījumi 8/34711, 8/34712, 8/34971, 8/34981. |
| 33958 Into the Hollow | 75256 (2 v.) → 75256 (2 v.) | priekšmets 110683 × 1, NPC 75294 × 1 (1 v.) | Darba laupījuma kandidāti priekšmetam 110683 no objekta 229596. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33970 Into the Hollow | 75256 (2 v.) → 75256 (2 v.) | priekšmets 110683 × 1, NPC 75294 × 1 (1 v.) | Darba laupījuma kandidāti priekšmetam 110683 no objekta 229596. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33976 The Final Piece | 77082 (1 v.) → 77082 (1 v.) | priekšmets 109197 × 1, NPC 77051 × 1 (1 v.) | Darba laupījuma kandidāti priekšmetam 109197 no objekta 229654. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33988 Invasion of the Soul Eaters | 227069 (1 v., objekts) → Jāizseko saite | NPC 77004 × 4 (0 v.), priekšmets 108886 × 1 | Darba laupījuma kandidāti priekšmetam 108886 no objekta 227067. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34089 In Short Supply | 75804 (2 v.) → 75804 (2 v.) | priekšmets 107855 × 6 | Darba laupījuma kandidāti priekšmetam 107855 no objekta 225731. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34163 Hiding in the Shadows | 227737 (2 v., objekts) → Jāizseko saite | objekts 227680 × 1 (1 v.), objekts 236352 × 1 (1 v.), objekts 236353 × 1 (1 v.) | Jāpārbauda objekta slēdzene un lietošana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 3. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35041 Xuk It! | 84743 (1 v., fāzēts) → 80856 (2 v., fāzēts) | NPC 81646 × 1 (0 v.), NPC 81647 × 1 (0 v.), NPC 81648 × 1 (0 v.), priekšmets 114963 × 1, NPC 88151 × 1 (0 v.), NPC 86022 × 1 (1 v.) | Darba laupījuma kandidāti priekšmetam 114963 no objekta 234065. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. Darba pieņemšanas nosacījumi 8/35038, 8/35202, 8/35925. |
| 36209 What's Under There? | 82610 (4 v., fāzēts) → 82610 (4 v., fāzēts) | NPC 81646 × 1 (0 v.), NPC 86022 × 1 (1 v.), NPC 81648 × 1 (0 v.), priekšmets 114963 × 1, NPC 88151 × 1 (0 v.), NPC 81647 × 1 (0 v.) | Darba laupījuma kandidāti priekšmetam 114963 no objekta 234065. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. Darba pieņemšanas nosacījumi 8/35925, 8/36208, 8/36210. |
| 33660 The Sacking of the Saberon | 234474 (2 v., objekts) → 82222 (1 v.), 82225 (1 v.) | priekšmets 115442 × 8 | Darba laupījuma kandidāti priekšmetam 115442 no objekta 232311. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35029 The Secret of the Fungus | 80757 (1 v., fāzēts) → 80757 (1 v., fāzēts) | priekšmets 112672 × 5 | Darba laupījuma kandidāti priekšmetam 112672 no objekta 231769. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35038 What the Bony Xuk? | 84743 (1 v., fāzēts) → 84743 (1 v., fāzēts) | priekšmets 112911 × 25 | Darba laupījuma kandidāti priekšmetam 112911 no objekta 233339. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35136 Chains of Iron | 84131 (2 v., fāzēts) → 74594 (4 v.) | priekšmets 112680 × 1, NPC 81254 × 1 (1 v.) | Darba laupījuma kandidāti priekšmetam 112680 no objekta 231775. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35233 Just In Case | 75710 (1 v., fāzēts) → 75710 (1 v., fāzēts), 81751 (1 v., fāzēts) | priekšmets 112990 × 4 | Darba laupījuma kandidāti priekšmetam 112990 no objekta 231954. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35234 Will of the Genesaur | 75710 (1 v., fāzēts) → 81751 (1 v., fāzēts) | priekšmets 112993 × 1 | Darba laupījuma kandidāti priekšmetam 112993 no objekta 231961. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35501 Doomshot | 232492 (1 v., objekts) → 232489 (1 v., objekts) | priekšmets 112990 × 4 | Darba laupījuma kandidāti priekšmetam 112990 no objekta 231954. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35509 Will of the Genesaur | 85601 (1 v., fāzēts) → 82334 (1 v., fāzēts) | priekšmets 112993 × 1 | Darba laupījuma kandidāti priekšmetam 112993 no objekta 231961. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 4. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35716 Sticky Situation | 82759 (0 v.) → 82759 (0 v.) | priekšmets 113339 × 5 | Darba laupījuma kandidāti priekšmetam 113339 no objekta 233147. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34656 Hidden in Plain Sight | 79519 (3 v.) → 79519 (3 v.) | priekšmets 111485 × 1, priekšmets 111524 × 1 | Darba laupījuma kandidāti priekšmetam 111485 no objekta 230529. Darba laupījuma kandidāti priekšmetam 111524 no objekta 230568. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34828 Ishaal's Orb | 80232 (1 v., fāzēts) → 80232 (1 v., fāzēts) | priekšmets 112101 × 1 | Darba laupījuma kandidāti priekšmetam 112101 no objekta 230988. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34921 Cult of the Ravenspeakers | 80648 (3 v., fāzēts) → 80639 (1 v., fāzēts) | objekts 231118 × 1 (1 v.) | Jāpārbauda objekta slēdzene un lietošana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34924 The Egg Thieves | 80863 (1 v., fāzēts) → 80746 (1 v.) | priekšmets 112135 × 8 | Darba laupījuma kandidāti priekšmetam 112135 no objekta 231016. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35408 Prime the Cannons | 82212 (1 v., fāzēts) → 82212 (1 v., fāzēts) | priekšmets 113122 × 10, priekšmets 113127 × 1 | Darba laupījuma kandidāti priekšmetam 113122 no objekta 232360, objekta 232361. Darba laupījuma kandidāti priekšmetam 113127 no objekta 232401. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35706 Sticky Situation | 82713 (1 v.) → 82713 (1 v.) | priekšmets 113339 × 5 | Darba laupījuma kandidāti priekšmetam 113339 no objekta 233147. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35739 All Natural | 82788 (0 v.) → 82788 (0 v.) | priekšmets 113404 × 30 | Darba laupījuma kandidāti priekšmetam 113404 no NPC 82800, NPC 82805. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35835 The Ebon Hunter | 82788 (0 v.) → 82788 (0 v.) | priekšmets 113441 × 1 | Darba laupījuma kandidāti priekšmetam 113441 no NPC 82933. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 36047 We Have Him Now | 83899 (0 v.), 83903 (1 v., fāzēts) → 83899 (0 v.), 83903 (1 v., fāzēts) | priekšmets 113635 × 1, priekšmets 113630 × 6 | Darba papildu saites creature_queststarter 83903. Darba laupījuma kandidāti priekšmetam 113635 no NPC 83923. Darba laupījuma kandidāti priekšmetam 113630 no NPC 83940, objekta 233599. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 5. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 34819 Fruitful Ventures | 81955 (1 v.) → 81955 (1 v.) | priekšmets 113083 × 15 | Darba laupījuma kandidāti priekšmetam 113083 no objekta 232100. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34850 Not Without My Honor | 80161 (1 v., fāzēts) → 80161 (1 v., fāzēts) | priekšmets 113508 × 1, NPC 80257 × 5 (0 v.) | Darba laupījuma kandidāti priekšmetam 113508 no objekta 233815. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34868 Challenge of the Masters | 80319 (1 v., fāzēts) → 80140 (1 v.) | NPC 80360 × 1 (0 v.), NPC 80327 × 1 (1 v.), priekšmets 112020 × 1 | Darba laupījuma kandidāti priekšmetam 112020 no objekta 230946. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34894 A Rare Bloom | 80434 (2 v., fāzēts) → 80434 (2 v., fāzēts) | priekšmets 112089 × 1 | Darba laupījuma kandidāti priekšmetam 112089 no objekta 231091. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34955 Not Without My Honor | 80161 (1 v., fāzēts) → 80161 (1 v., fāzēts) | NPC 80601 × 5 (0 v.), priekšmets 111947 × 1 | Darba laupījuma kandidāti priekšmetam 111947 no objekta 233815. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35271 The Warsong Threat | 232024 (1 v., objekts) → 81193 (1 v.) | priekšmets 113550 × 1, priekšmets 113549 × 1, priekšmets 113551 × 1, priekšmets 113552 × 1 | Darba laupījuma kandidāti priekšmetam 113550 no objekta 233350. Darba laupījuma kandidāti priekšmetam 113549 no objekta 233351. Darba laupījuma kandidāti priekšmetam 113551 no objekta 233349. Darba laupījuma kandidāti priekšmetam 113552 no objekta 232025. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35386 The Warsong Threat | 232024 (1 v., objekts) → 82252 (1 v.) | priekšmets 113550 × 1, priekšmets 113549 × 1, priekšmets 113551 × 1, priekšmets 113552 × 1 | Darba laupījuma kandidāti priekšmetam 113550 no objekta 233350. Darba laupījuma kandidāti priekšmetam 113549 no objekta 233351. Darba laupījuma kandidāti priekšmetam 113551 no objekta 233349. Darba laupījuma kandidāti priekšmetam 113552 no objekta 232025. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 36275 The Search For Research | 84861 (1 v.) → 84861 (1 v.) | priekšmets 115272 × 1, priekšmets 115275 × 1, priekšmets 115274 × 1 | Darba laupījuma kandidāti priekšmetam 115272 no objekta 234178. Darba laupījuma kandidāti priekšmetam 115275 no objekta 234176. Darba laupījuma kandidāti priekšmetam 115274 no objekta 234169. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 36284 A Fascinating Fungus | 84861 (1 v.) → 84861 (1 v.) | priekšmets 115276 × 12 | Darba laupījuma kandidāti priekšmetam 115276 no NPC 84706, NPC 84726, objekta 234101. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 37318 The Dead Do Not Forget... | 88500 (1 v.) → 237705 (1 v., objekts) | priekšmets 119184 × 10 | Darba laupījuma kandidāti priekšmetam 119184 no NPC 88358, NPC 88363, NPC 88365 un vēl 1. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 6. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33462 Thunderlord for a Day | 224306 (1 v., objekts) → 224305 (1 v., objekts) | priekšmets 101691 × 5, priekšmets 101690 × 5 | Darba laupījuma kandidāti priekšmetam 101691 no objekta 221263, objekta 223825. Darba laupījuma kandidāti priekšmetam 101690 no NPC 72240, NPC 72270, NPC 78765. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 32804 Articles of the Fallen | 74223 (1 v., fāzēts) → 74223 (1 v., fāzēts) | priekšmets 100899 × 10 | Darba laupījuma kandidāti priekšmetam 100899 no objekta 220621, objekta 220622, objekta 220623. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 32994 Enfilade | 73097 (0 v.) → 73097 (0 v.) | objekts 222870 × 5 (6 v.) | Jāpārbauda objekta lietošana attiecīgajā fāzē. Darba pieņemšanas nosacījumi 8/33785, 8/33826. |
| 34345 Poulticide | 78208 (1 v.) → 78208 (1 v.) | priekšmets 110227 × 10 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34733 Services of Dagg | 79492 (0 v.) → 79492 (0 v.), 79607 (0 v., bez kvesta karoga) | Saruna vai stāsta notikums | Darba papildu saites creature_questender 79492. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda kvesta karogs stāsta posmā. |
| 32791 Let the Hunt Begin! | 70909 (1 v., fāzēts) → 70878 (0 v., bez kvesta karoga), 74000 (1 v., fāzēts) | NPC 71846 × 1 (0 v.), NPC 71765 × 1 (0 v.), NPC 70909 × 1 (1 v., tikai fāzēti), NPC 70878 × 1 (0 v.) | Jāpārbauda kvesta karogs stāsta posmā. |
| 32792 Leave Nothing Behind! | 74000 (1 v., fāzēts) → 70910 (1 v., fāzēts) | NPC 71669 × 1 (1 v.), NPC 71667 × 1 (0 v.), objekts 220568 × 1 (3 v.) | Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 32981 Only the Winner | 79229 (1 v.) → 79229 (1 v.) | priekšmets 113101 × 1 | Darba laupījuma kandidāti priekšmetam 113101 no NPC 74598. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33013 Of Fire and Thunder | 74358 (1 v.) → Jāizseko saite | objekts 221379 × 1 (1 v.), objekts 221378 × 1 (1 v.) | Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33450 The Warlord's Guard | 74635 (1 v.) → 74635 (1 v.) | priekšmets 106943 × 1, priekšmets 106944 × 1, priekšmets 106942 × 1 | Darba laupījuma kandidāti priekšmetam 106943 no NPC 74704. Darba laupījuma kandidāti priekšmetam 106944 no NPC 74707. Darba laupījuma kandidāti priekšmetam 106942 no NPC 74706. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## 7. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33076 The Clarity Elixir | 79043 (3 v., fāzēts) → 79043 (3 v., fāzēts) | priekšmets 104350 × 6, priekšmets 105716 × 3, priekšmets 111024 × 1 | Darba laupījuma kandidāti priekšmetam 104350 no NPC 75471. Darba laupījuma kandidāti priekšmetam 105716 no NPC 79020. Darba laupījuma kandidāti priekšmetam 111024 no objekta 223824. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33113 Shadowmoonwell | 72623 (1 v.) → 72623 (1 v.) | priekšmets 102491 × 1 | Darba laupījuma kandidāti priekšmetam 102491 no objekta 223239. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33263 Gloomshade Grove | 79966 (1 v.) → 73877 (1 v., fāzēts) | saruna 74193 × 1 (1 v.), objekts 224229 × 1 (1 v.), NPC 74256 × 1 (1 v.), saruna 74667 × 1 (1 v., tikai fāzēti), saruna 74681 × 1 (1 v., tikai fāzēti), saruna 74687 × 1 (1 v., tikai fāzēti), NPC 74244 × 1 (0 v.), NPC 73875 × 1 (1 v.), objekts 223720 × 1 (1 v.), saruna 74686 × 1 (1 v., tikai fāzēti) | Jāpārbauda objekta slēdzene un lietošana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33787 Fiona's Solution | 76204 (1 v., fāzēts) → 76204 (1 v., fāzēts) | priekšmets 108394 × 1, priekšmets 108395 × 2, priekšmets 108396 × 4, priekšmets 108409 × 3 | TDB papildu saites creature_questender 76239. Darba laupījuma kandidāti priekšmetam 108394 no NPC 75468, NPC 83455. Darba laupījuma kandidāti priekšmetam 108395 no NPC 82371. Darba laupījuma kandidāti priekšmetam 108396 no NPC 82427. Darba laupījuma kandidāti priekšmetam 108409 no objekta 225998. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33795 Across the Stars | 81173 (1 v., fāzēts) → 77282 (2 v., fāzēts) | priekšmets 112385 × 5 | Darba laupījuma kandidāti priekšmetam 112385 no objekta 223508. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34728 The Shimmer Moor | Jāizseko saite → Jāizseko saite | NPC 79658 × 8 (16 v.), NPC 79681 × 1 (1 v.), priekšmets 111559 × 14 | Darba laupījuma kandidāti priekšmetam 111559 no objekta 230613. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34836 Lunarblossom | 80248 (1 v.) → 80248 (1 v.) | priekšmets 111937 × 5 | Darba laupījuma kandidāti priekšmetam 111937 no objekta 230901. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34876 Loola's Lost Love | 71641 (1 v.) → 71641 (1 v.) | objekts 230952 × 5 (20 v.) | Jāpārbauda objekta slēdzene un lietošana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34994 Forever Young | 80761 (1 v.) → 80761 (1 v.) | priekšmets 112328 × 5 | Darba laupījuma kandidāti priekšmetam 112328 no objekta 231152. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 35166 Ship Salvage | 77209 (0 v.) → 77209 (0 v.) | priekšmets 112696 × 15 | Darba laupījuma kandidāti priekšmetam 112696 no NPC 79205, NPC 81408, objekta 231826 un vēl 1. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 8. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33111 Bounty: Twisted Ancient | 232397 (0 v., objekts), 232400 (0 v., objekts) → 77209 (0 v.) | priekšmets 112334 × 1 | TDB papildu saites gameobject_queststarter 232398. Darba laupījuma kandidāti priekšmetam 112334 no NPC 72785. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33461 Gloomshade Game Hunter | 79966 (1 v.), 230865 (1 v., objekts) → 80159 (0 v.) | priekšmets 111884 × 5, priekšmets 111885 × 5, priekšmets 111888 × 3 | Darba laupījuma kandidāti priekšmetam 111884 no NPC 74169. Darba laupījuma kandidāti priekšmetam 111885 no NPC 74175. Darba laupījuma kandidāti priekšmetam 111888 no NPC 74176. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33563 Eye Candy | 74611 (2 v., fāzēts) → 74611 (2 v., fāzēts) | priekšmets 114229 × 1 | Darba laupījuma kandidāti priekšmetam 114229 no NPC 79500. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33661 Steamscar "Reagents" | 82222 (1 v.) → 82225 (1 v.) | priekšmets 115443 × 10 | Darba laupījuma kandidāti priekšmetam 115443 no NPC 81738, NPC 81747. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33808 Swamplighter Queen | 76204 (1 v., fāzēts) → 76204 (1 v., fāzēts) | priekšmets 108410 × 1 | Darba laupījuma kandidāti priekšmetam 108410 no NPC 77314. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33833 Wanted: Kuu'rat's Tusks | 237016 (1 v., objekts) → 76447 (2 v., fāzēts) | priekšmets 108481 × 1 | Darba laupījuma kandidāti priekšmetam 108481 no NPC 75484. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33834 Wanted: Kliaa's Stinger | 237021 (1 v., objekts) → 81292 (2 v., fāzēts) | priekšmets 108484 × 1 | Darba laupījuma kandidāti priekšmetam 108484 no NPC 76438. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33836 Wanted: Maa'run's Hoof | 232405 (1 v., objekts) → 82227 (1 v.) | priekšmets 108490 × 1 | Darba laupījuma kandidāti priekšmetam 108490 no NPC 76442. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33872 Dust of the Dead | 76665 (1 v.) → 76665 (1 v.) | priekšmets 108645 × 7 | Darba laupījuma kandidāti priekšmetam 108645 no NPC 76668, NPC 77328, NPC 77331. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33944 And the Elekk Too?! | 226987 (1 v., objekts) → 76826 (1 v.) | priekšmets 108747 × 1 | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |

## 9. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33967 Antivenin | 78028 (2 v.) → 78028 (2 v.) | priekšmets 109744 × 9 | Darba laupījuma kandidāti priekšmetam 109744 no NPC 75258, NPC 75273, NPC 76947. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33971 Antivenin | 78028 (2 v.) → 78028 (2 v.) | priekšmets 109744 × 9 | Darba laupījuma kandidāti priekšmetam 109744 no NPC 75258, NPC 75273, NPC 76947. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 33973 Dying Wish | 77031 (1 v.) → 77031 (1 v.) | priekšmets 108825 × 1 | Darba laupījuma kandidāti priekšmetam 108825 no NPC 76981. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34012 Need More Teeth | 75008 (1 v.) → 75008 (1 v.) | priekšmets 108898 × 30 | Darba laupījuma kandidāti priekšmetam 108898 no NPC 75819, NPC 75835. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34072 Tar Get of Opportunity | 77210 (1 v.) → 77210 (1 v.) | priekšmets 109080 × 5 | Darba laupījuma kandidāti priekšmetam 109080 no NPC 77103. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34092 Desperate Measures | 77799 (1 v.) → 77799 (1 v.) | priekšmets 109163 × 1, priekšmets 109162 × 1, NPC 77386 × 1 (0 v.) | Darba laupījuma kandidāti priekšmetam 109163 no NPC 77350. Darba laupījuma kandidāti priekšmetam 109162 no NPC 77349. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34103 Wanted: Kil'uun | 80854 (1 v.) → 80854 (1 v.) | priekšmets 112380 × 1 | Darba laupījuma kandidāti priekšmetam 112380 no NPC 77430. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34104 Wanted: Hilaani | 80854 (1 v.) → 80854 (1 v.) | priekšmets 112381 × 1 | Darba laupījuma kandidāti priekšmetam 112381 no NPC 77431. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34107 Wanted: Hilaani | 80833 (1 v.) → 80833 (1 v.) | priekšmets 112381 × 1 | Darba laupījuma kandidāti priekšmetam 112381 no NPC 77431. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34108 Wanted: Kil'uun | 80833 (1 v.) → 80833 (1 v.) | priekšmets 112380 × 1 | Darba laupījuma kandidāti priekšmetam 112380 no NPC 77430. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## 10. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 34293 Eliminate the Shadow Council | 73480 (0 v.) → 72836 (0 v.) | NPC 73899 × 12 (31 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34294 The Fel Crystals | 73480 (0 v.) → 73480 (0 v.) | NPC 78652 × 1 (1 v.), NPC 78653 × 1 (1 v.), NPC 78656 × 1 (1 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34295 To Capture Gul'dan | 73480 (0 v.) → 72874 (0 v.) | NPC 74749 × 1 (1 v.), NPC 75933 × 1 (1 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34344 Lurkers | 78208 (1 v.) → 78208 (1 v.) | priekšmets 110226 × 8 | Darba laupījuma kandidāti priekšmetam 110226 no NPC 78213, NPC 78448, NPC 80030. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34346 Frosted Fury | 78209 (1 v.) → 78209 (1 v.) | priekšmets 110228 × 3 | Darba laupījuma kandidāti priekšmetam 110228 no NPC 78214. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34351 We Must Construct Additional Pylons | 77737 (1 v.) → 78520 (1 v.) | priekšmets 110253 × 6, priekšmets 110271 × 1 | Darba laupījuma kandidāti priekšmetam 110253 no objekta 229027, objekta 229419, objekta 229420 un vēl 1. Darba laupījuma kandidāti priekšmetam 110271 no objekta 229034. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34400 Frenzied Manafeeders | 78534 (1 v.) → 78534 (1 v.) | NPC 78597 × 8 (0 v.) | Jāatrod mērķa 78597 izsaukums vai ieskaites avots 1116 kartē. |
| 34401 Arcane Essence | 78515 (1 v.) → 78515 (1 v.) | priekšmets 110390 × 6 | Darba laupījuma kandidāti priekšmetam 110390 no NPC 78326, NPC 78327, NPC 78451 un vēl 1. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34404 Crystals of Unusual Power | 78515 (1 v.) → 78515 (1 v.) | priekšmets 110391 × 10 | Darba laupījuma kandidāti priekšmetam 110391 no objekta 229152, objekta 229160, objekta 229165. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34414 An'dure The Giant | 78515 (1 v.) → 78515 (1 v.) | priekšmets 110418 × 1 | Darba laupījuma kandidāti priekšmetam 110418 no NPC 78372. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## Serveri un diagnostika

Pēc abiem labojumiem kanoniskie `bnetserver.exe` un `worldserver.exe` sasniedza gatavību un tika korekti izslēgti ar izejas kodu 0. Darba MySQL apstiprināja migrāciju `2026_12_10_18_lighting_the_darkness.sql`. Kanoniskais `Crashes` palika tukšs un `DBErrors.log` garums palika 14 337 baiti. Pēc zondes inicializācijas labojuma abi Aruuna kvesti vēlreiz pārbaudīti atsevišķā MariaDB sesijā, kas korekti beidzās bez jauniem brīdinājumiem. [Aruuna zondes diagnostika](talador-aruuna-objects-2026-12-10.md)

Pārbaudīto diagnostiku kopijas un 17 dzēsto testu artefaktu saraksts ar SHA-256 ir ignorētajā `build-extractors/bin/Release/fixed/2026-12-10-draenor-quest-batches/`. Atbrīvoti 1 800 594 304 baiti. Jaunākā izpildfaila, kartes un bibliotēkas atkāpšanās kopija saglabāta `.codex/draenor-next-quest-batches-2026-12-10/rollback-pyres/`. Pēc tīrīšanas atkārtoti pārbaudītas kanonisko failu kontrolsummas un avāriju direktorijs.

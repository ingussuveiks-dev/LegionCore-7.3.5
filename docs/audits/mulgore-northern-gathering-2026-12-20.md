# Mulgore vākšanas kvestu atmešana

*Dangers of the Windfury* 743, *Preparation for Ceremony* 744, *Swoop Hunting* 761, *The Hunter’s Way* 861 un *Mazzranache* 26188 pēc atmešanas atstāja somā uzdevuma materiālus. Darba datos šie priekšmeti krīt no norādītajiem radījumiem ar aktīva kvesta prasību. Tiem nebija atmešanas ieraksta, tāpēc agrāk salasīto varēja izmantot jaunā pieņemšanas reizē.

Atmešanas ceļš tagad aizvāc kvesta materiālus līdz attiecīgā mērķa daudzumam. Flatland Cougar Femur 4805 paliek somā, kamēr tas vēl vajadzīgs agrāk pieņemtam *Mazzranache* 766 vai pašreizējam 26188. Sākšanas prasības, laupījuma iespējas un atlīdzības paliek spēles datos. [Izmaiņa Player.cpp](../../src/server/game/Entities/Player/Player.cpp)

Kontroles zondē visi pieci kvesti paturēja materiālus pēc atmešanas. Ar izvietoto labojumu zonde tos ieguva no īstajiem radījumu līķiem, pārbaudīja atmešanu, atkārtoti savāca pilnu daudzumu un saņēma atlīdzību pie īstā kvestu devēja. Kopīgais augšstilba kauls palika pēc 26188 atmešanas un pazuda, atmetot pēdējo no abiem pieņemtajiem variantiem. Atkārtoti izgāja arī iepriekšējie trīs aku rituāli, četras vākšanas pārbaudes un Wildmane kopīgais materiāls. Faktiska klienta spēlēšana šajā kārtā vēl nav veikta. [Native zonde](../../tools/tests/NativeMulgoreNorthernGathering.cpp)

Izvietotā EXE SHA-256 ir `E75A87248F7B40858DABC0AC6E7179B185EE9F5C21912E6BB3ED169DBA4EC76C`. Pārbaudīts *Player.obj* gala saitē, piecu jauno rindu klātbūtne izpildfailā, iepriekšējie piedāvājuma un lidojuma ceļi, kā arī darba servera starts un korekta izslēgšana ar kodu 0. Zondēs, darba startā un pārbaudē pēc izvietošanas nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. [PE pārbaude](../../tools/tests/verify_mulgore_cleansing_release.py)

Arhīvā `fixed/2026-12-20-mulgore-northern-gathering` saglabātas 116 pārbaudītas datnes. Manifesta SHA-256 ir `ED57CD91C97BCE25F278086687A3BA80AA6E0E9A8DCA1F861792DE12128D8C23`. Noņemtas 12 pagaidu būves un vecākas atrites datnes ar 555 335 962 baitiem. Dzēšanas manifesta SHA-256 ir `2C0AB0823596F7D6238B289AB888A76A7435A0F92AEA2F8AD7CEF7F539879725`.

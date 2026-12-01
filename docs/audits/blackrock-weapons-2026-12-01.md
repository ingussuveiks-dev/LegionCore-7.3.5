# Weapons of Darkness

Paladina kvestos `28405`, `28466` un `28473` jāsalauž pieci no Anvilrage pretiniekiem iegūti *Imbued Weapons* `64313`. Sākotnējā zonde reproducēja visas trīs versijas, kurās `90332` ieskaitīja piecus salauztus ieročus un visi pieci ieroči palika somā.

Legion `26972` datos priekšmeta efekts `12796` paredz vienu izlietojamu lādiņu. Burvestības efekts `93482` piešķir personīgo ieskaiti `48524`, un prasību ieraksts `6700` nosaka fokusu `623`. Burvestības atribūts `IGNORE_ITEM_CHECK` šajā kodolā izlaida arī fokusa meklēšanu. Tagad tikai šai burvestībai atkal izpilda priekšmeta un fokusa pārbaudi. Nepieciešams īstais Black Anvil `172911`, novietojums `104461` Blackrock Depths, atbilstošs attālums un redzamība, kā arī ierocis somā esošā kvesta mēģinājumā. Personīgo ieskaiti piešķir pēc viena ieroča izlietošanas pa parasto lādiņu apstrādes ceļu.

Servera zonde pārbaudīja priekšnoteikumu, Human, Tauren un Blood Elf Paladin pieņemšanu pie sākotnējiem treneriem, laupījumu no īstiem Anvilrage līķiem un piecus atsevišķus lietojumus. Ārpus Black Anvil zonas, ar brīvu burvestības izsaukumu un pārtrauktu darbību ieskaite un priekšmetu daudzums nemainījās. Visas trīs versijas varēja nodot pie sākotnējā trenera ar īsto atlīdzības izvēli. Blood Elf versija saglabāja arī Blood Knight Tabard. Abas iepriekš salabotās *Dark Iron Army* versijas izgāja atkārtoti. Klientā vēl jāpārbauda animācija un darbības attēlojums.

Kanoniskajā saitē pārbaudīti `Spell.obj` un `SpellEffects.obj`, kā arī iepriekšējo botu rindas un boost trenera labojumu objekti. Deponētā `worldserver.exe` SHA-256 ir `F7276F54C12EAA4CA8BA9F21570C382AE46AE3210EF9FFE8883B04DABF4A8F47`. Kanoniskā palaišana sasniedza gatavību un aizvērās ar kodu `0`. Pārbaudēs un palaišanā nebija jaunu avāriju, servera brīdinājumu vai `DBErrors` ierakstu. Esošais jauktais 828 baitu `DBErrors.log` saglabāts.

166 diagnostikas failu oriģināli arhivēti zem ignorētā `build-extractors/bin/Release/fixed/2026-12-01-blackrock-weapons/`. Manifesta SHA-256 ir `B92E58F6937244D76A8029427DE239CE0B1CE9554574FD1C7308582E0185FD6F`.

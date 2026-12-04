# Weapons of Legend (40646)

Rensar (101195, izvietojums 340039) pēc kvesta pieņemšanas ar 199653 atver pirmo druīda artefakta izvēli 247. Sarunas izvēle 19156/0 izmanto to pašu burvestību. Iepriekš sarunas izvēle prasīja jau saņemtu kvesta atlīdzību, kas liedza atsākt aizvērtu izvēlni pirms ieroča izvēles un kvesta nodošanas.

Migrācija 66 padara sarunas izvēli pieejamu aktīvam, pabeigtam vai jau nodotam kvestam. Gan izvēlnes attēlošanā, gan atbildes apstrādē pārbauda tobrīd spēkā esošos nosacījumus. Pēc pirmā kvesta nodošanas var atsākt savu izvēlēto, nepabeigto iegūšanas ceļu. Cita izvēle atveras no 102. līmeņa pēc cita ceļa īstās iegūšanas atlīdzības. Papildu ieroču noteikumi salīdzināti ar Legion laika druīdu maršruta aprakstu. [Druīdu klases zāles maršruts](https://www.wow-pro.com/druid-artifact-and-class-hall/)

| Specializācija | Atbilde | Burvestība | Izvēles atzīme | Iegūšanas sākums | Iegūšanas atlīdzība |
|---|---:|---:|---:|---:|---:|
| Balance | 529 | 200576 | 40781 | 40783 | 40838 |
| Feral | 530 | 199649 | 40701 | 42428 | 42430 |
| Guardian | 531 | 199650 | 40702 | 41468 | 40647 |
| Restoration | 545 | 199651 | 40703 | 40649 | 41689 |

Tabulas ceļi pārbaudīti pret lokālajiem Legion 7.3.5 izvēles, burvestību un kvestu datiem. Pirmās izvēles kreditēšanu joprojām veic oriģinālā burvestība un klases zāles skripts. Izvēle sāk attiecīgo iegūšanas kvestu, un artefakts tiek iegūts tālākajā ceļā.

## Servera pārbaudes

- `Test-QuestObjectLootNative.ps1 -DruidArtifactChoice` testam tika piesaistīta Release spēles bibliotēka, un tas tika palaists izolētā datubāzē. Pārbaudīti nakts elfs, taurens, vorgens un trollis. Katrs pieņēma kvestu pie īstā Rensar, atkārtoti atvēra izvēli, izvēlējās vienu no četriem ceļiem, saņēma tieši vienu ieskaiti 101296 un nodeva kvestu. Katrs ceļš deva pareizo sākuma kvestu.
- Atbildes pirms kvesta pieņemšanas un par otru ieroci pirms tiesību iegūšanas tika noraidītas. Papildu izvēles nosacījumi pārbaudīti ar 98. un 102. līmeni un ar determinētiem iegūšanas noslēguma stāvokļiem. Atsevišķā sākotnējo datu pārbaudē atjaunots vecais sarunas nosacījums un reproducēta pazudusī iespēja atkal atvērt izvēli.
- Pirmajā izolētajā mēģinājumā trūka trīs nesaistītu Dalaran skriptu piesaistes no darba datiem, un pārbaude bija atstājusi noslēguma kvestu aktīvajā žurnālā pēc atlīdzības atzīmes ierakstīšanas. Piesaistes tika pārnestas no darba datiem tikai uz izolēto kopiju. Atkārtotā pārbaude izņēma aktīvo kvestu pirms atzīmes ierakstīšanas atbilstoši servera atlīdzības secībai. Labotais un sākotnējo datu kontrolmēģinājums abi noslēdzās ar tukšu stderr un bez jaunām avārijām vai datubāzes kļūdām.
- Migrācija sekmīgi izpildījās divreiz uz vieniem un tiem pašiem izolētajiem datiem. Atsevišķā migrācijas sargpārbaudē pievienots pielāgots nosacījums. Migrācija ziņoja par konfliktu, un pagaidu tabulā saglabājās visi 106 ieraksti.
- Ar šo Release spēles bibliotēku atkārtoti pārbaudītas *Okrilla’s Revenge* un *Enohar’s Revenge* trīs katlu atlīdzības un Nethergarde krātuvju laupījums. Testa sākotnējā palaišanā kļūdas izraisīja nesaistītu Barrens skriptu reģistrēšana. Pēc to izņemšanas no šīs pārbaudes ielādes secības tests noslēdzās ar tukšu stderr un bez jaunām servera kļūdām.

## Izvietošana un tīrīšana

Darba MySQL reģistrēja migrāciju 66 kā `RELEASED` ar SHA-1 `9BB35A3DF01BB154D2CA9F7F59C607F7E7EFDA4D`. Ielādēti deviņi sarunas, divpadsmit izvēlnes un 84 atbilžu nosacījumi. `worldserver.exe` SHA-256 ir `8A014C0BF6531AD5F7957913DAE728BFEA025CACF0247983683C6FE677DDC9ED`. Gala saistē pārbaudīti `game:Player.obj`, `game:MiscHandler.obj` un ielādēto spēles skriptu bibliotēka.

Darba `worldserver` ar PID 2976 sasniedza gatavību un noslēdzās ar kodu 0. Pēc palaišanas nebija jaunu datubāzes kļūdu, brīdinājumu vai avāriju. Privātā MariaDB ar PID 22028 korekti noslēdzās ar kodu 0. Iepriekšējie jauktie darba žurnāli saglabāti.

Arhīvā `fixed/2026-12-05-druid-artifact-choice/` saglabāti 207 diagnostikas faili. Arhīva manifesta SHA-256 ir `B4C0A47528324FD4FC7A7FF54C7324BD15FC231025A438260966148E70686B22`. Izdzēsti 18 aizstāti būves faili ar 1 661 789 952 baitiem. Dzēšanas manifesta SHA-256 ir `A0D7164D95E53CC0E2365AB239972327025EEEA43B0282D6C6841C6255D96B0D`. Jaunākā atkopšanas kopija ir `continuation/druid-artifact-choice-rollback`.

Klientā vēl nav pārbaudīta izvēlnes attēlošana un aizvēršana, katra artefakta pilnais iegūšanas ceļš un atsevišķie vēlākie papildu ieroču kvesti.

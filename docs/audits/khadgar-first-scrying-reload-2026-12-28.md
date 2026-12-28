# Eyes of the Archmage (35994) saglabātais progress

Iepriekšējā būvē saglabāts `COMPLETE` ieraksts bez mērķa `84690` pēc ielādes slēpa Khadgara ainas izvēli. Tāds pats ieraksts aktīvā sesijā ļāva pie Khadgara saņemt atlīdzību bez ainas mērķa.

Pēc saglabāto mērķu ielādes serveris atjauno nepilnīgu `35994` ierakstu uz `INCOMPLETE` un noņem kvesta žurnāla pabeigšanas atzīmi. Atlīdzības pārbaude pie Khadgara atjauno arī vecu ierakstu aktīvā sesijā un pieprasa mērķi `84690`. Saglabātais mērķis ar skaitu `1` ļauj kvestu nodot. Ainas sākšana atkal ir pieejama Khadgara dialogā, un atlīdzība izmanto esošo kvesta ceļu.

## Servera pārbaudes

- Izolētā datubāzē ar īstajiem ielādes vaicājumiem pārbaudīti abi saglabātie stāvokļi. Iepriekšējā būve atstāja ierakstu bez mērķa pabeigtu un izsniedza atlīdzību tādam pašam ierakstam aktīvā sesijā. Labotā būve atjaunoja dialoga izvēli, saglabāja nopelnīto mērķi un noraidīja priekšlaicīgu atlīdzības pieprasījumu. Pagaidu ieraksti pēc pārbaudes izdzēsti, un izolētā MariaDB beidza darbu ar kodu `0`.
- Pārbaudīta abu frakciju pieņemšana, abi priekšnoteikumi, ainas atcelšana un atkārtošana, iziešana no spēles, svešs ainas instances identifikators un atkārtoti pabeigšanas paziņojumi. Abi dalībnieki pēc ainas izpildes saņēma mērķi, nodeva kvestu pie Khadgara un pieņēma *Fugitive Dragon* (`36000`). Tuvumā esošais grupas dalībnieks mērķi nesaņēma. Ainas attēls, skaņa, kameras pāreja un tālākais ceļš Nagrandā vēl jāpārbauda klientā.
- Pirmajam salīdzinājuma mēģinājumam izolētajā datu kopā trūka ar esošo kodu saistītās *Power Unleashed* burvestības reģistrācijas. Atkārtotiem mēģinājumiem privātajās pagaidu tabulās ielādēta jau izlaistā migrācija `2026_12_19_29_khadgar_power_unleashed.sql`. Abi gala mēģinājumi beidzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.

## Izvietošana un tīrīšana

Pārbaudīti abi `35994` un `84690` nosacījumi gala binārajā failā no faktiskajiem `Player.obj` un `zone_talador.obj` saites ievades failiem. Kanoniskā `worldserver.exe` kontrolsumma SHA-256 ir `F991D55DE07DF18E66F3005C20729F158E45250C6328AC4FCA3BA0D5E642D763`. Serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jaunām avārijām, brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem. Esošais jauktais `DBErrors.log` ir saglabāts.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-28-khadgar-scrying-reload/` saglabāti 87 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. Noņemti deviņi pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 493 406 313 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie saites ievades faili. Dzēsto failu manifesta SHA-256 ir `55F24EBCC26BBCE7893E4528772C00D9ABA0D03A47BAFA66170AB6A59F9E9BFE`.

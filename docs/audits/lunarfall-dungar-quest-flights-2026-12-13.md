# Dungara izvēles lidojumi no Lunarfall

Dungar Longdrink 81103 šablonā dialoga ID bija 0. Darba 7.3.5 dati saturēja dialogu 16597 un tā SmartAI izvēles. Tikko atklātam lidojuma punktam pirmais klikšķis atklāj mezglu, un nākamā saruna atver dialogu. Tā sintētiskie tēli atvēra 2. un 3. izvēli ar atbilstošu aktīvu kvestu visos trīs Lunarfall izvietojumos.

| Kvesti | Izvēle | Burvestība | Taksometra ceļš | Izvēles ieskaite |
|---|---:|---:|---:|---:|
| 34676 un 37183 The Critical Path | 2 | 164244 | 4266 | 81488 |
| 34674 un 37184 Taking the Fight to Nagrand | 3 | 164269 | 4269 | 81525 |

Abi pāri jau pēc pieņemšanas ir gatavi nodošanai, jo lidojums ir izvēles mērķis. Parastā nogalināšanas ieskaite apstrādā nepabeigtus kvestus, tāpēc agrāk īsts lidojums varēja sākties ar skaitītāju 0. Pēc atbilstošās 26972 taksometra burvestības sekmīga starta serveris tagad atjaunina vienu precīzi atbilstošu aktīvā kvesta izvēles mērķi. Migrācija sasaista sākotnējo dialogu un lieto tos pašus kvesta stāvokļa nosacījumus arī SmartAI darbībām.

## Pārbaude

- Sākotnējā būvē visiem pieciem maršrutiem trūka attiecīgās izvēles. Ar dialoga migrāciju vien tie palaida īsto taksometra ceļu, un izvēles skaitītājs saglabājās 0.
- Ar pilnu labojumu 34676 no 1158, 34674 no 1159 un 1331, 37183 no 1158 un 37184 no 1159 palaida pareizo ceļu. Sakņots spēlētājs nesaņēma ieskaiti. Pēc atkārtošanas ar atļautu startu skaitītājs kļuva 1, un atkārtota izvēles pakotne to nepalielināja.
- Pēc migrācijas uzlikšanas katrs no pieciem variantiem sasniedza atlīdzību pie īstā 79133 vai 79263. Izmantots viens tēls katram variantam un kontrolēta pārcelšana uz nodošanas vietu. Pirmajā darba datu zondē trūka Nagrand 6755 zonas fāžu konteksta. Pēc sākotnējo fāžu ielādes visi pieci varianti izturēja pārbaudi. `Test-LunarfallQuestFlights.ps1` atkārtoti apstiprināja četras izvēles un visus trīs izvietojumus darba MySQL.
- Klientā vēl jāapstiprina pilns lidojums līdz nolaišanās punktam un izvēles ieskaites attēlojums.

Sasaistē lietota pārbaudītā `SpellEffects.obj` no salabotās `game.lib`. Darba `worldserver.exe` SHA-256 ir `5064EE6269E95D29DCB05C5651205834948F86A5B4AD595A06C273ED7B987674`. Palaistie `worldserver` un `bnetserver` sasniedza gatavību, un abi izslēdzās ar kodu 0. Migrācija tika ielādēta. Kanoniskajā `Crashes` neparādījās jauni faili, `DBErrors.log` nepapildinājās, un palaišanas vai galīgajās zondēs nebija jaunu servera brīdinājumu vai kļūdu. Lokālā diagnostika saglabāta `build-extractors/bin/Release/fixed/2026-12-13-draenor-open100/`.

# Halls of Reflection no ieejas līdz kvesta nodošanai

## Labojumi

- Atkārtota derīga ievada sarunas pakete ieplānoja ainu divreiz. Sākotnējā pārbaudē izveidojās divi Uther un divi Lich King. Jaina un Sylvanas tagad patērē izvēli vienreiz un saglabā abas sākotnējās izvēlnes iespējas.
- Nāves paziņojumu šis kodols jau izsauc ar miruša aktiera stāvokli. Vecais skaitītājs virzīja gauntlet uz priekšu, kad nomira priekšpēdējais pretinieks. Tagad ieskaita tikai pašreizējā viļņa reāli izsauktā aktiera nāvi un gaida līdz pēdējai.
- Ienākot pēc neveiksmes ar uzvarētu Falric vai ielādējot saglabātu instanci, atsākas sestais vilnis. Falric un Marwyn aktieru ielāde saglabā agrāk nopelnīto uzvaru. Frostworn General paliek nepieejams līdz Marwyn uzvarai.

## Servera regresija

`Test-QuestObjectLootNative.ps1 -HallsOfReflectionQuest` izolētā 7.3.5 datu kopijā pārbaudīja Horde `24802` un Alliance `24500` no sākotnējā Pit of Saron kvesta devēja līdz kvesta nodošanai. Normal režīmā abas frakcijas izpildīja pilno ievadu, un Heroic režīmā abas izmantoja saīsināto ievadu.

Katrs variants izgāja astoņus pretinieku viļņus ar 34 pretiniekiem, Falric un Marwyn kaujas pārejas, Frostworn General, četras ledus sienas, bēgšanas objektīvus un atlīdzības paketi. Pēdējos sitienus pārmaiņus veica spēlētājs un pets. Atsevišķi pārbaudīta atkārtota ievada izvēle, nepareizais trigera virziens, dzīva pēdējā viļņa pretinieka gaidīšana, viļņa tīrīšana pēc dabiskā evade callback, sākšana ar sesto vilni un saglabātas instances atvēršana gan pēc Falric, gan pēc Marwyn un bēgšanas.

Starppārbaužu pretpiemēri reproducēja divkāršu ievadu, pāragru pāreju un Falric statusa zaudēšanu. Divus testa infrastruktūras izņēmumus izraisīja nepabeigta testa dalībnieka atsaistīšana no instances un divi atsevišķi kartes resursu īpašnieki vienā testā. Izolētās MariaDB brīdinājumi par pārtrauktiem savienojumiem sakrita ar kartes resursu testa izņēmumu, un datubāze apstājās korekti. Pēdējā servera regresija noslēdzās ar izejas kodu 0, tukšu stderr un bez jaunām avārijām, DB kļūdām vai servera brīdinājumiem.

Tests izmanto kontrolētu spēlētāju pārvietošanu un native kaujas, instanču, sarunu, kvesta un atlīdzību kodu. 7.3.5 klienta vizuālā gaita, audio un spēlētāju pārvietošanās pašā klientā vēl nav pārbaudīta.

## Release un diagnostika

Saistīšanas komanda izmantoja `build-extractors/src/server/scripts/Release/scripts.lib`. Izvietotā PE faila un saistīšanas kartes pārbaude apstiprināja ievada izvēles, viļņu un nāves apstrādātāju un Falric aktiera objektus. Izvietotā `worldserver.exe` SHA-256 ir `553A184EFC67B48B13804D34711D7605140F17E31E9F36B51B1D8FC0D62F02D9`. Kanoniskais serveris palaidās līdz `ready` un korekti apstājās bez jaunām avārijām, brīdinājumiem vai DB kļūdām.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-03-halls-of-reflection-gauntlet` saglabāti pārbaudes rezultāti, diagnostika un tīrīšanas saraksts ar 158 pārbaudītām SHA-256 kontrolsummām. Pagaidu testa izvades un būvējumi atbrīvoja 3 813 393 183 baitus. Darba mapē palika iepriekšējā kanoniskā būvējuma atkopšanas kopija.

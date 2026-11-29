# Hacking the Construct (14430)

## Cēlonis

Izvēlnei `36599/0` nebija aktīva kvesta nosacījuma. To varēja izvēlēties spēlētājs bez kvesta, un konstrukts aizgāja līdz pēdējam no četriem maršruta punktiem. Vecā `SmartAI` secība izsauca vienu un to pašu burvestību uz vairākiem individuāli izvēlētiem tēliem un pēdējā punktā sasaistīja šo darbību rezultātus ar kvesta pabeigšanu. Native `68998` centrs vienmēr ir pie konstrukta un tās rādiuss Legion `26972` datos ir 40 jardi.

Izolētajā vecās secības pārbaudē konstrukts beidza maršrutu, bet nenonāca līdz piesaistītajai ieskaitei. Tā paša saglabātā `SmartAI` ieraksta `9` izpilde atsevišķi pabeidza kvestu abiem tuvumā esošajiem spēlētājiem, kuriem tas bija pieņemts, un parādīja divus novecojušās `AreaExploredOrEventHappens` darbības ierakstus. Ieraksts izmantoja attālumu līdz konstruktam bez sasaistes ar spēlētāju, kas sāka maršrutu.

## Labojums

- Oriģinālo izvēli var izmantot spēlētājs ar aktīvu, nepabeigtu `14430` ierakstu. Konstrukta faktiskā izvēle un konkrētā kvesta pieņemšana piesaista spēlētāju vienam maršrutam. Ja spēlētājs atmet kvestu, attālinās vairāk nekā 100 jardu no konstrukta vai konstrukts priekšlaicīgi iet bojā, maršruts beidzas bez ieskaites. Priekšlaicīgas nāves ceļā kredītu nepiešķir arī tad, ja sitienu izdarīja spēlētājs, pets vai sargs.
- Saglabātas oriģinālās Enrage un dialoga darbības, četri punkti, divas pauzes un abu izmeklētāju native `SpellHit` darbības. Katrā pauzē konstrukts izpilda vienu oriģinālās laukuma burvestības cast ar `36592` un `36593` mērķu atlasi. Ieskaitei vajadzīga abu cast izpilde un maršruta noslēgums. Ja nometne ir iztīrīta, izpildīts cast joprojām skaitās, jo kvesta datos nav kill mērķa. Nepabeigtam maršrutam un neizpildītam cast ir noteikts gaidīšanas limits.
- Pēc pabeigšanas kredītu saņem uzsācējs un atbilstošie grupas biedri native grupas atlīdzības attālumā un tajā pašā fāzē. Tiek lietota standarta pabeigšana un kvesta pabeigšanas pakete. Saglabāti agrāk pabeigtie kvesta ieraksti, jo sākotnējā quest struktūra nesaglabāja atsevišķu maršruta pierādījumu. Kvesta `14429` priekšnosacījums un nodošana `36596` paliek sākotnējos datos.

## Pārbaude

- `Test-QuestObjectLootNative.ps1 -HackingConstruct` izmantoja native gossip paketes, izolētās MariaDB novietojumus, servera kustību visos četros punktos un abus `68998` izsaukumus. Abās pieturās apstiprināta viena `36592` un viena `36593` nāve no sava native `SpellHit` ieraksta. Pārbaudīta ieskaite maršruta uzsācējam un tiesīgam grupas biedram, kā arī tās nepiešķiršana nesaistītam spēlētājam un attālam grupas biedram. Kvesta pabeigšanu un tiesības saņemt atlīdzību pārbaudīja no native statusa un `CanRewardQuest`.
- Pārbaudīta nepieejamā sarunas izvēle bez kvesta un aktīvas ainas laikā, ārpus pieturas noraidīts `68998`, atmešana un jauna pieņemšana, vecās izvēles atkārtošana, un nākamais gājiens iztīrītā nometnē. Automatizētā pārbaude izmantoja servera tēlus bez WoW klienta. Klientā vēl jāpārbauda dialogs, burvestību vizuālais efekts, maršruta aina un faktiskā nodošana. Priekšlaicīgas nāves un atvienošanās zarus pārskatīja kodā.
- Testa sagatavošanā ielādēta native ekipējuma tabula, ievērots NPC atjaunināšanas intervāls un izmantoti četri īsti, pārbaudītajai fāzei atbilstoši izmeklētāju novietojumi. Attālā biedra pozīcijai lietotas tiešas koordinātas un pārbaudīts faktiskais attālums. Agrākajos skrējienos saglabātie testa sagataves kļūdu ieraksti atšķiras no sagaidītās vecās ieskaites darbības diagnostikas. Labotais skrējiens beidzās ar kodu `0`, tukšu `stderr` un bez jauna avārijas faila vai `DBErrors.log` ieraksta.

## Uzlikšana

- Migrācija sekmīgi izpildīta izolētajā MariaDB divas reizes. Gala saistīšanā apstiprinātas aktuālās Release `scripts.lib` un `game.lib`, konstrukta AI un `68998` burvestības skripta simboli. Kanoniskā `worldserver.exe` SHA-256 ir `DB40B5BBFABDCAB3D3B1371D126833714E5D073835544818B70D93ADF98FF28F`.
- Kanoniskais serveris sasniedza `ready` un pēc `server shutdown 0` noslēdzās ar kodu `0`. Dzīvā MariaDB apstiprināja `2026_11_29_03_hacking_construct.sql` stāvokli `RELEASED` ar SHA-1 `4AE3592FC567FA8C6A557FF9BA5CF4DF6FDCC605`, abas pauzes, `68998` un izvēles piesaisti, abus izmeklētāju ierakstus un `14430` nodošanas datus. Starta pārbaudē netika pievienoti brīdinājumi, avāriju faili vai `DBErrors.log` ieraksti. Arī izolētā MariaDB beidza darbu ar parasto izslēgšanu.
- Vietējā `build-extractors/bin/Release/fixed/2026-11-29-hacking-construct` arhīvā ir 180 faili ar pārbaudītām SHA-256 kontrolsummām. Izdzēsti 22 pagaidu faili, kopā 906 815 136 baiti. Saglabāta atcelšanas kopija `.codex/hacking-construct-20261129/worldserver.previous.exe`. Pēc tīrīšanas pārbaudīti kanoniskā servera un konfigurācijas kontrolsummas. Iepriekšējais jauktais `DBErrors.log` saglabāts.

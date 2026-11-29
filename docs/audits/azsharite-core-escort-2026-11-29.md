# Azsharite Core piegāde (14310)

## Cēlonis

Azshara reaktora konsole `195683`, izvietojums `34713`, bija savienota ar notikumu `22314`. Tam nebija izpildāmas darbības. Servera pārbaudē ar sākotnējiem datiem konsole pārslēdzās aktīvajā stāvoklī, un ratiņi palika neizsaukti. Vecie SmartAI ieraksti bija atkarīgi no tuvākā aktiera. Darbinieka maršruta pēdējais punkts piešķīra ieskaiti `36096` pēc spēlētāja tuvuma, pārim nebija kopīga ierašanās apstiprinājuma.

Legion 7.3.5 dati dod `68389` piecu sekunžu periodu un `68380` pārkaršanu. Pārkaršanas otrais efekts atlasa tuvumā esošu vienību, lai gan pašas burvestības diapazons ir nulle. Pēc pirmās nodzēšanas `68389` turpināja darboties ar 32 reģistrētiem periodiem, bet karstuma aura neatgriezās. Piegādes izmēģinājumā ar ratiņu GUID `KilledMonsterCredit` izmantoja ratiņu ierakstu `393410` un mērķis `36096` palika nulle.

Salīdzināti vietējie Legion 26972 DB2 un hotfix dati, MariaDB pasaules dati, SmartAI un burvestību kods, kā arī vietējie TrinityCore 4.3.4 Azshara SQL faili. Klienta datos `68370` izsauc `36105`, `68374` izsauc `36136`, un `68379` satur `36096` piegādes ieskaiti. Šajā serverī izmantoti jau ievietotā darbinieka `36958` un ratiņu `393410` maršruti. 1:44 garā spēles ieraksta secība apskatīta kadros ik pēc astoņām sekundēm no sviras līdz galapunktam. Tajā redzams reaktora starts, darbinieks pie ratiņiem un atkārtota dzēšana. [Spēles ieraksts](https://www.youtube.com/watch?v=7ERrqYvPF34)

## Labojums

- Konsole izmanto īsto notikumu `22314` un pieļauj tikai tuvumā esošu dzīvu spēlētāju ar aktīvu piegādi un līdzi esošu Fireliminator X-21. Redzamības pārbaude starā uz sviru izlaiž pašas sviras modeli un saglabā apkārtējās ģeometrijas un spēlētāja fāzes pārbaudi.
- Viens kopīgais darbinieks apstrādā vienu pieņemtu mēģinājumu. Ratiņi sāk kustību pēc darbinieka pirmā punkta un vietējā kodola `36105` apstiprinātas iekāpšanas transportlīdzekļa `224` sēdvietā `0`. Paliek darbinieka sākuma runa, pētniecības praktikantu dialogs un abi 17 un 16 punktu maršruti. Ratiņu sēdvieta rezervēta kodolam.
- `68380` otrais efekts meklē pāra faktisko darbinieku, izmantojot kodola sēdvietu, ratiņu izsaucēju un izvietojumu `98279`. Pārējās burvestību atlases saglabā vispārējo ceļu. Fireliminator `68283` reālais trāpījums nodzēš pāra kodolu, un `68389` to var atkārtoti uzkarsēt.
- Ieskaiti `36096` piešķir, kad abi aktieri sasnieguši savus pēdējos punktus, kodols vēl ir dzīvs un uzdevuma īpašnieks atrodas tuvumā. Izmanto standarta nogalināšanas mērķa API ar marķiera ierakstu un standarta grupas atlīdzības attālumu. Mērķi `267623` un `267624`, priekšmets `49132`, iepriekšējais uzdevums `14308`, sākuma Squawkbox un Assistant Greely paliek vietējos datos.
- Atmešana, nederīgs mēģinājums, ilgstoša attālināšanās vai zudis kodols atbrīvo ratiņus un atjauno kopīgo darbinieku. Par cīņas trāpījumiem, nogalināšanu vai izdzišanu piegādes ieskaites nav.

## Pārbaude un uzlikšana

- `Test-QuestObjectLootNative.ps1 -AzshariteCore` privātajā MariaDB vispirms reproducēja konsoles aktivizēšanu bez ratiņiem. Pēc labojuma pārbaudīja attālinātu un neatļautu sviras klikšķi, paralēlu klikšķi, sēdvietu, īstu `CMSG_USE_ITEM`, atkārtotu pārkaršanu, abu aktieru kustību līdz galam, ieskaiti īpašniekam un tiesīgam grupas biedram, blakusstāvētāja izslēgšanu un jauna mēģinājuma atmešanu ar tūlītēju atkārtotu pieņemšanu. Atkārtotas lietošanas pārbaudē ar servera API atjaunota sviras gatavība un darbinieka respawn stāvoklis. Šī pārbaude nemēra dabisko gaidīšanu starp mēģinājumiem.
- Release kompilācija sasaistīja atjaunotus `game.lib` un `scripts.lib`. Privātajā MariaDB migrācija izpildījās divreiz. Pamatserverī migrācija ir `RELEASED`, SHA-1 `9FB732A21F9744237ACF5D1425574483538CFCD3`. Uzliktā `worldserver.exe` SHA-256 ir `BF13C6549FFF1561ED9415382ED54A07A7F96A8BEFF64E6E413FEE6A80DE5A6E`.
- Pamatserveris sasniedza `ready` un pēc `server shutdown 0` beidza darbu ar kodu 0. Gala pārbaudēs nebija jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu. Agrākie nesaistītie ieraksti saglabāti. Privātā MariaDB apturēta ar tās pārvaldības komandu.
- Diagnostikas arhīvs `build-extractors/bin/Release/fixed/2026-11-29-azsharite-core` satur 341 failu ar pārbaudītām kontrolsummām. Dzēsti 36 pagaidu faili, atbrīvojot 1 257 522 038 baitus. Saglabāts pēdējais atkāpšanās būvējums `.codex/azsharite-core-20261129/worldserver.previous.exe` un atkārtoti izmantojamais testa kods.
- 7.3.5 klientā vēl jāpārbauda vizuālais starts, karstuma un iespējamā sabrukuma attēlojums, faktiskā atkārtotās lietošanas gaidīšana un nodošana pie Assistant Greely.

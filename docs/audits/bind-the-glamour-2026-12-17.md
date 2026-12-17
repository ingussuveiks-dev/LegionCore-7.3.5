# Bind the Glamour (31084)

Chief Rikkitun pēc kvesta pieņemšanas piedāvā sākotnējo sarunas izvēli 62593. Pēc tās personīgais Chief Rikkitun 63118 dodas uz rituāla vietu un atgriežas ciemā. Citi spēlētāji joprojām redz savu publisko kvestu devēju. Serveris piešķir mērķi 63119 pēc reālas ierašanās, burvestības un tās norises pie spēlētāja. [Migrācija](../../sql/updates/world/2026_12_17_40_bind_the_glamour.sql)

26972 datos apstiprināti personīgās NPC kopijas parametri 3053, rituāla burvestība 122957 un ainas 130243 agrīnā efekta 197 saite uz pakotni 219. Pakotnes skripti vada ciema iedzīvotāju gājienu. Servera Chief Rikkitun maršrutu noteicu no kvesta mērķa koordinātām 587, 4000 un faktiskās navigācijas ģeometrijas. Sākuma un noslēguma frāzēm izmantoti esošie teksti 62590 un 62594. Desmit sekunžu rituāla ilgums ir rekonstruēts no pārskatītiem 2016. gada video posmiem bez skaņas. Spēles klients vēl jāpārbauda, īpaši ciema iedzīvotāju attēlojums, rituāla runa un pilnā gājiena vizuālā atbilstība. [Spēles video](https://www.youtube.com/watch?v=CmpVCjmNjNY) · [Kvesta gaita](https://warcraft.wiki.gg/wiki/Bind_the_Glamour)

`bind-the-glamour-native-02` abām frakcijām pārbaudīja pieņemšanas ierobežojumu bez Great Vessel, sagaidītu priekšnosacījuma atlīdzību testa tēlam, īsto sarunas izvēli, navigācijas kustību, ainas nosūtīšanas servera apstiprinājumu, rituālu un nodošanu. Papildu gadījumi pārbaudīja atmešanu, atkārtotu pieņemšanu, aiziešanu no kustīgā Chief Rikkitun, agras ieskaites noraidīšanu un publiskā NPC redzamību svešam spēlētājam. [Pārbaudes kods](../../tools/tests/NativeBindTheGlamour.cpp)

Izolētā pārbaude, privātā MariaDB un darba `worldserver` noslēdzās ar kodu 0. Darba serveris sasniedza gatavību bez jaunām kļūdām, brīdinājumiem vai avārijām. Esošais jauktais `logs/DBErrors.log` saglabāts ar 15 804 baitiem, un `Crashes` bija tukša. Gala sasaistē pārbaudīts `bind_the_glamour.obj`, `SpellEffects.obj` un saglabātie Crumbling Hall izsaukumi.

Darba migrācija ir `RELEASED` ar SHA-1 `47DFCB75CC11A4ABE530C021921BC19C0BCBC212`. Darba `worldserver.exe` SHA-256 ir `65C4D8FC72B88639D1345AF17B924D76EEDD5BB2CE633CB694E0B6ABBB1567E3`.

Atjaunošanas kopija, trīs SQL izraksti un 117 diagnostikas faili ir `build-extractors/bin/Release/fixed/2026-12-17-bind-the-glamour`. Diagnostikas manifesta SHA-256 ir `D89B2D9C3EFA268B8626093EAB3A78313831DAE1D64DE7CA054713A682AF30F1`. Dzēsti desmit pagaidu būves faili jeb 568 019 171 baits. Dzēšanas manifesta SHA-256 ir `1E9FB087FB992FC348412D32AC019D8367F49C098CA5108B68B4DB048418F6D2`.

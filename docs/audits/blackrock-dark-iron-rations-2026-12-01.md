# Dark Iron Army 28406 un 28463

Blackrock Depths 26 esošie graudu maisi `207165` izmanto slēdzeni `1941`. Iepriekš parasta objekta izmantošana ieskaitīja maisu arī bez indes darbības. Abu frakciju sākotnējā servera zonde šo kļūdu reproducēja.

Legion `26972` datos izsniegtās indes `64341` priekšmeta efekts `12797` izsauc `90417`, kura pirmais efekts atver īsto maisa slēdzeni. Labojums piesaista esošo mijiedarbību šim priekšmetam un aktīvajam kvesta mēģinājumam. Tas saglabā lietošanas attālumu, redzamību, fāzi, parasto objekta stāvokļa maiņu un atkārtotu pieejamību pēc tā atjaunošanās. Esošie pasaules dati saglabāti.

`Test-QuestObjectLootNative.ps1 -DarkIronRations` izgāja Alliance un Horde. Pārbaudīti devēji `13283` un `47233`, inde somā, `CMSG_GAME_OBJ_USE` un `CMSG_USE_ITEM`, atteikšanās un jauna indes saņemšana, seši atšķirīgi oriģinālie maisi un atlīdzība ar parasto izvēles pieprasījumu. Neieskaita brīvu burvestības izsaukumu, tukšu objekta mijiedarbību, darbību pēc indes izņemšanas vai atkārtotu darbību uz tikko saindēta maisa. Sešas `-TwilightCreed` versijas joprojām izgāja.

Agrīnajā zondē trūka Alliance trenera fāzes `7435` un līdz pirmajam kartes atjauninājumam oriģinālais maiss vēl nebija gatavs. Abi apstākļi pārbaudīti ar faktiskajiem servera stāvokļiem. Sākotnējais un labotais tests, saglabātie seši Twilight testi un kanoniskā palaišana beidzās bez jauniem avāriju failiem, `DBErrors` ierakstiem vai servera brīdinājumiem. Kanoniskās pārbaudes process `24580` aizvērās ar kodu `0`. Pārbaudīta faktiskā `GameObject.obj` un `Spell.obj` piesaiste.

Kanoniskā `worldserver.exe` SHA-256 ir `5F355380FA2BEBE8E606218046F5A0BD02265F026E39B5173286C14411C61BB0`, saišu kartes SHA-256 ir `51CE62AA8CD610244BDCF0C5EDAE15D668F60AC4078CDDE3DF595C57B4268386`. 95 arhivētu diagnostikas failu manifests atrodas `build-extractors/bin/Release/fixed/2026-12-01-dark-iron-rations`, SHA-256 `220DD9DC4B4B0339874F99D0FC27ACD3C1D5009A901246631F7EEC74BEFADEE0`. Pēc pārbaudes izdzēsti 20 lieki būvējuma faili un viena novecojusi atcelšanas kopija šo failu skaitā, kopā 2 152 928 732 baiti. Paturēti divi jaunākie atcelšanas pāri un esošais jauktais 828 baitu `DBErrors.log`.

Klientā vēl jāpārbauda maisa animācija un darbības attēlojums.

# Talrendis Lorekeeper cīņa (36849)

Talrendis Lorekeeper jau varēja lietot *Wrath* `9739` un *Moonfire* `15798` no NPC veidnes, bet esošais SmartAI nebija piesaistīts, un pretinieks neatkāpās pie zemas veselības. Vietējās SmartAI rindas nodala distances, zemas manas un atkāpšanās fāzes. TDB 735.00 ieraksts apstiprina abas burvestības un atkāpšanās standarta emote pie 15% veselības.

Atjaunota pašreizējā SmartAI piesaiste. Pie 15% veselības atkāpšanās sākas gan distances, gan zemas manas fāzē. Pāreja un palīdzības meklēšanas darbība notiek vienā SmartAI notikumu ķēdē. Kad pretinieks pārtrauc cīņu, skripts atiestata fāzi un vienreizējos kaujas notikumus nākamajai cīņai. Saglabāta abu burvestību darbība un piecu nāvju mērķis *Commando Drop* kvestā `24434`.

## Servera pārbaudes

- `NativeAzsharaLorekeeper.cpp` sākotnējos datos atkārtoja vispārīgo cīņu ar burvestībām un bez atkāpšanās. Gala zondē uz īstā novietojuma `97967` Lorekeeper lietoja *Wrath* un uzlika *Moonfire*. Pārbaudīta tuvošanās tuvcīņai zem 15% manas, distances uzvedības atjaunošanās virs 30%, atkāpšanās pie zemas veselības abās fāzēs, atgriešanās savā vietā un atkārtota cīņa. Zonde uz sliekšņu pārbaudes laiku fiksēja manas atjaunošanos, lai dabiskā atjaunošanas takts neizmainītu pārbaudāmo vērtību.
- Atkāpšanās nepalielināja kvesta skaitītāju. Mednieka mājdzīvnieks ar pēdējo sitienu deva saimniekam vienu ieskaiti, un spēlētāja vienā sitienā nogalināts otrs īstais Lorekeeper `97969` palielināja skaitītāju vēl par vienu. Kvesta atlīdzības ainu aptver atsevišķa iepriekšējā zonde. [Commando Drop audits](azshara-commando-drop-2026-12-21.md)
- Pirms gala varianta zonde atklāja, ka ar fāzes numura atiestatīšanu nepietiek, lai atkārtoti izpildītu vienreizējos notikumus. Izolētajās tabulās gala migrācija tika izpildīta divreiz. Zonde un darba serveris pabeidza darbu ar kodu `0`, bez jauniem brīdinājumiem, kļūdām, assertion, avāriju ziņojumiem vai `DBErrors.log` papildinājumiem. Darba datos nolasītas precizētās SmartAI saites un `RELEASED` migrācijas SHA-1 `E7A5F09A3C4B3EB7F8102B88D194D40942D3380D`. Datu labojumam izmantoja esošo darba `worldserver.exe` ar SHA-256 `8D0ED4B8234AF41BD08813486540B41E0D041561D3B26595B744828A34F54D4B`.

## Klienta pārbaudes

Klientā vēl jāpārbauda burvestību un atkāpšanās attēlojums, palīdzības meklēšanas ceļš pie citiem dzīviem sargiem un piecu nāvju skaitītājs parastā izspēlē.

## Diagnostika

Lokālajā `build-extractors/bin/Release/fixed/2026-12-21-azshara-lorekeeper/` arhivēti 205 faili ar SHA-256 manifestu `E530E66FF77C56E0D30581C23F1404B9FAD1CFDB4106F87B5AE849E9D818D14C`. Noņemti trīs pagaidu būves faili ar 66 338 366 baitiem. Dzēsto failu kontrolsummas glabājas līdzās arhīva manifestam.

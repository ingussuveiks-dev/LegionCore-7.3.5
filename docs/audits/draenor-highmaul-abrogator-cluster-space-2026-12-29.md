# Legacy of the Sorcerer Kings (35998) un Abrogator Stone Cluster

Atverot `115981` ar oriģinālo burvestību `170648`, iepriekšējā būve pārbaudīja, vai somā ietilpst viens `115280`. Ja esošajā akmeņu kaudzē bija viena brīva vieta un somas bija pilnas, spēlētājs saņēma vienu no pieciem akmeņiem un zaudēja kopu.

Serveris šai kopai pārbauda vietu visiem pieciem akmeņiem pirms burvestības un atkārto ietilpības pārbaudi priekšmetu izveides brīdī. Tas patērē tieši izmantoto kopu pēc visu piecu akmeņu ievietošanas somā. Pēc vietas atbrīvošanas var atvērt to pašu kopu.

## Servera pārbaudes

- Izolētā Highmaul reidā abas būves saņēma īstu kopu no otrā Twin Ogron. Iepriekšējā būve ar pilnu somu saglabāja tikai vienu akmeni un patērēja kopu. Labotā būve atstāja akmeņus un kopu neskartus. Pēc vienas somas vietas atbrīvošanas tas pats priekšmeta lietošanas pieprasījums piešķīra piecus akmeņus un patērēja vienu kopu.
- Konta bonusa pārbaudē Mar’gok piešķīra sešus akmeņus pirmajam tēlam un septiņus tiesīgajam tā paša konta nākamajam tēlam. No dvīņiem abi saņēma atsevišķu piecu akmeņu kopu, un konta bonusam bija viens brīvs papildu akmens. Ar parastajām laupījuma iespējām pārbaudītas visas septiņas cīņas Normal, Heroic, Mythic un Raid Finder režīmā, abu dvīņu sakāves secība un kvesta nodošana Khadgaram. Nodošanas pārbaude sasniedza 125 akmeņus ar testa sākuma krājumu un īsto Mar’gok laupījumu. *Empire’s Fall* izturēja atkārtotu pārbaudi visās četrās grūtībās.
- Četri gala mēģinājumi beidzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa kvesta un iknedēļas laupījuma ieraksti izņemti no izolētās datubāzes. Atkārtots nolasījums atgrieza nulles, un MariaDB korekti apstājās. Reida cīņas un laupījuma loga attēlojums vēl jāpārbauda klientā.

## Izvietošana un tīrīšana

Kanoniskajā `worldserver.exe` apstiprināta piecu akmeņu ietilpības pārbaude un kopas patēriņš pēc akmeņu ievietošanas somā. Gala saite izmantoja `Spell.obj` un `SpellEffects.obj`. Būves SHA-256 ir `A384324858A89D86727CC4E5E9A6B92DF3BA453DF5919908474843CE86C55479`. Darba MySQL apstiprināja 125 akmeņu kvesta mērķi, 15 Highmaul laupījuma rindas un garantēto sešu akmeņu Mar’gok laupījumu.

Darba serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-highmaul-cluster-space/` saglabāts 131 diagnostikas fails ar pārbaudītām SHA-256 kontrolsummām. Izdzēsti 12 liekie būves un novecojušie atjaunošanas faili, atbrīvojot 566 425 283 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie saites ievades faili. Dzēsto failu manifesta SHA-256 ir `01000183F67F40BC04A8AE911718B6D48AD47E6C7CCB2DA7F05264BC78D6452E`.

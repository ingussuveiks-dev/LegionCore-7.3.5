# Hot Lava 13880

Core dod atkārtoti lietojamo Gift of the Earth `46352`. Sākotnējā servera pārbaudē klikšķis uz plaisas `195002` uzreiz ieskaitīja mērķi, pirms spēlētājs bija pabeidzis burvestību.

26972 katalogā priekšmets izmanto `65115`. Dzimtais astotā veida objekta efekts atver vienu mērķi pie izvēlētā punkta piecu jardu rādiusā. Burvestības zonas grupa `1423` satur Thunder Peak apgabalu `4690`. Abas klienta darbības tagad izmanto šo izpildi. Klikšķis izvēlas konkrēto plaisu. Lietošana no somas izvēlas galamērķim tuvāko plaisu. Pēc izvēles serveris atkārtoti pārbauda tieši šo objektu, tā fāzi, sasniedzamību, patieso priekšmetu un tā paša pieņemtā kvesta mēģinājumu. Pārtraucot burvestību, plaisa paliek gatava atkārtojumam.

No sākotnējām 37 plaisu vietām testā izmantoja astoņas katrai frakcijai. `Test-QuestObjectLootNative.ps1 -HotLava` izgāja cauri kvesta pieņemšanai, īstajai burvestībai no somas un ar klikšķi, pārtraukšanai, atkārtota klikšķa atteikumam un atlīdzībai. Core saņēma kvestu un no somas izņēma Gift of the Earth. Pārbaudes vidē kvesta tabulai pievienots trūkstošais robežieraksts, un pārvietošana tagad atjaunina spēlētāja zonas kešu. Klienta vizuālie efekti un pilna pārvietošanās līdz visām vietām vēl jāpārbauda.

Darba izpildfaila SHA256 ir `7C20769FEA3E1EBF1686E75AF569333EA840FA849E5716D1D9F2D5DDC8232955`. Saites karte apstiprina izmainīto `GameObject.obj`, `Spell.obj` un `SpellEffects.obj` iekļaušanu. Diagnostikas kopijas un pagaidu būvējumu dzēšanas saraksts glabājas `build-extractors/bin/Release/fixed/2026-11-30-hot-lava-fissures`.

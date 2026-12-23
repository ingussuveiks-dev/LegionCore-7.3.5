# Sharas’dal paņemšanas izcēlums

Pēc paņemšanas labojuma spēlētājs apstiprināja ainu un atgriešanās burbuli. Ekrānattēlā pirms paņemšanas Sharas’dal modelis gulēja uz grīdas un bija grūti pamanāms. Iepriekš pārskatītās 2016. gada fināla gaitas kadros pie paņemšanas scepteris ir vertikāls virs grīdas ar gaišu kontūru. Atsauce ir vēsturiskās izspēles kadru izlase, kas vēl neapstiprina precīzu 26972 augstumu vai izcēluma animāciju. [Legion fināla ieraksts](https://www.youtube.com/watch?v=wmKA8X7QX0U&t=915s)

Lokālā 26972 `doodad_Mace_1H_ArtifactAzshara_D_02` modeļa garenass ir +X. Darba spawns 134299 izmantoja vienības kvaternionu, un kodols pēc noklusējuma no datiem lietoja tikai horizontālo pagriezienu. Šim izvietojumam tagad nolasa pilnu kvaternionu, kas pagriež sceptera galvu uz augšu, un novieto modeli aptuveni 0,9 jardus virs sākotnējā enkura. Burvestības 209683 piezemēšanās joprojām ir sākotnējā augstumā. Bez lēciena nepieciešamības ainas palaidējs salīdzina vietu ar burvestības galamērķi.

Serveris nosūta klienta parasto klikšķināma kvesta objekta izcēlumu dzīvajam šamanim ar aktīvu kvestu un pareizo fāzi 1066 paņemšanas posmā. Paņemšanas kontrolieris to atļauj pēc objekta atslēgšanas un līdz ainas uzsākšanai. Ainas sākums un atcelšana atjauno dinamisko lauku, lai pēc atcelšanas spēlētājs atkal redzētu paņemšanas iespēju.

## 23. decembra izvietošana un pārbaudes

SQL pagaidu tabulās migrācija mainīja tieši vienu izvietojumu. Atkārtots izpildījums nemainīja nevienu rindu. Pārbaudīts vienības kvaternions, 806,63 augstums un 209683 piezemēšanās sākotnējā vietā 805,731 augstumā.

Pārbūvēti abi mainītie objekti ar aktuālo Release saites komandu. Pārbaudē salīdzinātas pārējās saites ievades un pašā izpildfailā pārbaudīts konkrētā DB izvietojuma rotācijas ceļš, izcēluma piesaiste objekta vērtību atjauninājumam un 209683 galamērķa nolasīšana pirms lēciena vai ainas izvēles. Darba `worldserver.exe` SHA-256 ir `27367C7BABA9C53D70C64E6BA8BCDCB2B342E1823F2B527B10E256D95D354C14`.

Darba serveris ielādēja migrāciju, sasniedza gatavību un izslēdzās ar kodu 0. Darba datubāzē migrācija ir `RELEASED` ar paredzēto SHA-1, un darba spawns, modelis, laupījuma saite, fāze un atsevišķais lēciena galamērķis atbilda pārbaudei. Gala pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai papildinājumu `DBErrors.log`.

Vecā pilnā paņemšanas ASan zonde nebija izpildāma ar aktuālo kodolu. Tās vēsturiskais priekšnosacījums atsaucas uz vecāku `Player.cpp` pārbaudes bāzi, un tās simulētajām laupījuma un burvestību saskarnēm trūkst jaunāko izmaiņu. Šīs zondes rezultāts paliek atvērts. Klientā vēl jāpārbauda faktiskā poza, dzirksts pēc atslēgšanas, klikšķa attālums, lēciens un aina.

Lokālajā arhīvā `build-extractors/bin/Release/fixed/2026-12-23-sharasdal-pickup-visibility/` saglabātas 109 pārbaudītas diagnostikas datnes. Noņemti 32 lieki izpildfaili, saišu kartes, simboli un citi ģenerēti pārbaudes faili, kopā 361 818 338 baiti. Pēc tīrīšanas sakrita visu 199 aizsargāto datņu kontrolsummas, tostarp gala saites ievadēm, darba bināriem, konfigurācijām un tieši pirms izvietošanas saglabātajai atkāpšanās kopijai. Diagnostikas manifesta SHA-256 ir `E54189DAA064B2C6EF74413C122C60BFCC90A93B4721024237D42D8D1081504D`, dzēšanas manifesta SHA-256 ir `DCF8D48DA4349496B3B04FB8DE719DEAEA2134C9610A43F88579C84EE153C7B7`.

## Papildu pārbaudes bez klienta

Mērķētā ASan zonde izpildīja aktuālos paņemšanas nosacījumus, dinamiskā lauka atjaunošanu un paņemšanas kontroliera darbības ar pārvaldītiem laupījuma, burvestību un kartes servisiem. Tā pārbaudīja neaktīvu kvestu, nepareizu fāzi, bloķētu vai citu objektu, bankā esošu ieroci bez somā saņemta eksemplāra, mājdzīvnieka notikumu, laupījuma robežu, lēcienu no objekta augstuma, ainas izvēli faktiskajā piezemēšanās vietā un atcelšanu ar atkārtojumu pēc neveiksmīgas burvestības.

Ar vietējiem 26972 datiem un Hotfix nolasījumu pārbaudīta burvestību un ainas secība, 128911/128934 priekšmetu pāris, ieskaites notikums, noslēguma saruna un atgriešanās burvestības efekti. Visi 25 vietējā VMAP paraugi pie lēciena galamērķa uzrādīja atbalstošu grīdu 805,731 augstumā. Kataloga zondes sasaistītas ar aktuālajā Release saites atbildē norādītajām bibliotēkām.

Atgriešanās zonde izmantoja visas 18 darba datubāzes 105819/210252 nosacījumu rindas. Tās 63 ASan gadījumi aptvēra abas frakcijas, nepabeigtu un pabeigtu kvestu ar īstu paņemšanas ieskaiti, aizliegto priekšlaicīgo bankas gadījumu, redzamības karoga nosūtīšanu un klikšķa nosacījumus. Pārbaudītas parastā klikšķa ceļa nosacījumu un redzamības darbības. Pašu kartes pāreju un ainas atskaņošanu šīs zondes neizpildīja. Vecā pilnā paņemšanas zonde paliek atvērta.

Gala pārbaudēs nebija jaunu servera brīdinājumu, kļūdu vai avāriju. Papildu pierādījumi un izņemto pagaidu datņu manifests glabājas `build-extractors/bin/Release/fixed/2026-12-23-quest-offline-checks/`.

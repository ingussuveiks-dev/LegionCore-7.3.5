# Our Last Hope (38669)

Maiev Shadowsong (92718) pieņem un atlīdzina kvesta otro *Our Last Hope* posmu. Tā sākotnējais personīgais statīvs 241553 atrodas Illidari Cellblock kartē 1468, izvietojumā 131121. Darba dati to izrāda ar fāzi 7000, kamēr kvests ir aktīvs un nepabeigts.

Vecā būve ierakstīja ieskaiti pirms priekšmeta ievietošanas somā. Kļūdainais ieraksts varēja slēpt statīvu, ja kvests jau bija atzīmēts kā pabeigts. Turklāt statīva atvēršana sāka personīgā laupījuma ierobežojumu jau pirms ieroču saņemšanas. Aizverot laupījuma logu, kopīgais personīgo lāžu ceļš mēģināja paņemt arī pārējos ieročus.

Veiksmīga paņemšana no īstā statīva tagad izmanto Legion 7.3.5 burvestības 193228 un 193780. Serveris tās sasaista ar atbilstošo roku arī tad, ja paņemšanas secību apgriež. Ieskaites 97574 un 98369 prasa, lai ieroči 128956 un 132243 būtu attiecīgajās ekipējuma vietās. Parastā uzvilkšana paliek pieejama, ja automātisko uzvilkšanu liedz inventāra stāvoklis. [Kvesta mērķi](https://www.wowhead.com/quest%3D38669/our-last-hope)

Atverot statīvu vēlreiz, tiek piedāvāti tikai aktīvā kvesta trūkstošie ieroči. Ja vecs pabeigts ieraksts norāda nesaņemtus ieročus, atlīdzības pārbaude atsauc trūkstošo ieroču ieskaites un atjauno nepabeigto stāvokli un sākotnējo fāzi. Somā esošu ieroci var uzvilkt un mēģināt nodot kvestu vēlreiz.

## Servera pārbaudes

- `Test-QuestObjectLootNative.ps1 -OurLastHope` pārbaudīja pieņemšanu pie Maiev, dzimto 7000 fāzi un 93 slēdzenes atvēršanu ar 6477, pilnas somas, statīva atkārtotu atvēršanu ar agrāk uzliktu ierobežojumu un vecu priekšlaicīgi pabeigtu ierakstu. Otra ieroča paņemšanas secību pārbaudīja abos virzienos ar Havoc nakts elfu un Vengeance asins elfu. Abās pārbaudēs saņemts tieši viens katra veida ierocis, abu roku ieskaites, atlīdzība un *Breaking Out* piedāvājums.
- Pārbaudīta nodošanas atlikšana, ja galvenās rokas ierocis ir somā, un nodošana pēc uzvilkšanas ar spēles inventāra komandu. Vecās Release bibliotēkas kontrolmēģinājums atkārtoja ieskaiti par nesaņemtu ieroci. Agrīnā pārbaude prasīja papildināt izolēto vidi ar dzimtajām fāžu rindām un ieroču prasmi. Turpmākie mēģinājumi atklāja, ka aizvēršana automātiski paņēma otru ieroci un ka otrās rokas burvestība tukšā ekipējumā to lika galvenajā rokā. Gala pārbaude noslēdzās ar tukšu stderr un bez jaunām servera kļūdām. Atkārtoti sekmīga arī *Breaking Out* pārbaude.
- Izolētajā datubāzē migrācija piemērota divreiz. Abās reizēs saglabājās četri nosacījumi. Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `4E6D02B1E59C9D40CF63A3A42CC85070DDB2E4FC`. `worldserver.exe` SHA-256 ir `89EC44A4E4139A7241524D48E0966615B89AD0BE8C6B0CA2EF5CDF42A6250948`. Gala saistē pārbaudīti `game:Player.obj`, `game:LootHandler.obj` un `game:SpellEffects.obj`.

Darba `worldserver` ar PID 11048 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām kļūdām vai avārijām. Izolētā MariaDB ar PID 7500 arī korekti noslēdzās ar kodu 0. Iepriekšējie jauktie darba žurnāli saglabāti.

Arhīvā `fixed/2026-12-05-our-last-hope/` saglabāti 363 diagnostikas faili. Arhīva manifesta SHA-256 ir `27896D79B97029ADF00C2FC8B47119C7283B42FEE662712CD4D6AF0625199AD6`. Izdzēsts 21 aizstāts būves fails ar 1 439 721 686 baitiem. Dzēšanas manifesta SHA-256 ir `770D0689C8ED221F96F00127BB6E0A09D26B3D8931D9077A38E9B89166109F83`. Jaunākā atkopšanas kopija ir `continuation/our-last-hope-rollback`.

Spēles klientā vēl jāpārbauda statīva izgaismojums, ieroču uzvilkšanas attēlojums un faktiskā atgriešanās pēc savienojuma pārtraukuma.

## Pamošanās aina

Sākotnējā Maiev 366418 tagad izsauc dzimto 191649, kad spēlētājs vēl nav sācis 38668 un var atrast šo aktieri savā fāzē. Agrākie savstarpēji izslēdzošie `spell_area` vārti bloķēja ainu. Vienkārša automātiskas buršanas atjaunošana patērēja 40422 pamošanās atzīmi pirms aktiera redzamības, tāpēc pārbaudes vidē saruna 492 netika publicēta. Redzamā aktiera izsaukums sasaista dzimto īslaicīgo auru, sarunu un pastāvīgo pamošanās atzīmi. Vēlāk dzimtā 193228 efekts 164 noņem 193284 pārklājumu pēc īstas galvenās rokas aprīkošanas. [Pirmā Maiev uzdevuma gaita](https://www.wowhead.com/quest%3D38668/our-last-hope) [Ievada apraksts](https://warcraft.blizzplanet.com/blog/comments/our-last-hope-havoc-demon-hunter-artifact-questline)

Abām rasēm pārbaudīts viens publicēts pamošanās stāsts, abas auras un 40422 atzīme. Pēc atkārtota laukuma un aktiera notikuma pamošanās neatkārtojās. Pilnas somas un otrās rokas paņemšana saglabāja pārklājumu, un īstā galvenās rokas burvestība to noņēma. Atkārtoti izieta nodošana pie Maiev un *Breaking Out* atbloķēšana. Atsevišķā *Breaking Out* kontrolē pārbaudīti abi cell bloka ceļi līdz sviras atlīdzībai. Klientā vēl jāpārbauda pamošanās attēlojums un sarunas atskaņošana.

Darba servera gala saistē apstiprināts `scripts:warden_prison.obj`. Darba MySQL reģistrēja migrāciju 21 kā `RELEASED` un pēc starta apstiprināja abas auru rindas un 40422 buršanas nosacījumu.

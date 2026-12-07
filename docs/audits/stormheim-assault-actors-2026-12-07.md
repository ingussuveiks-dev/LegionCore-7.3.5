# Stormheimas iebrukuma aktieri un mijiedarbības

Šis ir sākotnējo datu lasījums pirms labojuma. Abu kvestu izvietošana un servera pārbaudes aprakstītas [atjaunošanas auditā](stormheim-assault-repair-2026-12-07.md).

Darba pasaules datubāze nolasīta tikai lasāmā transakcijā. Kvesta mērķi salīdzināti ar 26972 burvestību un kartes failiem, vecajiem TrinityCore kvesta punktiem un iepriekš pārbaudītajiem pilnajiem 2017. gada ierakstiem. Posmu laiki saglabāti [90.–100. līmeņa audita Stormheimas sadaļā](level-90-100-quest-routes-2026-12-06.md#stormheimas-iebrukuma-pilno-ierakstu-pārbaude).

## Souls of the Vrykul 45390

Sākotnējais Lord Kormag kvesta punkts `(4235, 1360)` kartē 1220 atrodas Storm’s Reach apakšapgabalā 8168. Klienta zemes augstums punktā ir 167,61. Tā ir kvesta kartes norāde un aptuvena cīņas vieta. Saglabātie dati nedod paceltā bosa augstumu, abu Soul Focus izvietojumu vai lidojuma trajektoriju. Tuvumā jau ir novietota Wall of Fel 266098 pie `(4196.14, 1336.26, 160.992)`. Tās saite ar bosa vairogu nav apstiprināta.

Piecas `Destroying` burvestības 232677/232678/232680/232682/232683 jau ir piesaistītas katra Soul Harvester klikšķim. Tās izmanto DUMMY uz iekārtu un vietējo efektu 90 uz spēlētāju. Katra iekārta dod astoņus progresa punktus. Soul Focus `Breaking` 234177 ir atsevišķa darbība ar DUMMY uz objektu un efektu 134 par 116800. Tās mērķis ir divi klikšķi ar nulles svaru, un 232645 `Soul Beam` ir mērķēta DUMMY aura. Kormag nogalināšanas mērķim nav secības karoga, tāpēc pārbaudes kritērijs ir gan bosa nāve pie nepilnas joslas, gan joslas pabeigšana pirms cīņas. [2017. gada cīņas ieraksts](https://www.youtube.com/watch?v=sBDiKs_-21U&t=172s) · [2017. gada maršruta ieraksts](https://www.youtube.com/watch?v=YV16S91UeJI)

Paliek atvērta vairoga un abu fokusu sasaite, īstā nolaišanās un izvietojumi, kas vienā iebrukuma reizē ļauj savākt visu joslu. Darba datos Kormag veidnei nav Stormheimas izvietojuma, bet Overseer Valnithar 116848 saglabāta tikai klienta veidnes rinda.

## An Invasion of... Murlocs? 45439

Zemorath apgabala vecais kvesta poligons ietver Morheim apakšapgabalu 7862. Tajā saglabāts 114259 vispārīgs palīgaktieris pie `(2743.57, 329.806, 10.1168)` ar fāzi 20010. Pie `(2747, 334)` klienta zemes augstums ir 11,72. Tie ir pārbaudāmi orientieri. Palīgaktierim datos nav darba saites ar šo kvestu. Kvesta kartes iezīmei `(2889, 341)` augstums ir −2,68, un tā neapstiprina sauszemes vietu bosam vai katlam.

233047 izsauc 116991 ar īpašībām 3972 un uzliek DUMMY auru. Sarunas 4200, 4205 un 4207 izmanto 116984 un modeli 69326. Veidne 117532 ir vēl viens kataloga ieraksts ar nosaukumu Murgulis. 233125 izmanto 4205 sarunu, DUMMY efektu uz izsaukto aktieru kopu un 55621 ainu. Tās efektos nav tieša Zemorath izsaukuma. Tainted Cod 117003 un izsauktais 117020 lieto DUMMY 233080 ar tuvējā ieraksta mērķi. Tikai izvietotajam 117003 ir astoņu punktu svars. Centrālajam Fel Blood Cauldron 116972 ir astoņu punktu mērķis, bet 7.3.5 darba datos nav tā pilnās servera veidnes vai klikšķa rindas. 117007 un 117008 ir divi bezsvara katlu mērķi. Zemorath mērķa secības karogs prasa vispirms pilnu joslu. [2017. gada Morheim ieraksts](https://www.youtube.com/watch?v=BeWkpt5iAhU) · [2017. gada spēlētāju novērojumi](https://www.wowhead.com/quest%3D45439/an-invasion-of-murlocs)

Paliek atvērta katlu un zivju faktiskā mijiedarbība, Murgulis darbības saite ar Zemorath, kā arī pretinieku un objektu izvietojums Morheim un Bilgefin Shore.

## Rotācija un atlīdzība

Darba datos abiem kvestiem ir tipa 139 veidnes un rotācijas dalībai izmantojamie izteiksmju stāvokļi 12834 un 12836 kopā ar iebrukuma stāvokli 13005. Spēlētājam piešķiramo atlīdzību 233145 un 233142 vietējais efekts 90 dod vienu 121407 ieskaiti uzdevumam 45839. Rotācijas ierakstu darba datos joprojām nav. Abi uzdevumi paliek atvērti, kamēr ir pārbaudāms pilns ceļš no ieiešanas apgabalā līdz reālajai bosa nāvei un atlīdzībai.

Lasījuma pārbaudē izskatīja 26972 augstuma režģus, mērķu tipus, svarus, sarunu aktierus un burvestību efektus. Pēc pārbaudes neparādījās jauni servera brīdinājumi, kļūdas vai avāriju ziņojumi. Spēles klients netika lietots.

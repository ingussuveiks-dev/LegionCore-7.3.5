# Supply Recovery Talador

Horde kvests 34860 lieto Iron Horde Shipment 80323 fāzē 4233. Alliance kvests 34977 lieto 80957 fāzē 4232. Darba MySQL abām frakcijām ir septiņi sākotnējie izvietojumi ar atsevišķiem GUID un kopīgu klikšķa burvestību 186635. Legion 7.3.5.26972 datos šī burvestība likvidē kravas aktieri, un serveris piešķir mērķa ieskaiti no tā nāves. [Horde kvests](https://www.wowhead.com/quest%3D34860/supply-recovery) · [Alliance kvests](https://www.wowhead.com/quest%3D34977/supply-recovery)

Ar sākotnējiem datiem abu kvestu dalībnieki varēja patērēt kravu ar `CMSG_SPELL_CLICK` no 35 jardiem. Klikšķis bez kvesta testā kravu nepatērēja. Migrācija `2026_12_10_24_talador_supply_recovery.sql` esošo klikšķi ierobežo līdz pieciem jardiem un attiecīgās frakcijas dzīvajam spēlētājam ar aktīvu, nepabeigtu kvestu. Saglabātas abas sākotnējās klikšķa rindas, fāzes, izvietojumi un nāves ieskaites ceļš.

Ar labojumu izolētajā servera zondē abās versijās tika noraidīts tāls klikšķis un klikšķis bez kvesta. Derīgs tuvuma klikšķis piešķīra vienu ieskaiti. Atkārtots klikšķis uz patērētās kravas to nepalielināja. Horde pēc 34840 un Alliance pēc 34976 pārbaudīti visi seši atsevišķie izvietojumi, nodošana pie Morketh Bladehowl vai Miall un viena 50 Garrison Resources atlīdzība.

Darba MySQL migrācija nolasīta kā `RELEASED` ar astoņiem nosacījumiem. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, datubāzes kļūdām vai brīdinājumiem.

Klientā vēl jāpārbauda mijiedarbības rādītājs un kravas vizuālā reakcija. Vēsturiskajos aprakstos minēta signālraķete un kravas paņemšana no gaisa. Šīs animācijas pašreizējais darba klikšķis nepierāda. [Talador stāsta apraksts](https://warcraft.wiki.gg/wiki/Supply_Recovery)

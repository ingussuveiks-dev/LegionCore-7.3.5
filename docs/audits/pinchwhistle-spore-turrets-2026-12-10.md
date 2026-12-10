# Spore-be-Gone Pinchwhistle Gearworks

*Spore-be-Gone* 35079 izmanto divpadsmit izvietotus Spore-be-Gone Turret 81135. Klikšķa burvestība 165401 izsauc darba SmartAI ieskaiti, iedarbina sākotnējo paslēpšanas aizkavi un atzīmē aktivizēto ierīci kā neizvēlamu. Ar sākotnējiem datiem abām frakcijām klikšķis bez kvesta tik un tā patērēja ierīci. Atkārtots klikšķis pirms paslēpšanas palielināja ieskaiti vēlreiz. [Kvesta mērķis](https://www.wowhead.com/quest%3D35079/spore-be-gone)

`2026_12_10_25_pinchwhistle_spore_turrets.sql` atļauj 165401 lietošanu dzīvajam spēlētājam piecos jardos ar aktīvu, nepabeigtu kvestu. Ieskaites notikums katrai ierīces aktivizēšanai izpildās vienreiz un pēc tam izsauc abas esošās ierīces darbības. Saglabāta burvestība, visu ierīču izvietojumi, paslēpšanas aizkave un sākotnējā atiestatīšana.

Ar labojumu izolētajā servera zondē abām frakcijām apmeklētāja un tālais klikšķis atstāja ierīci neaktivizētu. Tuvumā esošs dalībnieks saņēma vienu ieskaiti, un atkārtota nospiešana uz tās pašas ierīces to nepalielināja. Pārbaudīta sākotnējā paslēpšana un katras frakcijas ceļš no Engineer Gazwitz piedāvājuma caur sešiem dažādiem izvietojumiem līdz viņa atlīdzībai.

Darba MySQL migrācija nolasīta kā `RELEASED` ar četriem klikšķa nosacījumiem, trim saistītajām darbībām un esošo atiestatīšanu. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, datubāzes kļūdām vai brīdinājumiem.

Spēles klientā vēl jāapstiprina vizuālais aktivizēšanas efekts un ierīces atjaunošanās redzamība.

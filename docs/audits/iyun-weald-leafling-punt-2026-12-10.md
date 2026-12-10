# Iyun Weald Gorgrond

*Iyun Weald* 36571 ir automātisks bonusa uzdevums. Darba MySQL ietver 62 Thorny Leafling 85809 izvietojumus. Legion 7.3.5.26972 datos sākotnējais klikšķis ir *Punt Podling* 171389. SmartAI piešķir mērķa 85815 ieskaiti pēc burvestības trāpījuma. [Kvesta mērķi un mijiedarbība](https://www.wowhead.com/quest%3D36571/iyun-weald)

Kontrolpārbaudē ar sākotnējiem datiem nepietiekama līmeņa apmeklētājs bez uzdevuma varēja patērēt Leafling. Abu frakciju dalībnieki varēja saņemt papildu ieskaiti, vēlreiz klikšķinot uz tā paša radījuma pirms tā paslēpšanas.

`2026_12_10_26_iyun_weald_leafling_punt.sql` atļauj klikšķi dzīvajam spēlētājam piecos jardos ar aktīvu, nepabeigtu uzdevumu. Sākotnējais trāpījuma notikums vienreiz izpilda ieskaiti un pēc tās izsauc esošās dinamiskā karoga un paslēpšanas darbības. Esošā burvestība, ieskaites mērķis, izvietojumi, aizkave un parastais ieskaites saņēmēja mehānisms saglabāti.

Ar labojumu izolētajā servera zondē apmeklētāja klikšķis atstāja radījumu pieejamu. Dalībnieks saņēma vienu ieskaiti arī tad, kad cits spēlētājs stāvēja tuvāk. Atkārtots klikšķis uz tā paša radījuma vairs nepieskaitīja mērķi. Abas frakcijas, ieejot sākotnējā apgabalā, pabeidza 12 Thorny Stabber, 20 Leafling un sešas Weald Stinger ieskaites un vienreiz saņēma 61 zelta atlīdzību. Iziešana un atgriešanās atlīdzību neatkārtoja.

Darba MySQL migrācija nolasīta kā `RELEASED`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, datubāzes kļūdām vai brīdinājumiem. Klientā vēl jāapstiprina klikšķa rādītājs, aizlidošanas animācija un atjaunošanās redzamība.

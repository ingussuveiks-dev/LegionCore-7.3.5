# Lord Brinebeard ķēdes

Scenārijā 1012, kartē 1545, Lord Brinebeard izvietojumam 360405 bija pasīvais cīņas ievads, bet neviena burvestība nepiesaistīja viņu ķēžu enkuriem. Abi oriģinālie 54638 enkura aktieri 360447 un 360450 atrodas pie āķu objektiem 246475 ar 26972 modeli `7vr_vrykul_hook.m2`.

26972 burvestības 201792 un 201793 ir beztermiņa kosmētiskas auras. Vizuālās secības 52607 un 52608 atšķiras ar piesaistes punktu 22 un 21. Abas izmanto komplektu 63412, procedūru 9222, ķēdi 3874 un tekstūru `beam_chainiron_v2.blp`. Tagad katrs īstais enkurs uzliek savu auru īstajam Brinebeard. Ievada otrajā fāzē, kad DeGauza jau ir pie milža, auras tiek noņemtas pirms uzbrukuma animācijas. Agrākais pasīvais ievads, pāreja uz spēlētāja cīņu, sliekšņi un 48531 ieskaite turpina izmantot savus agrākos nosacījumus.

Pārskatīti klusināti kadri no 5:06 līdz 5:38. Ap 5:18 Eliza pavēl atbrīvot milzi, ap 5:23 DeGauza atbild, un ķēdes vēl ir redzamas. Ap 5:28 DeGauza runā pie milža, ap 5:33 milzis tuvojas spēlētājam, un ap 5:38 jau notiek cīņa. Precīzais burvestības noņemšanas kadrs un skaņa nav apstiprināti. Enkuru kreisās un labās puses sasaiste vēl jāpārbauda klientā. [Lietotāja video](https://www.youtube.com/watch?v=147d9Uv84xc&t=306s)

Abi skartie Release objekti pārkompilēti bez jaunām kompilatora ziņām. Gala saites kartē ir atjaunotais `Dreadblades.obj`; darba EXE un kartes SHA-256 sakrīt ar sagatavoto būvi. Aktīvās klienta izspēles laikā atsevišķa automātiska zonde un atsevišķa servera palaišana netika veikta. Ķēžu izskats, noņemšanas brīdis un atkārtota ieiešana vēl jāpārbauda klientā.

DeGauza ievada izsaukumiem `Talk(0)` un `Talk(1)` darba datos trūka teksta rindu. Nākamajā palaišanā ielādējas 104514 atbilde Elizai un pēc tās 104516 pārrautā replika. Izmantoti atbilstošie `broadcast_text` kustību un skaņu ID. Esošā 3. grupa saglabāta. Faktiskā skaņa un frāzes pārtraukums jāpārbauda klientā.

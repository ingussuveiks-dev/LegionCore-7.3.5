# Moonclaw Vale 39393

## Druīdu atbrīvošana un totēmu iznīcināšana

Moonclaw Vale izvietotie druīdi 95617 un totēmi 97800 ar vecajiem 18. tipa nosacījumiem pieņēma tikai *Dark Corruption* 41995. Tāpēc bonusa kvesta žurnālā varēja sakrāt 100 punktus kaujā, bet abi izvēles mērķi palika bloķēti. Migrācija `2026_12_10_01` pievieno abām mijiedarbībām atsevišķu aktīvā 39393 nosacījumu. Paliek spēkā esošie izvietojumi, druīda 189457 un totēma 192952 darbības, to ieskaites 95747 un 97799 un pasaules kvesta nosacījumi. [Legion ceļvedis](https://www.wow-pro.com/valsharah-neutral/)

## Pārbaudes līdz atlīdzībai

Abām frakcijām vecie dati atkārtoja atteikumu abām darbībām, kad žurnālā bija tikai 39393. Ar migrāciju īstā mijiedarbības pakete un tās tūlītējs atkārtojums ieskaitīja pa vienai reizei katru no astoņiem druīdiem un astoņiem totēmiem. Pārbaudīti *Archdruid of the Vale* 38382 priekšnoteikums, nepieņemta kvesta atteikums un attālinātas druīda paketes atteikums. Pēc 20 Darkfiend Zealot kaujas ieskaitēm abi tēli sasniedza 100 punktus un saņēma 200 Order Resources vienu reizi. Horde izmantoja mājdzīvnieka nāvējošo sitienu. Pārbaudīti arī abi *Dark Corruption* kopīgie mērķi, kad žurnālā bija tikai 41995. Pasaules kvesta rotācija un tā atlīdzība paliek ārpus šīs pārbaudes. [Servera zonde](../../tools/tests/NativeMoonclawVale.cpp)

Migrācija divreiz izpildīta izolētajā nosacījumu tabulā. Izmeklēšanā labots zondes pašas nosacījumu tabulas nosaukuma konflikts un ielādēti Zealot laupījuma dati. Pēc šo zondes kļūdu novēršanas abi salīdzinājuma varianti pabeidzās bez jauniem brīdinājumiem, kļūdām vai avārijām. Abi darba serveri pēc migrācijas ielādes sasniedza gatavību un noslēdzās ar kodu 0 bez jaunas diagnostikas. Klientā vēl jāapstiprina klikšķa indikators, druīdu animācija, totēmu efekts un objektu parastā atjaunošanās.

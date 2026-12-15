# Captain Russo redzamība pēc kuģa apmācības

Lietotāja Horde šamanis sasniedza Bladefist Bay, un lietotājs apstiprināja, ka pie piestātnes nav Captain Russo. Tēlam bija aktīvs *The Battle for Broken Shore* (40518) ar abiem mērķiem 0/1. *The Legion Returns* (43926) bija noņemts pieteikšanās laikā, kā paredz kuģa apmācības ceļš. Broken Shore atlīdzība netika izsniegta.

Captain Russo 113118, izvietojums 350370, ostā izmanto fāzes 7554 un 7553 no Durotar definīcijas 2. Iepriekšējai nosacījumu grupai vajadzīgs esošs 43926 ieraksts. Tāpēc tā paslēpj kapteini, ja spēlētājs pēc kuģa apmācības jau saņēmis 40518 un atgriezies ostā pirms iekāpšanas. Kvesta kartes punkts jau ved uz kapteini.

Migrācija pievieno otru grupu tai pašai fāzes definīcijai. Tā darbojas Horde tēlam ar nepabeigtu 40518 pašā Bladefist Bay apgabalā 374. Parastā sagatavošanās grupa paliek spēkā. Saruna 20306 un scenārija pāreja saglabā savu esošo darbību. Kvesta mērķi un atlīdzība paliek dzimtās scenārija gaitas pārziņā.

Pārbaudīti izvietojuma un kartes punkta darba dati, fāzes nosacījumi, apgabala maiņas pārrēķins un servera žurnāla 43926 ieraksts. Saskaņā ar aktīvās izspēles kārtību atsevišķa automātiska zonde un pārbaudes serveris netika palaisti. Klientā vēl jāpārbauda kapteiņa redzamība un iekāpšanas izvēlne pēc datu ielādes.

Pēc worldserver apstāšanās migrācija uzlikta darba datubāzē. Lasīšanas pārbaude apstiprināja visas trīs sākotnējās un visas trīs jaunās fāzes nosacījumu rindas. Pirms lietotāja palaišanas `Crashes` bija tukša, `DBErrors.log` saglabāja 15 517 baitus, un `Server.log` bija 101 565 696 baiti.

Lietotāja palaistais worldserver ielādēja migrāciju ar SHA-1 `A8FDFF3A7A7618AC43923F4C13EAC01AE318EDC8` un sasniedza gatavību pēc 31 sekundes. Lietotāja Horde šamanis atgriezās no Bladefist Bay, klientā parādījās uz Horde scenārija kuģa un sāka *The Broken Shore* 1. posmu. Servera žurnāls pēc tam apstiprināja tā paša tēla izkāpšanu salas krastā. Līdz šim kontrolpunktam nebija jaunu servera kļūdu, brīdinājumu vai avāriju, un `DBErrors.log` saglabāja 15 517 baitus. Šī pārbaude aptver atsākšanu caur kapteini. Jauna tēla pāreja tieši no apmācības putna un visas salas izspēle vēl jāpārbauda atsevišķi.

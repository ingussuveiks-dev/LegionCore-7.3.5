# KTC Oil Platform sprādziens

*Good-bye, Sweet Oil* (25207) poga 205061/101806 jau ieskaitīja mērķi 39393, izmantojot 73892 un 73900. Sākotnējā servera pārbaudē pēc ieskaites nesekoja sprādziena kontrolieris 39383 vai spēlētājam piesaistīta uguns redzamība.

Labojums pēc īsta pogas klikšķa sagaida esošās burvestības ieskaiti. Tad tas izsauc spēlētājam piederošu 39383 ar 73888 izsaukuma datiem un sāk platformas efektus. 73900 nodrošina sākotnējo spēlētāja un tiesīgo grupas biedru ieskaiti. Kontrolieris dzīvo 10 sekundes, kā paredz 26972 izsaukuma dati. Oriģinālie uguns objekti 202614 kļūst redzami spēlētājam ar 73893 uz laiku līdz 30 sekundēm, kamēr viņa kvests ir pabeigts un gaida nodošanu. Darba fāzes un dekoratīvā poga 205065 saglabā savu uzvedību.

Izmantoti 26972 sprādzienu burvestību 73904, 73890 un 73891 vizuālie ieraksti un kameras efekts 73905. Sprādzienu vietām izmantoti uz platformas jau izvietotie uguns objekti. Īsie intervāli starp sprādzieniem atvasināti no 2017. gada ierakstā novērotās secības. Precīzs oriģinālo efektu grafiks paliek nenoskaidrots. [2017. gada Legion izspēle](https://www.youtube.com/watch?v=BaGOwDjkSuc)

## Servera pārbaudes

- Sākotnējā konfigurācijā atveidota īstā pogas ieskaite ar nulli kontrolieru. Pēc labojuma pārbaudē pirms kvesta pieņemšanas un pēc atmešanas uguns neparādījās. Pēc atkārtotas pieņemšanas īstais klikšķis piešķīra vienu ieskaiti un vienu kontrolieri. Kontroliera un uguns redzamība bija piesaistīta klikšķinātājam. Cits tēls tajā pašā fāzē tos neredzēja.
- Pārbaudīts, ka atkārtots klikšķis neko nedublē, kontrolieris izdziest pēc sākotnējā 10 sekunžu termiņa, redzamības aurai ir 30 sekunžu robeža un nodošana pie Greely paslēpj uguni. Atkārtoti izpildīts ceļš no astoņām haizivīm, abām atlīdzībām un četriem vārstiem līdz Footbomb Uniform braucienam un kvestu nodošanai pie Sassy.
- Gatavajā būvē pārbaudītas pogas un uguns skriptu saites, privātā vizuālo efektu nosūtīšana, kā arī saglabātie Mine Cart, Blastshadow lādes un Escape Velocity ceļi.
- Darba serveris ielādēja migrāciju 58 ar statusu `RELEASED` un SHA1 `388FAEC27DA927EBCD012C3D0DA9B04882CEC7E5`. Datu nolasījums apstiprināja abas skriptu saites un dekoratīvās pogas ierakstu. Serveris sasniedza gatavību un korekti beidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda sprādzienu renderēšana, kamera, skaņa, liesmu parādīšanās un izdzišana. Servera tests apstiprina efektu objektus, redzamības noteikumus un kvestu progresu.

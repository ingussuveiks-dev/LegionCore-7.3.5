# Qiana Moonshadow

Laukā Qiana 79446 piedāvā sarunas darbību, kamēr dzīvam spēlētājam piecos jardos vēl jāizpilda *Qiana Moonshadow* 34646. Lunarfall Qiana 81948 saglabā kvesta nodošanu. No viņas noņemta liekā sarunas darbība, ko kopīgais burvestības 155071 skripts izpilda tikai lauka Qiana. Pārējie tās pašas burvestības lietotāji saglabā savas darbības. [Qiana Moonshadow](https://www.wowhead.com/quest=34646/qiana-moonshadow)

## Servera pārbaudes

Ar iepriekšējiem datiem abas Qiana turpināja rādīt klikšķa darbību pēc uzdevuma ieskaites. Atkārtotā pārbaude ar migrāciju izgāja no Maraad piedāvājuma pēc *Build Your Barracks* līdz sākotnējam lauka aktierim, faktiskai sarunas paketei, savākšanas mērķa ieskaitei un atlīdzības paketei pie Qiana Lunarfall. Serveris piešķīra sekotāju 34 vienreiz un ļāva pieņemt *Delegating on Draenor* pie Lieutenant Thorn. Atsevišķā sākotnējā mēģinājumā testa ielādē trūka parastā kvesta ielādētāja sarunas karogu. Tos atjaunoja atbilstoši `QuestData.cpp`, un gan iepriekšējo datu salīdzinājums, gan labotā pārbaude atkārtojās sekmīgi.

Ar darba bibliotēkām izpildīts `Test-QuestObjectLootNative.ps1 -QianaRecruitment`. Klikšķa ikonas attēlojums un faktiskā izspēle spēles klientā vēl jāpārbauda.

## Izvietošana un diagnostika

Migrācija `2026_12_09_09_qiana_recruitment.sql` divreiz izpildīta izolētajā datubāzē. Darba MySQL reģistrēja stāvokli `RELEASED` un SHA-1 `85D385850C9DFF11A9223C651B633A11E53AF07B`. Darba `worldserver.exe` SHA-256 ir `F5C2E53B51602E603373F6D70B68E16C89BD6CF5ED7083B20BD71E36AD0E0178`. Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Avāriju mape tukša. Jaunu servera brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu nebija.

`fixed/2026-12-09-qiana-recruitment/` saglabāti 78 diagnostikas faili. Arhīva manifesta SHA-256 ir `8C7DCEF1A41C7BE57053CF032EDE83CC72BDD2B98BE8CC98F71C951829E08782`. Noņemti 12 pagaidu būves faili ar 524 099 147 baitiem. Dzēšanas manifesta SHA-256 ir `BFFD21CDBED4362AE9215CC323B809EF5AAFB7D4B7A7AF92BBF96DE3185640CA`.

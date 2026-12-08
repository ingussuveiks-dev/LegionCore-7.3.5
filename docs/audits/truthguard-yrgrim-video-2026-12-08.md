# Yrgrim un Runeshaper Griselda

Lietotājs tika līdz Truthguard piedāvājumam bez pamanāmas Runeshaper Griselda iesaistes. Uzņemtajā 8:28 video pārskatīju cīņas posmu, sākot ap 6:07. Kadros redzama Yrgrim saruna, Penta-Strike un Bladestorm, Griselda iesaldē Yrgrim un izmanto Frostbolt un Razor Ice, pēc tam iesaldē pati sevi un Yrgrim turpina cīņu. Yrgrim padodas, kamēr Griselda vēl ir ledū. Video parāda vienu parastu cīņu un neatbild, vai tā laika klients garantēja ledus posmu pēc ļoti liela pirmā sitiena. [Spēlētāja norādītais video](https://www.youtube.com/watch?v=y2_QRpKitO4&t=367s)

Darba kods izsauc Griselda ar NPC 106172. Cīņas sākumā viņa saņem komandu, kas ieplāno iesaistīšanos pēc 13 sekundēm. Pēc pārvietošanās viņa sāk mainīt 211011 ledus aizsardzības mērķi starp Yrgrim un sevi, kā arī lieto 209851, 211067 un 209846. Yrgrim padošanās apstrāde darbojas uzreiz, kad tiek sasniegts tās dzīvības nosacījums. Padošanās un ieroča atvēršanas ceļš neprasa, lai būtu notikusi Griselda iesaistīšanās. Tādēļ ātra uzvara var izlaist redzamo ledus fāzi. Esošā scenārija ieskaite ir par Yrgrim sakaušanu.

## Saglabātās izpildfaila pārbaudes

Pārbaudes pielāgotas kompilatora atkārtotās būves vadības plūsmai. Tās joprojām pārbauda abus kaujas bojājumu apstrādātāja izsaukumus, objekta sākotnējo izmantošanas ceļu un abus precīzos ieroča slotus. Šīs pārbaudes kopā ar 210133 izsaukuma pārbaudi izdevās izpildfailam ar SHA-256 `4FE45E3B9972D0EF4F118CC933AFF0B68DA499F89DC370D3B3E09F70D2F4345C`. Plašākā ceļošanas izpildfaila pārbaude apstājās, jo tās SmartAI slotu pārbaudītājs nesaņem sagaidīto simbolu risinātāju. Kļūdas izvade saglabāta `truthguard-followup/retained-travel-native-flags/check-output.log` vietējā darba mapē. Hipogrifa lidojuma pārbaude paliek atvērta.

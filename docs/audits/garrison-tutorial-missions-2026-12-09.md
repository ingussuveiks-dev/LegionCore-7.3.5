# Pirmās garnizona misijas

Sekotāja ieraksts 34 apzīmē Olin Umberhide Horde spēlētājam un Qiana Moonshadow Alliance spēlētājam. Darba datos tam bija piesaistīta tikai Lunarfall ievadmisija 66. Frostwall tagad piedāvā *Gronnlings Abound* 2, bet Lunarfall piedāvā *Killing the Corrupted* 66. Abi turpinājumi 3 un 65 saglabāti. Izvēli nosaka 7.3.5 misijas frakcijas ieraksts. Tādu pašu atšķirību pārbaudījām arī sekotāja ierakstam 153 ar misijām 87 un 86. [Mission Probable](https://www.wowhead.com/quest=34775/mission-probable) · [Gronnlings Abound](https://www.wowhead.com/mission=2/gronnlings-abound) · [Delegating on Draenor](https://www.wowhead.com/quest=34692/delegating-on-draenor)

*Mission Probable* 34775 un *Delegating on Draenor* 34692 ieskaiti saņem pēc savas ievadmisijas faktiskas sākšanas. Der arī cits piemērots, jau savervēts sekotājs. Īpašniekam ar aktīvu kvestu un savervētu pirmo sekotāju komandgalds atjauno tieši iztrūkstošo ievadmisiju. Ja spēlētājs attiecīgo misiju jau sācis, komandgalds izmanto faktisko saglabāto sākuma laiku un stāvokli, lai ieskaitītu tikai šo kvestu.

## Servera pārbaudes

Ar iepriekšējo bibliotēku atkārtoti novērots, ka Olin saņem 66 un viņam trūkst 2. Qiana sākuma misijas atlīdzība izdevās. Ar labojumu servera pārbaudē katrai frakcijai izpildīti trīs ceļi līdz atlīdzībai. Ietverta pirmā savervēšana un parasts sākums, iztrūkstošā piedāvājuma atgūšana pie komandgalda un īstas misijas sākšana pirms kvesta pieņemšanas. Otras frakcijas misijas sākums neieskaitīja kvestu. Atkārtots komandgalda atvērums nemainīja misijas eksemplāru, un atkārtota sākšanas pakete nepievienoja sekotāju vēlreiz. Komandgalda attēlojums un faktiskā spēle klientā vēl jāpārbauda. Senāk saņemta un no aktīvajām misijām dzēsta misija vairs nesatur servera sākuma pierādījumu, tāpēc pārbaude attiecas uz saglabātām misijām un atgūstamiem piedāvājumiem.

Pirmais vecās bibliotēkas salīdzinājums beidzās ar `c0000005`, jo testā jaunā `GarrisonMgr` galvene bija sajaukta ar vecās bibliotēkas atšķirīgo datu izkārtojumu. Labojums izmanto esošo datu izkārtojumu. Atkārtotais salīdzinājums izpildījās ar iepriekšējo bibliotēku un apstiprināja nepareizo Horde piedāvājumu. Kvesta ieskaites pārbaude sagaida abas servera atliktās darbības.

## Izvietošana un diagnostika

Migrācija `2026_12_09_08_garrison_tutorial_missions.sql` divreiz izpildīta izolētajā datubāzē. Darba MySQL reģistrēja stāvokli `RELEASED` un SHA-1 `397B20B0BFEEA0E7E94C1AC0BEA36DC8C839F635`. Darba `worldserver.exe` SHA-256 ir `F5C2E53B51602E603373F6D70B68E16C89BD6CF5ED7083B20BD71E36AD0E0178`. Izpildfailā sasaistīta jaunā `game.lib` un esošā `scripts.lib`. Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Avāriju mape tukša. Jaunu servera brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu nebija.

`Test-QuestObjectLootNative.ps1` ar `-GarrisonTutorialMissions`, `-FrostwallOlin` un `-BarracksConstruction` atkārtoti izpildīts ar izvietotajām bibliotēkām. `fixed/2026-12-09-garrison-tutorial-missions/` saglabāti 162 diagnostikas faili. Arhīva manifesta SHA-256 ir `E5604618109088BB9387B41FE6BAF2444A1F5965130CF7375CF4227AB1660854`. Noņemti 37 pagaidu būves faili ar 2 215 511 492 baitiem. Dzēšanas manifesta SHA-256 ir `D412778FBC604763BD804288BA2BEC97E93FE704CFE14FC7304E9BF3581E1A0C`. Saglabāta iepriekšējās darba būves atkopšanas kopija.

Izolētā MariaDB korekti izslēdzās ar kodu 0 ap 03.53. Astoņi pārtraukto savienojumu brīdinājumi ap 03.22.52 atbilst iepriekš aprakstītajam testa avārijas mēģinājumam. Pēc atkārtošanas ar saskaņotām bibliotēkām jaunu šādu brīdinājumu nebija. Oriģinālie žurnāli saglabāti apakšmapē `fixture-lifetime-0300` ar manifesta SHA-256 `272917E14D1B4C56C1471E53D9ABB8869E07DCC4154E9998222E9EEDA0F55A23`.

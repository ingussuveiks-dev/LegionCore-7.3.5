# Winds of Change

Frostfire Ridge fāzes 3311 divi alternatīvie nolieguma nosacījumi ļāva redzēt Olin būri bez aktīva kvesta 34462. Tagad būris ir redzams, kamēr glābšana vēl jāizpilda. Esošais sēdvietas ieraksts ievieto ieslodzīto 80577 būrī 80578. Tuvumā esošs dzīvs spēlētājs ar aktīvu kvestu atbrīvo viņu ar sākotnējo burvestību 162720. Burvestība dod vienu 80577 ieskaiti un izsauc atbrīvoto Olin 80582 ar viņa sākotnējo animāciju un tekstu. Pēc atkārtotas pieņemšanas ieslodzītā redzamību atjauno kvesta fāze. Atlīdzība pie Warmaster Zog izmanto sākotnējo burvestību 160951 un pievieno sekotāju 34. [Wowhead kvesta gaita](https://www.wowhead.com/quest=34462/winds-of-change)

## Servera pārbaudes

Ar iepriekšējiem fāzes datiem serverī atkārtoti novērota būra redzamība pirms kvesta. Ar labojumu pārbaudīta sēdvieta, *We Need An Army* pieņemšana pie Gazlowe un nodošana pie Zog, *Winds of Change* pieņemšana Frostwall, būra fāze alā, attāla klikšķa atteikums, viena glābšanas ieskaite un viena personīgā atbrīvotā aktiera parādīšanās. Atkārtots klikšķis ieskaiti neatkārtoja. Pēc atteikšanās un atkārtotas pieņemšanas tas pats spēlētājs redzēja ieslodzīto un pabeidza glābšanu. Sākotnējā atlīdzība deva tieši Olin sekotāja ierakstu un atvēra *Mission Probable*. Tās komandgalda uzdevumu pārbauda atsevišķi. Klienta ainas, ceļš no garnizona līdz alai un pārejas vizuālais brīdis vēl jāapstiprina izspēlē.

Pirmajā pārbaudē reģistrēta visa Frostfire Ridge skriptu grupa, kuras nesaistīto kvestu labojumi izolētajā momentuzņēmumā nebija ielādēti. Fokusa pārbaudē reģistrēts pats Olin skripts. Sēdvietas apstiprinājums sagaida ieslodzītā servera notikumu. Galvenā secība izmanto Zog faktisko garnizona aktieri, un spēlētāja pāreju starp īstajām kartēm testā veic karšu API. Pārbaudē lietots faktiskais atbrīvotais aktieris arī pēc ieplānotas pazušanas, kamēr viņš vēl ir redzams.

## Izvietošana un diagnostika

Migrācija `2026_12_09_07_winds_of_change.sql` divreiz izpildīta izolētajā datubāzē. Darba MySQL reģistrēja stāvokli `RELEASED` un SHA-1 `FE91BF061D3E69FFEA9E785740BFA7E77962F597`. Darba `worldserver.exe` SHA-256 ir `7AA75904591DD8C9A8ED6987E57DB4BE57BEFA447CFE90932FC422A3ECEB4AAB`. Sasaistes karte apstiprināja `npc_q34462AI::IsSummonedBy` no nomainītā `zone_frostfire_ridge.obj`. Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Avāriju mape tukša. Jaunu servera brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu pārbaudē nebija.

`Test-QuestObjectLootNative.ps1 -FrostwallOlin` atkārtoti izpildīts ar darba būves bibliotēkām. `fixed/2026-12-09-winds-of-change/` saglabāti 202 diagnostikas faili. Arhīva manifesta SHA-256 ir `63AB758A6CEAD02A4A333ADF37008A0F0A4729758D96BE580B8BB34699C69D78`. Izņemti 24 pagaidu būves faili ar 1 797 157 424 baitiem. Dzēšanas manifesta SHA-256 ir `2465C09806367BCE6F38415A0BA2DF5ECC89F9E50FE548D0C12211844C003CD6`. Saglabāta iepriekšējās darba būves atkopšanas kopija un esošais jauktais kļūdu žurnāls.

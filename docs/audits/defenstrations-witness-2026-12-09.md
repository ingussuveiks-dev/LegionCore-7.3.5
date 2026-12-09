# Defenstrations

*Defenstrations* 34781 sākas un beidzas pie *Defense Pylon Central Control Console*. Astoņi Shadowmoon iebrucēji dod ieskaiti aizsardzības fāzē 5086. Pēc atlīdzības pie izejas sākas aina ar Hataaru, Naielle un *Enraged Fungal Giant*. Pēc aizsardzības Maraad piedāvā *The Exarch Council*. [Kvesta mērķi un pults](https://www.wowhead.com/quest%3D34781/defenstrations) · [Noslēguma ainas apraksts](https://warcraft.wiki.gg/wiki/Defenstrations)

Vecajā būvē spēlētājs, kas jau bija sācis *The Exarch Council*, varēja iedarbināt cita spēlētāja pēc atlīdzības izveidoto kopīgo ainu un izmantot tās vienīgo iedarbināšanu. Labojums sāk ainu katram spēlētājam atsevišķi pie sākotnējā trigera punkta. Tas izmanto nopelnīto atlīdzību, pārbauda fāzi 5088, attālumu un redzamību. Izsaukšanas burvestības 165611, 165619 un 165612 saglabā savu aktieru identitāti un izvietojumu. Sākotnējais kustības un dialogu skripts paliek spēkā. Pāriešana uz nākamo kvestu nekavējas, ja aina jau ir izlaista.

## Servera pārbaudes

`Test-QuestObjectLootNative.ps1 -Defenstrations` ar darba bibliotēkām pārbaudīja pieņemšanu pie pults, astoņu sākotnējo pretinieku ieskaiti no spēlētāja un kontrolēta mājdzīvnieka pēdējiem sitieniem, atlīdzību, divas vienlaicīgas personīgas ainas un Maraad piedāvājumu. Naielle pārvietojās pa sākotnējo ceļu, un sākotnējais skripts noslēdza milža sastapšanos. Otrā spēlētāja izrakstīšanās iztīrīja viņa ainu. Ar saglabātu atlīdzību un vēl nepaņemtu turpinājumu varēja atjaunot ainu. Šim scenārijam pārbaudē izsaukts parastais izrakstīšanās apstrādātājs un atkārtota spēlētāja atjaunošana. Spēlētāju grupas kopīgais kaujas ceļš, faktiskā klienta izrakstīšanās, audio un attēlojums paliek atsevišķi pārbaudāmi.

Sākotnējos izolētos mēģinājumos atkārtoti ielādētas trūkstošās kvesta un laupījuma rindas un trigera dzimtais taimera solis. Ar pilnu testa sagatavi sākotnējā uzvedība atkārtojās bez kļūdām, un labotā pārbaude apstiprināja abu ainu nošķīrumu. Atkārtoti sekmīga arī `-InvisibleRamparts` pārbaude.

## Izvietošana un diagnostika

Darba MySQL reģistrēja migrāciju `2026_12_09_15_defenstrations_witness.sql` kā `RELEASED` ar SHA-1 `719506017E52CB5D08A2BDA67772E728E5BCE7A6`. Saglabātas 16 ainas aktieru darbības. Sasaistē pārbaudīts jaunais ainas skripts no atjauninātās `scripts.lib`. Darba `worldserver.exe` SHA-256 ir `D1653545729D6B80382932C36878ED509355FEA986C6CA1792B1A119C785FDD6`.

Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Pēc gala pārbaudēm nebija jaunu avāriju, brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu. `fixed/2026-12-09-defenstrations-witness/` saglabāti 216 faili ar manifesta SHA-256 `07A55E3C1177A96776C2C0C6B720630E3D012EFF1F75B9FCF0FA1D1D0ADD4051`. Noņemti 28 pagaidu būves faili ar 2 433 775 310 baitiem. Dzēšanas manifesta SHA-256 ir `596E4006DB9A8A431DD49BD85CECFB39DA918ABA83B8B3E28380508290616432`.

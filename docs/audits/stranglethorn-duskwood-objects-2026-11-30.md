# Stranglethorn ugunstrauki un Duskwood norādes

Abos Nighttime in the Jungle kvestos `26304` un `26780`, The Yorgen Worgen `26717` un The Fate of Morbent Fel `26723` spēlētājs bez kvesta varēja aktivizēt mērķa objektu. Kopīgais stāvoklis aizturēja spēlētāju ar aktīvu kvestu. Parastais kvesta marķieris jau rādījās spēlētājam ar attiecīgo mērķi.

Zul’Mamwe ugunstrauks `204247` pieņem tiešu mijiedarbību, kad spēlētājam vēl vajadzīga ugunstrauka ieskaite, viņš ir sasniedzamā attālumā un tajā pašā fāzē. Kopīgais objekts apkalpo abas frakcijas. Mound of Loose Dirt `204777` un Bloodsoaked Hat `204816` katrs izmanto sava kvesta dzimto objekta lauku `goober.questID`.

`Test-QuestObjectLootNative.ps1 -EasternQuestObjects` atkārtoja pagaidu bloķēšanu visos četros kvestos. Ar labojumu abu frakciju spēlētāji nodzēsa pa astoņiem faktiskajiem ugunstraukiem un nodeva kvestu attiecīgi Kil’karil vai Kinnel. Duskwood ieskaitīja pa vienai norādei, un Apprentice Fess un Sven Yorgen piedāvāja `26719` un `26724`. Atkārtots klikšķis uz tikko izmantota objekta nedeva papildu ieskaiti.

Darba datubāzē migrācija ir `RELEASED`, SHA-1 `CD4C8A9A5BC9078643D2BBA126E3F08CD20FDBC1`. Pirms uzlikšanas migrāciju divreiz izpildīja privātajā kopijā. Kanoniskā `worldserver.exe` SHA-256 ir `6BC34A582D7BB84F1F1A85A1939F69CC66EB823E063A4F83C3633946D9C7B7BE`. Serveris sasniedza gatavību un korekti beidza darbu ar kodu 0. Pārbaudēs nebija jaunu brīdinājumu, kļūdu, avāriju vai `DBErrors.log` papildinājumu. Pārbaudes dati saglabāti `build-extractors/bin/Release/fixed/2026-11-30-stranglethorn-duskwood-objects`. Klienta vizuālā pārbaude paliek atsevišķa.

# Mudrock Soup and Bugs un ... and Bugs

Morgan Stern abi kolekcijas kvesti ir darba datos, bet pirmo bloķēja arhivētais ierašanās kvests `1260`. Vietējais TrinityCore Cataclysm ķēdes ieraksts `067_quest_chains.sql` apstiprina patstāvīgu piedāvājumu `1204` un tā prasību pirms `1258`. Migrācija atjauno šo sākumu un abu savākto sastāvdaļu izņemšanu, atmetot attiecīgo kvestu.

`Test-QuestObjectLootNative.ps1 -MorganStern` izmantoja Morgan sākotnējo novietojumu un īsto pieņemšanas un atlīdzības ceļu. Zonde pārbaudīja agrīna `1258` atteikumu, bruņurupuču un krabju laupījumu, atmešanu un atkārtotu pieņemšanu abiem kvestiem, astoņu mēļu un divpadsmit kāju patēriņu nodošanā un dzimto atlīdzības izvēli. Nāves ceļā izmantoti spēlētājs un pets.

Izolētā migrācija piemērota divreiz. Kanoniskās pārbaudes serveris sasniedza gatavību un korekti apstājās ar kodu 0. Zondē un kanoniskajā palaišanā nebija jaunu avāriju, DBErrors vai brīdinājumu. Pierādījumi saglabāti `build-extractors/bin/Release/fixed/2026-11-30-morgan-stern/`. Klientā vēl jāpārbauda marķieri un parastā izspēle.

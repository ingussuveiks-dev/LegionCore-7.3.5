# Pandaria kvesta saņēmēju atjaunošana

*Low Turnip Turnout* (29909) un *Runnin' On Empty* (32137) darba datubāzē bija sasaistīti ar Ang Thunderfoot 56207 un Boss-Lady Trixel 67535. Abi aktori kartē 870 nebija novietoti. Atjaunoti vēsturiskie 5.4.8 SkyFire novietojumi ar GUID 14620001 un 14620002. Esošās pieņemšanas un nodošanas saites saglabātas. [Migrācija](../../sql/updates/world/2026_12_17_02_pandaria_quest_receivers.sql)

[Izolētā servera pārbaude](../../tools/tests/NativePandariaQuestReceivers.cpp) sākotnēji apstiprināja abu saņēmēju neesamību. Labotajos datos pārbaudīja abu vietu 7.3.5 zonu, apgabalu un grīdas augstumu.

- Abi tēli pēc 29908 pieņēma 29909 pie Pang. Atlīdzība bija pieejama pie Ang, kurš piedāvāja 29940.
- Ordas tēls pieņēma 32137 pie Grizzle, atvēra sākotnējās Blacksand mucas, savāca deviņas degvielas vienības un nodeva tās Trixel. Pārbaudīts agras nodošanas un laupījuma paketes atkārtošanas liegums.
- Migrācija divreiz palaista izolētajā datubāzē. Darba MySQL reģistrācija ir `RELEASED` ar servera SHA-1 `8B85CCB111121BCDAD722AD06871AEA6116B0A64`. Abi novietojumi pārbaudīti dzīvajā datubāzē.
- Darba serveris ar PID 3108 sasniedza gatavību un pabeidza darbu ar kodu 0. Pēc pārbaudēm nebija jaunu avāriju, kļūdu vai brīdinājumu. Darba izpildfails palika ar SHA-256 `701200F744AD75E0C4B515A73A650E405083AF00FFA9F9102108DC77A8AD9F53`.

Spēles klienta maršruts un attēlojums joprojām pārbaudāms. Izolētais tests sagatavoja 29908 atlīdzības stāvokli un pārvietoja tēlus starp faktiskajiem kartes novietojumiem.

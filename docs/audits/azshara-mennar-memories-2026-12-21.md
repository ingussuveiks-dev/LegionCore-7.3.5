# Memories of the Dead (14215)

Pēc `14201` Malynea Skyreaver `35087/250492` izsniedz Kalytha gredzenu `48835`. 26972 `ItemEffect` gredzenam nav lietošanas burvestības. Esošā `67717` *Attuned to Kalytha* ir noteikšanas aura ar tipu 7. Sākotnējā zondē tā neparādījās, un Spirit of Kalytha `35567/250494` bija redzama arī spēlētājam bez kvesta. Migrācija sasaista `67717` ar nepabeigtu `14215` Lake Mennar apgabalā `1234` un konkrētajam garam uzliek esošo 7. tipa neredzamību `54500`. Gan sarunas izvēle, gan tās izpilde pārbauda aktīvo kvestu, auru un somā nesto gredzenu.

Kalytha saruna izmanto sākotnējo `67704`, kas rāda atmiņu ekrāna efektu `342`, piešķir Kalytha tēlu un pārslēdz atmiņu fāzi uz `171` ar masku `4`. Atmiņas beidzas, pametot ezeru, atmetot kvestu vai pabeidzot sarunu ar Archmage Selwyn `35595/251485`. Selwyn izvēle lieto 26972 burvestību `67776`. Tās pirmais efekts noņem `67704`, un otrais dod personisko `35593` ieskaiti. Atjaunoti dialoga ieraksti `35870`, `35897` un `35898` no 7.3.5 datu arhīva. Esošā attālinātā nodošana pēc `14215` atlīdzības atver `14216` pieņemšanas logu.

2016. gada ierakstā apskatīta visa 143,844 sekunžu vizuālā secība. Kalytha redzama krastā ap 2:00, pēc izvēles mainās attēlojums ap 2:12, un Selwyn izvēle ap 2:19 dod ieskaiti un turpat atver `14216` piedāvājumu. Apskatītais MP4 bija bez audio. [2016. gada spēles ieraksts](https://www.youtube.com/watch?v=6q0DBib0ZSg)

## Servera pārbaudes

- `NativeAzsharaMennarMemories.cpp` palaists pret privātu datubāzi. Testā `14201` iepriekšējā atlīdzība sākumā iestatīta kā saņemta, jo piecu artefaktu savākšanai un nodošanai ir sava zonde. `14215` pieņemts ar parasto klienta pieprasījumu pie īstās Malynea. Pārbaudīta gredzena saņemšana, Kalytha noteikšana un neredzamība garāmgājējam, sarunas izvēle un Selwyn redzamība tikai pēc fāzes maiņas.
- Atmešana atmiņu laikā noņēma gredzenu un abas auras. Atkārtota pieņemšana izsniedza gredzenu, un aiziešana no ezera beidza atmiņas bez ieskaites. Atgriešanās pie Kalytha ļāva atvērt atmiņas no jauna. Selwyn saruna deva `35593`, noņēma atmiņas, un parastās attālinātās nodošanas un pieņemšanas paketes atvēra `14216`.
- Pirmajā zondē izolētajā datu kopā bija izlaists vispārīgais sarunu sākuma teksts un pēc auras uzlikšanas nebija apstrādāta atliktā fāzes atjaunošana. Abas zondes nepilnības novērstas. Otrajā zondē reproducētais Sarcen lādes atjaunošanās konflikts pieder nākamajam kvestam un glabājas atsevišķi.
- Labotajā zondē migrācija izpildīta divreiz. Zonde un kanoniskā servera palaišana beidzās ar kodu `0`, bez jauniem avāriju ziņojumiem, servera brīdinājumiem un `DBErrors.log` ierakstiem. Kanoniskās datubāzes atjauninātājs apstiprināja migrāciju `2026_12_21_80_azshara_mennar_memories.sql` kā `RELEASED` ar SHA-1 `86BC0AB744962594DF6FDFEA682A1FAA490F0846`. Nolasījumā sakrita auras, nosacījumi, sarunu ieraksti un tieši viena `67776` auras noņemšanas darbība. Lokālā diagnostika ar SHA-256 manifestu glabājas `build-extractors/bin/Release/fixed/2026-12-21-mennar-memories/`.

## Klienta pārbaudes

Jāpārbauda gredzena auras un abu fāžu attēlojums, Kalytha un Selwyn sarunu logi, pārējie atmiņās redzamie Mennar tēli un kaujas vizuālie efekti, kā arī faktiskā attālinātā nodošana klientā. Servera zondē attālumu starp aktieriem veica ar pozīcijas maiņu. Pagaidu izpildfails izmantots arī turpmākajai Sarcen lādes pārbaudei.

# The Perfect Prism (14190)

Atmetot uzdevumu, somā palika Crystal Pendant `47819` no Talrendis Saboteur `35312`. Migrācija reģistrē vienu kulonu 14190 laupījuma laukos, lai parastā kvestu atmešanas apstrāde to izņemtu. Saboteura laupījuma iespēja paliek 20%, un mērķim joprojām vajag vienu kulonu.

## Servera pārbaudes

- `NativeAzsharaPerfectPrism.cpp` pārbaudīja piedāvājumu pie Horzak `35091/250493` pirms un pēc *Stone Cold* atlīdzības. Iepriekšējā kvesta izpildes ieraksts tika uzstādīts tikai pēc sākotnējā atteikuma pārbaudes. Minera nešanu un nodošanas nosacījumus sedz atsevišķā [Stone Cold zonde](stone-cold-2026-11-29.md).
- Pie pārbaudītā saboteura `35312/98119` laupījumu bez aktīva kvesta nesaņēma. Mednieka mājdzīvnieks nogalināja saboteuru, un spēlētājs paņēma vienu kulonu ar parasto līķa laupījuma paketi. Sākotnējā pārbaudē pēc kvesta atmešanas palika viens kulons. Pēc migrācijas divkāršas izpildes izolētajā datubāzē somā palika nulle. Atkārtoti pieņemot kvestu, kulonu vajadzēja iegūt no jauna. Pārbaudē to ieguva pēc spēlētāja pēdējā sitiena.
- Headquarters Radio `195431/34821` pieņēma īsto kulonu, savukārt Weapons Cabinet atteica šo pašu nodošanu. Radio izsniedza vienu kulonu tikai pēc *Prismbreak* pieņemšanas un atkal izsniedza to pēc šī kvesta atmešanas un atkārtotas pieņemšanas. Weapons Cabinet `195435/34826` pieņēma *Prismbreak* kulonu. Nākamajā kvestā skapis izsniedza sākotnējo urbi `48104`, un tā atmešana urbi izņēma.
- Sākotnējā un izlabotā zonde pabeidza darbu ar kodu `0`. Privātās datubāzes abās reizēs izslēdzās ar kodu `0`, un testa tēlu atlikumu nebija. Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu.
- Darba serveris ielādēja migrāciju `2026_12_21_91` ar statusu `RELEASED` un SHA-1 `01857AB50380690F984ED94F2D52033A9D5CF4C8`. Serveris sasniedza gatavību un izslēdzās ar kodu `0` bez jaunām avārijām, brīdinājumiem vai kļūdām. Darba `worldserver.exe` kontrolsumma pirms un pēc datu migrācijas sakrita.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda saboteura laupījuma logs, radio un skapja kvestu marķieri un abu kvestu nodošanas secība. *Refleshification* urbis tika pārbaudīts līdz izsniegšanai un atmešanai.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-prism/` glabā 54 diagnostikas failus. Manifesta SHA-256 ir `63A991F5C85A3F09910F1ECD0C2E984C3D655C7955FF1E825038115F2FC072E1`. Pēc pārbaudēm dzēsti trīs zondes būves faili, kas aizņēma 66 011 978 baitus. Dzēsto failu kontrolsummas glabājas līdzās manifestam.

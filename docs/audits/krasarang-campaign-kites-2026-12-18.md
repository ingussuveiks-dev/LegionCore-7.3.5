# Seši Krasarang kampaņas lidojumi

Atjaunoti Tak-Tak un Fennie piedāvājumi ar klienta 7.3.5 maršrutiem, oriģinālajiem pūķiem un pasažiera sēdvietu. Braucienu vada skripts arī tad, kad pūķim īslaicīgi pārslēdzas vadības AI. Pēc lidojuma pēdējā punkta spēlētājs nolaižas uz pārbaudītas virsmas. Ja spēlētājs ceļu veic kājām, ieskaiti var saņemt pie īstā kvestu saņēmēja.

| Kvests | Maršruts | Nodošana |
| --- | ---: | --- |
| 32256 Rise of an Empire | 3635 | Lor’themar, Shrine of Two Moons |
| 32190 To Mogujia | 3637 | Lor’themar, Mogujia |
| 32351 Echoes of Thunder | 3639 | Baine, Imperial Mercantile |
| 32193 To Mogujia | 3648 | Anduin, Mogujia |
| 32315 Anduin’s Plea | 3649 | Anduin, Shrine of Seven Stars |
| 32355 The Harmonic Mallet | 3651 | Anduin, Tomb of Conquerors |

`krasarang-campaign-kites-native-10` pieņēma visus sešus kvestus pie sākotnējiem virsniekiem, atvēra oriģinālo vadītāju izvēlnes, iekāpa privātajos pūķos, izbrauca maršrutus, pārbaudīja grīdu un ejamu ceļu no nolaišanās līdz saņēmējam, saņēma atlīdzības un pieņēma pieejamos nākamos kvestus. Pārbaudīta arī pretējās frakcijas un nesāktu kvestu atlase, Ordas priekšlaicīga izkāpšana, Alianses atslēgšanās un abu ceļu atkārtošana, kājām veikta ierašanās kapenēs un atkārtotas atlīdzības noraidīšana.

Pirmā lidojumu regresija parādīja AI pārslēgšanās kļūdu. Papildu ejamības pārbaudē sākotnējā Baine pozīcija atradās aiz šķēršļa. `37_krasarang_baine_turnin` pārvietoja tikai šo tēlu par 2,42 jardiem uz ejamo bankas virsmu. Lidojuma dialoga oriģinālie teksti, audio, kameras kustība un visa klienta izspēle paliek atsevišķi pārbaudāma. [Echoes of Thunder gaita un bankas atrašanās vieta](https://www.wow-pro.com/horde-dominance-offensive-source-code/)

- SQL `2026_12_18_36_krasarang_campaign_kites.sql` un `2026_12_18_37_krasarang_baine_turnin.sql` ir `RELEASED` ar normalizētiem SHA-1 `69908C58396C96AA46227B74B1101250237A6AE8` un `9D57FC6A2991C26E30B4089CA1225E2FF5BDFF02`. Darba `worldserver.exe` SHA-256 ir `8F6BEA371298C4F9BD3DCDC0C4837AF021BA222C96A9C18B33E978A3698409F9`, sasaistes kartes SHA-256 ir `4C62FBD40953A15905495D3807FAD1ABC0063C22E3027FFD93CD7C9F08069AFB`.
- Darba servera abi starti un izolētā beigās izturētā regresija aizvērās ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Jauktais `DBErrors.log` palika 15 944 baitu garš. `fixed/2026-12-18-krasarang-campaign-kites/diagnostics` saglabāts 361 diagnostikas fails un manifests ar SHA-256 `1D9B3BA12DB391BCBF556E3295CDA934B86BF3BABE316B5BFB742218F2E1AC8F`.
- Atbrīvoti 571 528 160 baiti no pagaidu būvēm un 177 715 194 baiti no novecojušās Silvermoon atjaunošanas kopijas. Pārbaudīts, ka saglabātas abas jaunākās atjaunošanas kopijas. Dzēšanas manifestu SHA-256 `DA61F60FC26355786EAB21AF9309D0F6C7C447F4BEFD5DC9E1D1E4FFFE0AC0EB` un `ACFA754E8B73717F5046C080031DA9A11E52976B35C70C11F14DBDC4DF2CDCF7`.

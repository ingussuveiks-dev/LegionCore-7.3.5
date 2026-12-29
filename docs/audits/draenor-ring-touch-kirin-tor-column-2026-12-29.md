# Touch of the Kirin-Tor (36007) gaismas kolonnas pārtraukums

Izolētā pārbaudē pēc ieiešanas īstajā gaismas kolonnā tika noņemts tās laukuma trigeris. Iepriekšējā būve atstāja spēlētājam auru `173462` un aktīvu mēģinājumu. Pēc ainas pabeigšanas serveris uz šīs auras pamata piešķīra mērķi `85198` un atļāva gredzena atlīdzību, lai gan kolonnas vairs nebija.

Khadgars tagad pārbauda konkrētā mēģinājuma kolonnas tēlu un aktīvu laukuma trigeri gan regulārajā atjaunināšanā, gan ainas pabeigšanas brīdī. Ja kolonna pazūd, serveris atceļ mēģinājumu, noņem tā auras un atkal ļauj sākt rituālu. Ieskaitei ir vajadzīga ieiešana savā kolonnā, atbilstošais ainas instances pabeigšanas paziņojums un paredzētie laika intervāli.

Pasaules datubāzes nolasījums apstiprināja ainu `853` ar pakotni `1008`, Khadgara izvēli `16796/5`, burvestības `170197` un `170199`, gredzena balvu pakotni `605` un nākamo kvestu `36009`. Datu migrācija nebija vajadzīga.

## Servera pārbaudes

- Labotā būve ļāva uzreiz atkārtot rituālu pēc kolonnas zuduma. Tests noņēma otru kolonnu pēc paredzētā ainas ilguma un nosūtīja pabeigšanas paketi vēl pirms nākamās Khadgara atjaunināšanas. Serveris atteica ieskaiti, noņēma atlikušās auras un ļāva sākt no jauna.
- Abas frakcijas pēc ieiešanas savā aktīvajā kolonnā saņēma pa vienai ieskaitei un gredzenu `118300`, pēc tam pieņēma *Heart of the Fury*. Tests aptvēra svešu kolonnu, vecu ainas paziņojumu, atcelšanu, izrakstīšanos, novēlotu ieiešanu un pilnas somas.
- Tajā pašā gala būvē atkārtoti izturēja *Power Unleashed* pārbaude ar abām frakcijām, īstu ierašanos pie torņa, gaismas kolonnas ieskaiti un gredzena saņemšanu. Visi trīs testi pabeigti ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa tēlu dati iztīrīti, un izolētā MariaDB beidza darbu ar kodu `0`.

Spēles klientā vēl jāpārbauda gaismas efekts, ainas attēls un skaņa.

## Izvietošana un tīrīšana

Gala saitē izmantots pārbūvēts `zone_talador.obj` un pārbaudītais `Player.obj`. Izvietotajā binārajā failā apstiprināti kolonnas pārbaudes izsaukumi no Khadgara atjaunināšanas un ainas pabeigšanas. Kanoniskā `worldserver.exe` SHA-256 ir `FAD668AB8C826C119C37847EAA515759AC35AD1432E4A595C25B5AD6CAC94165`. Serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jauniem diagnostikas ierakstiem. Esošais jauktais `DBErrors.log` saglabāts.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-29-touch-kirin-tor-column/` saglabāti 102 diagnostikas faili ar pārbaudītām kontrolsummām. Noņemti 12 pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 560 165 926 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie gala saites faili. Diagnostikas manifesta SHA-256 ir `262FB72EB1F0CAA040C1987ACAB4727BF69130D50F168E68D58D735B1DAE8133`. Dzēsto failu manifesta SHA-256 ir `283BCBB60C500FBED429C14245023E2FB1809D988F61BE42519D063DD07BDB4A`.

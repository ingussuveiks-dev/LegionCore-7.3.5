# Arcane Pinnacle izmēģinājumu portāli

Virsotnē bija novietoti visi trīs izvēles akmeņi un Grim Intention vārti. Darba datos trūka trīs pārcelšanas burvestību galamērķu, divu alternatīvo vārtu un Waning Sanity atgriešanās vārtu. 26972 dati sasaista Frost ar apgabalu 5333, Fire ar 4799 un Shadow ar 4800. Vēsturiskais apraksts apstiprina divas atsevišķas darbības, akmens izvēli un pēc tam vārtu izmantošanu. [Arcane Pinnacle apraksts](https://warcraft.wiki.gg/wiki/Arcane_Pinnacle), [Vēsturiskā maršruta pieraksts](https://www.wow-pro.com/source-code-azshara/)

| Izmēģinājums | Akmens un atklāšanas burvestība | Ieejas vārti un pārcelšana | Vietējais Xylem |
|---|---|---|---|
| Fire | 196460 / 68695 | Burning Determination 195678 / 68698 | 36335 / 146770413 |
| Frost | 196459 / 68696 | Icy Morality 195680 / 68697 | 36336 / 6770414 |
| Shadow | 196461 / 68694 | Grim Intention 195364 / 68699 | 36337 / 146771179 |

Izvēles brīdī spēlētājam parādās atbilstošā vārtu veidne tajā pašā virsotnes vietā. Cita spēlētāja izvēle to nemaina. Katra izmēģinājuma esošie Portal Hub objekti paliek vietā. Pie tiem atjaunoti atgriešanās vārti 195681 ar dzimto 66827. Ierašanās koordinātas noteiktas pie attiecīgajiem novietotajiem Xylem tēliem un pārbaudītas pret iegūto 26972 reljefu. Pārbaudītajā dinamiskās ģeometrijas indeksā ieejas un atgriešanās vārtu modeļiem nav sadursmes ierakstu. Aktīvā 14299 atklāšanas aura saglabā Xylem’s Retreat prioritāti attiecīgajam spēlētājam.

## Servera pārbaudes

- Sākotnējā zonde atrada visus akmeņus, Portal Hub objektus un izmēģinājumu saņēmējus. Tai nebija četru pārcelšanas galamērķu un trīs atgriešanās vārtu. Kandidāta migrācija divreiz piemērota pagaidu tabulās, tad pārbaudītas abas mijiedarbības paketes, divu spēlētāju neatkarīgā redzamība, izvēles nomaiņa, neatbilstošu vārtu atteikums un 14299 prioritāte. Ar dzimto pārcelšanas apstiprinājuma paketi pārbaudīti visi trīs maršruti abos virzienos. Pie vietējiem Xylem tēliem apstiprināts pareizais apgabals un redzamības līnija. Brauciens nepiešķīra izmēģinājuma ieskaiti.
- Izvietotās datubāzes zonde atkārtoja visas maršrutu pārbaudes. Migrācijai 99k ir stāvoklis `RELEASED` un SHA-1 `94AF9B3B686CA0E4DB6E10D8D19F9E8E977CEA5A`. Kanoniskās būves SHA-256 ir `2FD09C3BAE0F0421E40415B27C4DCFE27041CE46F26792456FE32722C590CCB0`. Serveris sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai DBErrors rindām.
- Saglabāti 83 diagnostikas faili mapē `build-extractors/bin/Release/fixed/2026-12-21-azshara-trials`. Manifesta SHA-256 ir `B72AE0B000125D4AFE3C813D55CD96AAE9B56CA40A02700EB1E75415EB0177EB`. Izdzēsti septiņi lieki būves faili, kopā 427 230 540 baiti. Paturētas kopijas pirms šī labojuma un pirms Arcane Detonation labojuma.

## Klienta pārbaudes un izmēģinājumu norise

Klientā vēl jāpārbauda vārtu izskats, klikšķa reakcija un ierašanās skats katrā vietā. Šī zonde pārbauda pārvietošanos, savukārt izmēģinājumu skaitītāji, trāpījumi un sasniegumu nosacījumi paliek atsevišķi audita gadījumi. Fire kvesta desmit viļņiem jau ir agrāka servera pārbaude. 26972 sasniegumu dati rāda atšķirīgas trāpījumu un ieskaites burvestības visiem trim izmēģinājumiem. [Fire kvesta servera pārbaude](trial-of-fire-2026-11-29.md)

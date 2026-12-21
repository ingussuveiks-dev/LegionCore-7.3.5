# Watch Your Step un Arcane Detonation

Trīs Arcane Pinnacle palaidēji `35171` jau izmantoja klienta 26972 auru `68603`. Ik pēc 5000 ms tā izsauc `68612`, kuras 30 jardu atlasei un dummy efektam trūka sasaistes ar `68606`. Tādēļ novietotie palaidēji neradīja lodes. Kvesta apraksts brīdina par atgrūšanu ūdenī, un agrīnie spēlētāju ziņojumi atšķir krītošās lodes no stacionārajiem lādiņu avotiem. [Kvesta apraksts](https://warcraft.wiki.gg/wiki/Watch_Your_Step), [Spēlētāju ziņojumi](https://www.wowhead.com/ptr/quest=14296/watch-your-step)

Atjaunota ķēde `68612 → 68606 → 68601 → 36295 → 68602`. Pārklāšanās zonā atlasa tuvāko derīgo palaidēju. Lādiņš izmanto palaistajā burvestībā fiksēto mērķa vietu. Sprādziens saglabā dzimtos astoņus jardus, bojājumus, atgrūšanu un drošas krišanas auru. Serveris piesaista lodi konkrētajam dalībniekam un pieņemtā kvesta mēģinājumam. Atteikšanās atceļ atlikušo lādiņu vai lodi. Lode nepieskaita progresu un nenoņem `68613` lādiņus. Personīgā redzamība un 1,5 sekunžu brīdinājums pēc lodes ierašanās ir servera rekonstrukcijas izvēles.

## Servera pārbaudes

- Sākotnējā zonde ar iepriekšējo būvi apstiprināja, ka spēlētājs atrodas novietotā palaidēja `99836` rādiusā un redzamības līnijā. Darbojās īstā `68603` aura, bet neparādījās lode, bojājumi vai drošas krišanas efekts. Pirmajā zondes variantā tukša pagaidu objektu tabula radīja ielādes kļūdu. Atkārtotā zonde ar īsto platformas objekta rindu atkārtoja sākotnējo defektu bez diagnostikas ierakstiem.
- Kandidāta un uzlikto datu zondes pārbaudīja lodes parādīšanos, stāvoša dalībnieka bojājumus, atgrūšanu un drošu krišanu, nekaitīgumu blakus esošam spēlētājam bez kvesta, iziešanu ārpus sprādziena rādiusa, atcelšanu un atkārtotu pieņemšanu. Abi dalībnieki ar aktīvu kvestu varēja saņemt savu nākamo lodi. Izvairīšanās zonde mainīja tēla pozīciju servera kartē. Divpadsmit lēcienu laukumi, seši īstie lādiņi, virsotnes ieskaite un atlīdzības izvēle papildus pārbaudīti ar savietojamu pagaidu datu migrāciju.
- Gala saitē pārbaudīts viens atjaunotais `zone_azshara.obj` un skriptu simboli. Kanoniskā `worldserver.exe` SHA-256 ir `7CA267C6401C2449AABB9FF8327EAD576928DF06B0A6319EEB56C75FF0BAA9DC`. Migrācijas `2026_12_21_99j_azshara_arcane_detonation.sql` stāvoklis ir `RELEASED` ar SHA-1 `BDDED8A6E29A181C1DB733E43CFAEE2392C74EF9`. Serveris sasniedza gatavību un pabeidza darbu ar kodu 0. Gala zondēs un palaišanā nebija jaunu vai mainītu avāriju, jaunu DBErrors rindu vai servera brīdinājumu un kļūdu.
- Ar kontrolsummām saglabāti 190 diagnostikas faili mapē `build-extractors/bin/Release/fixed/2026-12-21-azshara-detonation`. Manifesta SHA-256 ir `862240E1CA7D9725494879EDA25EFBAFC716580AC0650F4FC1A20A6BAB34B2F9`. Izdzēsti desmit vairs nevajadzīgi būves faili, kopā 493 175 113 baiti. Paturētas atjaunošanas kopijas pirms šī labojuma un pirms Xylem’s Retreat labojuma.

## Klienta pārbaudes

Vēl jāpārbauda lodes animācija, brīdinājuma ilgums un redzamība diviem spēlētājiem, izvairīšanās lēcienā, kritiens ūdenī un atgriešanās kāpienā. Fire, Frost un Shadow izmēģinājumu portāli un norise paliek atsevišķi audita gadījumi.

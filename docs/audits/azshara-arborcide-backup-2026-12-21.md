# Arborcide 14155 rezerves shredderis

Grabbit 35086 dod *Arborcide* pēc *Defend the Gates!* 14146. Darba datos bija Backup Shredder 35196 šablons un klikšķa ieraksts `66778`, taču nebija neviena 35196 izvietojuma un izsaukšanas kods pieņēma tikai pakļauto 35111. Kontrolpārbaudē ar iepriekšējiem datiem spēlētājs pēc 14155 pieņemšanas joprojām varēja pakļaut parasto shredderi un ar to sakaut Talrendis Ancient. Trūka tieši kvesta tekstā norādītās rezerves pie Rear Gate. [Kvesta teksts](https://www.wowhead.com/quest%3D14155/arborcide), [divi Backup Shredder izvietojumi Azsharā](https://www.wowhead.com/npc%3D35196/backup-shredder).

Diviem 35196 izvietojumiem izmantotas esošās divas Grabbit shredderu pozīcijas Rear Gate apgabalā 4745. Precīzas sākotnējās 35196 koordinātas 26972 datos un vietējos vēsturiskajos arhīvos netika atrastas. Rezerves klikšķis ir pieejams no kvesta pieņemšanas līdz nodošanai. Burvestība `66778` izsauc spēlētājam piederošu 35129 ar `SummonProperties` 1162, un `46598` sēdina īpašnieku īstajā vadītāja vietā. Avots pazūd pēc apstiprinātas iekāpšanas un atjaunojas pēc 30 sekundēm. Sākotnējais 35111 saglabā padošanās un 14129 ieskaites nosacījumus.

## Servera pārbaudes

`NativeAzsharaArborcide.cpp` ar iepriekšējo datu momentuzņēmumu atkārtoja rezerves neesamību, saglabāto 35111 ceļu un ieskaiti pēc īstas Ancient nāves. Pārbaudes ar laboto servera objektu divreiz izpildīja migrāciju izolētās tabulās un ielādēja divus rezerves aktorus. Testi pārbaudīja pieņemšanu pie Grabbit, nepieejamu klikšķi blakusstāvētājam, iekāpšanu īpašnieka sēdvietā, otro rezervi, klientam nosūtāmo klikšķa karodziņu pēc pieņemšanas un atmešanas, kā arī piekļuves slēgšanu pēc nodošanas. *Recharge* 66937 izārstēja bojāto shredderi. Vadītāja *Fling Blade* 66868 pakete sakāva īsto 35198 ar testa vajadzībām samazinātu veselību, deva vienu mērķa ieskaiti un ļāva pie Grabbit izvēlēties atlīdzību. Ar laboto servera objektu vēlreiz pārbaudīts arī parastais 35111 pakļaušanas ceļš.

Sākotnējā privātā zonde avarēja pēc tam, kad pagaidu tabulu izveides kļūda ļāva tās ielādētājiem nolasīt pilno momentuzņēmumu, ieskaitot zonai neatbilstošu karti 530. Labotā zonde izmanto ierobežotas pagaidu tabulas, pārbauda to identitāti un pabeidz kartes pārvietošanas rindu pirms kaujas. Vēlākās pārbaudēs nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Privātā datubāze pabeidza darbu ar kodu 0, un testa tēlu ieraksti izņemti.

Kanoniskais serveris palaidās un korekti beidza darbu ar kodu 0. Darba `worldserver.exe` SHA-256 ir `D5A4C578683C0452DBDBB8DDDCF65001E5C31126B15BC63D9FE08B8C0F230D72`. Migrācijas statuss ir `RELEASED` un SHA-1 `D19D639C757C25F6BB10DD1DB67882D7A4ACAD22`. Izgāja visas 54 atjaunotā 1.–100. līmeņa kataloga pārbaudes. Katalogā paliek atsevišķais jautājums par alternatīvo Grabbit 35195 izvietojumu.

274 diagnostikas datnes ir saglabātas `build-extractors/bin/Release/fixed/2026-12-21-azshara-arborcide/`. Manifesta SHA-256 ir `D301CC6B0BD160D03F0C1D5A3A11CD23BFD17513C32E30EE8EF83D9F34FEC6E4`. Noņemtas 11 atjaunojamas būves un novecojušas atkāpšanās datnes, kopā 496 635 734 baiti. Dzēsto failu manifesta SHA-256 ir `4D1D5A3412CC8B93617AACF27746B1899A0E620E487D53E8A82385171653F3E4`.

## Klienta pārbaudes

Atvērta abu rezerves aktoru redzamība, klikšķa un kameras attēlojums, brauciens līdz Ancient, pilnas kaujas norise, shreddera vadības pogas un atlīdzības logs.

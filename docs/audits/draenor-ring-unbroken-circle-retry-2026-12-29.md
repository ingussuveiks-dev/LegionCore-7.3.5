# The Unbroken Circle (36016) gaismas kolonna un atkārtošana

Darba datubāzē pārbaudīti četri Khadgara nosacījumi. Jābūt nodotiem *Heart of the Fury* (`36009`), *Flamebender’s Tome* (`36010`), *Reverse Piracy* (`36012`) un *Might of the Elemental Lords* (`36013`). Saglabātās ainas `857` pakotne ir `1012`. Vietējie klienta dati apstiprina 28 sekunžu vīziju `174577`.

Priekšlaicīgi noņemta vīzija un pazudusi gaismas kolonna iepriekšējā būvē atstāja Khadgara mēģinājumu aktīvu. Izvēloties rituālu vēlreiz, jauna aina nesākās. Labojums atceļ šādu mēģinājumu un noņem tā auras un privātos objektus. Dabiski pabeigta vīzija saglabā savu ieskaiti līdz attiecīgās ainas pabeigšanai, arī ja kolonna pēc vīzijas pazūd.

Servera pārbaudes pagaidu tabulās atjaunotas darba datubāzes unikālās atslēgas. Pārkopējot rindas uz pagaidu tabulām bez šīm atslēgām, `INSERT IGNORE` atkārtoti reģistrēja jau izlaistās burvestību sasaistes. Dubultais ainas pabeigšanas izsaukums apturēja derīgu ieskaiti testā. Ar `CREATE TEMPORARY TABLE ... LIKE` veidotais variants izraisīja vienādo tabulu nosaukumu konfliktu izolētajā datubāzē. Pārbaudes tagad kopē atlasītās rindas, apstiprina pagaidu tabulu un pēc tam atjauno atslēgas. Darba datubāzē bija pa vienai vajadzīgajai sasaitei, un SQL migrācija šim labojumam nebija vajadzīga.

Izolētā servera pārbaudē abām frakcijām tika izmēģinātas visas 16 priekšnoteikumu kombinācijas. Khadgars pieņēma kvestu tikai tad, kad bija nodoti visi četri priekšnoteikumu kvesti. Iepriekšējās būves kontrolpārbaudē priekšlaicīgi pārtraukta vīzija un pazudusi kolonna katra bloķēja jaunu mēģinājumu. Pazudusi kolonna pēc laika tomēr varēja dot ieskaiti, ja vīzijas aura bija palikusi.

Labotajai būvei pārbaudīta privātās kolonnas ieskaite, abu frakciju gredzena saņemšana, priekšlaicīgas un novecojušas ainas pabeigšanas noraidīšana un atkārtošana pēc ainas atcelšanas, pārtrauktas vīzijas, pazudušas kolonnas un servera izrakstīšanās un pieteikšanās apstrādes. Kolonnas zudums jau pēc vīzijas dabiskā noslēguma atstāja derīgu ieskaiti. Atkārtoti izturēta *Touch of the Kirin-Tor* kolonnas, ainas, atlīdzības un pārejas uz Blackrock Foundry pārbaude. Sekmīgajās pārbaudēs nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai ierakstu `DBErrors.log`.

`build-extractors/bin/Release/worldserver.exe` tika aizstāts, kamēr spēles serveris bija apturēts. Izvietotās būves SHA-256 ir `D8B931B4F7D6D5465A27F11DEB35B0ADB2AFCB88F0642CFB2D82DCBAD36E8A5D`. Izpildfailā pārbaudīta faktiskā `zone_talador.obj` rituāla loģika. Serveris sasniedza gatavību un tika korekti apturēts ar izejas kodu `0`. Pēc palaišanas nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai ierakstu `DBErrors.log`.

Pārbaužu žurnāli, arī no neveiksmīgajiem pagaidu tabulu mēģinājumiem, saglabāti `build-extractors/bin/Release/fixed/2026-12-29-unbroken-circle-retry`. Pārbaudīti visi 233 arhivētie faili. `diagnostics-manifest.csv` SHA-256 ir `4474AE0DD4E0AD6C44195184412E2143B65F0D596D77D3284C6252A7FB369CDF`. Dzēsti 15 liekie testa un būves faili, kopā 627 087 772 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `FEB19C3EAC68314698A539BB49DE75F43598F60A689BFB99BC887CC5F30FFD78`. Saglabātas abas jaunākās atgriešanās kopijas un pēdējai saistīšanai nepieciešamie objekti.

Klientā vēl jāpārbauda gaismas kolonnas izskats, vīzijas atskaņošana, atkārtošana ar spēlētāja vadītu personāžu un nodošanas saskarne.

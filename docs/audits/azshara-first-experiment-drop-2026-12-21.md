# Azsharite Experiment Number One (14385)

Atmetot uzdevumu pēc laupījuma savākšanas, somā palika kvesta priekšmets `49230`. Darba `quest_template` datiem pievienota viena vienība `ItemDrop1`, lai parastā kvesta atmešana izņemtu priekšmetu. Saglabāta Gadgetspring torņa lāde `196462` izvietojumā `19646200`, slēdzene `93`, parastais laupījums `49229` un abi mērķi `36420` un `49230`.

## Servera pārbaudes

- Izolētā `NativeAzsharaFirstExperiment.cpp` zonde ar īstām Greely pieņemšanas un atlīdzības paketēm un septiņām Gormungan dialoga izvēlēm pabeidza *Befriending Giants*. Agrākās trīs atlīdzības zondē iestatīja kā priekšvēsturi. [Greely kopīgais priekšnoteikumu audits](azshara-greely-collection-progression-2026-12-21.md)
- Ar sākotnējiem datiem lādi atvēra parastā `6477` burvestība un laupījuma pakete ievietoja priekšmetu somā. Pēc atmešanas palika viena vienība. Salabotajā pārbaudē pēc atmešanas bija nulle, parastais laupījums palika somā un ar neaktīvu kvestu lāde kvesta priekšmetu nepiedāvāja. Pēc atkārtotas pieņemšanas un lādes atjaunošanās zonde savāca jaunu vienību, saņēma vienu Gormungan ieskaiti arī pēc atkārtotas izvēles, nodeva uzdevumu Greely un pieņēma `14388`. Migrāciju izolētajā tabulā piemēroja divreiz. Sākotnējā un gala zonde pabeidzās bez jauniem diagnostikas ierakstiem. Privātā datubāze abos gadījumos izslēdzās ar kodu `0`, un testa tēlu ierakstu atlikumu nebija.
- Sākotnējā testā visas Azshara zonas skriptu reģistrācija ar ierobežotu datu izlasi radīja trūkstošu piesaistu kļūdas. Gala zonde ielādē abām šī posma dialoga izvēlēm izmantotās SmartAI rindas un nepieciešamos apgabala kvestus. Vēlākā mēģinājumā pārāk īss zondes atjaunošanās solis izraisīja brīdinājumu, ka lāde vēl atjaunojas. Gala zonde pārbauda lādes gatavību pirms atvēršanas. Zonde pēc atkārtotās izvēles pārbauda faktisko progresu un atlīdzību, jo klientam nosūtītā loga aizvēršana pati par sevi neiztīra servera izvēlni.
- Darba serveris ielādēja migrāciju ar statusu `RELEASED` un SHA-1 `B08DBC751BC7F56C04779BEA0710670F93EED942`. Atkārtoti nolasīti abi mērķi, abas lādes laupījuma rindas un nākamā kvesta saite. Darba serveris sasniedza gatavību un izslēdzās ar kodu `0` bez jaunām avārijām, brīdinājumiem vai kļūdām. Esošā `DBErrors.log` kontrolsumma saglabājās.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-21-azshara-experiment/` pārbaudītas 159 diagnostikas kopijas. Manifesta SHA-256 ir `1A154B899C9E4C3A0B53DFABC172FC2EDC892D4789E069365678B9BD63058447`. Zondes izpildfails, objekts un saites karte atbrīvoja 66 377 122 baitus.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda lādes izskats, vāka animācija, Gormungan saruna un Greely nodošanas logs. *Azsharite Experiment Number Two* brauciens pārbaudīts atsevišķā zondē. [Rocketway Rat audits](azsharite-rat-2026-11-29.md)

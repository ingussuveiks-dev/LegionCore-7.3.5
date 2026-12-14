# The Righteous March 33255

Alliance piedāvājums pie Vindicator Maraad 75145, izvietojums 357510 Light’s Fall. Izvēle 16292/0 palaiž 149625 un ainu 720 ar klienta pakotni 898.

## Klienta dati un labojums

- Būves 26972 SceneScriptText 11968 izveido Faerie Dragon, lido pa 10202 un pēc kaujas pa 10791 un 11488. Beigās aina sūta `Teleport`. Skripts 11971 sūta `Credit`, kad ainā palikuši ne vairāk par desmit attiecīgajiem pretiniekiem. Skripts 11977 sūta `Warmup` atsevišķā lidojuma punktā. Skripts 11969 izmanto OverrideSpellData 506 ar 154430 un 165434. Kauja un tās skaitītājs ir klienta ainā. [WoD kvesta apraksts un spējas](https://warcraft.wiki.gg/wiki/The_Righteous_March)
- Darba datos sarunas saraksts 7514500 piešķīra 72458 pēc 160 sekundēm. Auras 149625 noņemšana izsauca 165484 arī pēc ainas atcelšanas. Sākotnējo datu zonde atkārtoja pārcelšanu ar 0/1 ieskaiti.
- Labojums piesaista ainas notikumus dzīva spēlētāja aktuālajam kvesta mēģinājumam pie Light’s Fall Maraad. Saņemot `Credit`, serveris saglabā kaujas rezultātu šai ainai. Pēc tam `Teleport` izsauc oriģinālo 165484 ar kartes 1116 galapunktu `(1002.85, -2930.59, 99.3366)`. 72458 ieskaita, kad pārcelšana uz šo galapunktu ir pieņemta. Neaktīvas ainas, atcelta mēģinājuma un atkārtotu notikumu ieskaiti ierobežo ainas, auras un kvesta stāvoklis.

## Pārbaudes

Privātā Alliance zonde izmantoja īsto Maraad izvēli, servera publicēto ainas instanci un parastos ainas ziņojumu apstrādātājus. Pārbaudīta priekšlaicīga nolaišanās, svešs instances numurs, atcelšana pēc `Credit`, atkārtota palaišana, vecas instances notikumi, 165 sekundes bez spēlētāja notikumiem un dublēti notikumi. Ar secīgiem `Credit` un `Teleport` serveris saņēma īsto pārcelšanas apstiprinājumu un izsniedza atlīdzību pie Exarch Akama 72413/11253203. Pārbaude atkārtota pēc migrācijas ar darba datiem. `Test-RighteousMarchData.ps1` apstiprināja saglabāto sākuma izvēli, ainu, mērķi, nolaišanos un saņēmēju.

Kanoniskais `worldserver.exe` ar SHA-256 `8A1879EC44D7D57EDC29D82F8ADE5E53336010F15FB5038EB1AC9062AB5996E3` un `bnetserver` sasniedza gatavību un korekti izslēdzās ar kodu 0. Pēc starta, datu nolasījuma un zondēm nebija jaunu vai mainītu avāriju, papildinātu `DBErrors` vai jaunu brīdinājumu.

Klienta pārbaudē vēl jāapstiprina darbību joslas izskats, trāpījumi 3D ainā, atgriešanās pie K’ara vadība un īsto klienta ziņojumu secība līdz nolaišanās brīdim. Zonde nosūtīja būves 26972 datos atrastos notikumus un pārbaudīja servera atbildi.

Ar 2026. gada 14. decembra aizsardzības labojumu 165484 izmanto 449. scenārija ieeju 4729 kartē 1277. Righteous March lidojuma zonde lietoja tos pašus `Credit` un `Teleport` notikumus, saņēma kartes ierašanās apstiprinājumu un nodeva kvestu oriģinālajam Akama 72413/357516 instancē. [Karabor aizsardzības pārbaude](shadowmoon-karabor-scenarios-2026-12-14.md)

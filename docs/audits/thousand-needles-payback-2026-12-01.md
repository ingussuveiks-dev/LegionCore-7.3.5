# Thousand Needles 25588 un 25589 A Little Payback

Alliance uzdevuma `25588` piedāvājums un nodošana jau bija piesaistīti Drag Master Miglen `40591`, bet vietējā datubāzē šim NPC nebija izvietojuma. Pirmslabojuma zonde apstājās pie faktiskā neesošā NPC. Horde uzdevumam `25589` Rugfizzle `40595` jau stāvēja uz tā paša Speedbarge.

Atjaunots viens Miglen eksemplārs ar ID `25190072` klāja vietā `(-6111.814, -3867.091, 6.192)`. Vietu noteicu pēc `78.04,73.13` ceļveža koordinātām, vietējās kartes projekcijas, 7.3.5 VMAP virsmas un video redzamās klāja daļas. Pārskatīti secīgi četru sekunžu kadri abos vēsturiskajos ierakstos no piestātnes līdz kaujai un atlīdzībai. Esošās frakciju prasības, abi uzdevumi, Rugfizzle un dienvidjūras pirātu ieskaite paliek spēkā. [Alliance ieraksts](https://www.youtube.com/watch?v=g7YU63abdfo) · [Horde ieraksts](https://www.youtube.com/watch?v=OK4Mf2OYbdo)

`Test-QuestObjectLootNative.ps1 -LittlePayback` abām frakcijām pārbaudīja pieņemšanu 40. līmenī, otras frakcijas atteikumu, piecpadsmit dažādas pirātu nāves, peta pirmo nāvējošo sitienu, Parrot Handler `40432` dzimto `40092` ieskaiti, tuvā grupas biedra progresu un standarta izvēlēto atlīdzību. Zonde noraidīja priekšlaicīgu un attālu nodošanu. Izolētā datubāzē divreiz piemērota viena un tā pati migrācija, un Miglen palika viens. Sākotnējām remontētās zondes versijām bija pārāk īss vertikālais modeļa meklējums un pārāk mazs NPC reģistra izmērs. Gala zonde izmantoja precīzo klāja augstumu un NPC atrada arī ar standarta klienta paketes identifikatoru.

Migrācija `2026_12_01_12_thousand_needles_payback.sql` ir `RELEASED`. Kanoniskais `worldserver` ar PID `27332` sasniedza gatavību un noslēdzās ar kodu 0 bez jaunas avārijas, DBErrors ieraksta vai neizskaidrota servera brīdinājuma. EXE SHA-256 `C9AC5E57DA26EACCBDCAC7EFF2A41D15C4D478460CB7A59B76B6C3663F173DA5`. Vietējā `build-extractors/bin/Release/fixed/2026-12-01-thousand-needles-payback/` pārbaudīts 131 diagnostikas fails. Manifests `71C81D0A73D5875E23412FC1C8FFB45AEDFAB6D8A75AA225C10B4B084C111F4B`.

Pilna 7.3.5 klienta spēles gaita un izvēlēto balvu attēlojums paliek nepārbaudīti.

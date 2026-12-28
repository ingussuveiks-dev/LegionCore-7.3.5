# Empire’s Fall (35997) Highmaul laupījuma atkārtota pārbaude

Darba MySQL nolasījums apstiprināja Ko’ragh (`79015`, vieta `500739`) *Felbreaker’s Tome* (`115288`) un Imperator Mar’gok (`77428`, vieta `500871`) *Sigil of the Sorcerer King* (`115289`). Katram bosam ir viena attiecīgā kvesta priekšmeta ieskaite ar 100% iespēju tiesīgajam spēlētājam. Datu maska `23` aptver Normal, Heroic, Mythic un Raid Finder. Kvesta mērķos jāsaņem pa vienam no abiem priekšmetiem. Migrācija `2026_12_19_30_highmaul_empire_ring_loot.sql` ir `RELEASED`.

Izolētā Highmaul pārbaudē izmantoti darba būves saites ievades faili, īstie bosu eksemplāri un servera nāves un laupīšanas apstrāde. Visās četrās grūtībās pārbaudīts Ko’ragh noslēdzošais sitiens ar petu, Mar’gok sakāve ar spēlētāju un atsevišķs laupījums diviem tiesīgiem reida biedriem. Svešs spēlētājs un biedrs, kurš kvestu pieņēma pēc abu bosu sakāves, priekšmetus nesaņēma. Atkārtota laupīšana neizsniedza priekšmetu otrreiz. Katrs priekšmets bija piesaistīts saņēmējam.

Abi priekšmeti pēc pilnas somas kļūdas palika sākotnējā līķa laupījumā un bija saņemami, atkārtoti atverot līķi pēc vietas atbrīvošanas. Vēlā reida biedra abu bosu iknedēļas ierobežojums saglabāts izolētajā datubāzē un ielādēts ar īsto pieslēgšanās vaicājumu. Ierobežojums darbojās līdz nedēļas atiestatīšanai un bloķēja atkārtotu laupījumu citā grūtības pakāpē. Kvesta nodošana Khadgaram patērēja abus priekšmetus, un *The Scrying Game* kļuva pieejams pēc abu Highmaul kvestu nodošanas.

Klientā vēl jāpārbauda pilna cīņas gaita, Raid Finder rinda un laupījuma loga attēlojums.

Abi servera mēģinājumi beidzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa kvesta un iknedēļas laupījuma rindas izņemtas no izolētās datubāzes. Atkārtots nolasījums atgrieza nulles, un MariaDB korekti apstājās. Darba būvei šajā pārbaudē labojums nebija vajadzīgs. Tās `worldserver.exe` SHA-256 ir `DCFDFAE72C9149DD78976F3D3178C4A2EE3C11E00B91350AF829138D5D45D534`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-highmaul-empire-recheck/` saglabāti 74 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. Izdzēsti trīs atjaunojami testa būves faili, atbrīvojot 68 485 548 baitus. Pārbaudītas darba servera, konfigurācijas, diagnostikas, saites ievades un abu pēdējo atjaunošanas eksemplāru kontrolsummas. Dzēsto failu manifesta SHA-256 ir `053BD57C5D2BDCC5FE8706E0EA709CC001315E7DFA023E8BFA36554EC65B2BFD`.

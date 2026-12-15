# Honoring Success (40950)

Chamber of Shadows apgabalā 8012 dzimtajai grauzdiņa pogai 210519 jākļūst pieejamai ar auru 210531. Iepriekš viena `spell_area` rinda kvestam 40950 prasīja vienlaikus `INCOMPLETE` un `COMPLETE` vai `REWARDED`. Izmaiņa saglabā aktīva nepabeigta kvesta, apgabala un Rogue klases prasības. Pārbaudīti vietējie Legion 7.3.5 burvestību un mērķu dati, TDB 735.00 kvesta mērķi un eventa 50640 sākotnējais izsaukšanas punkts.

Grauzdiņš izmanto sākotnējo klienta burvestību, 50640 izsauc Vanesu 102534, un esošā SmartAI secība apstrādā dialogu, cīņu un padošanos. Aktīvais kvesta mēģinājums piesaista šo personīgo aktieri pirms publicēšanas. Spēlētāja izsaukto aktieru saraksts saglabā to pašu Vanesu arī pēc attālināšanās un nepieļauj otru grauzdiņu atkārtotas apgabala atjaunošanas laikā. Ja spēlētājam ir abas sākotnējās grauzdiņa un svinību ieskaites un aktieris vairs nav pieejams, atgriešanās kamerā drīkst atjaunot cīņu bez jaunas ieskaites. Padošanās joprojām jāpanāk cīņā.

Privātā datubāzē divreiz piemērota migrācija. `NativeHonoringSuccess.cpp` ar oriģinālo kļūdaino nosacījumu abām frakcijām apstiprināja, ka aktīvs uzdevums neiegūst pogu. Salabotajā izpildē cilvēks un nemirušais pieņēma uzdevumu pie Jorach, lietoja klienta burvestības paketi un saņēma atlīdzību pēc Vanesas padošanās. Pārbaude aptvēra sveša spēlētāja redzamību, atkārtotu apgabala pārbaudi, attālināšanos, īslaicīgā aktiera zaudēšanu pēc svinību ieskaites un padošanos pēc spēlētāja vai īpašniekam piesaistīta mājdzīvnieka viena trieciena. Atkārtošanai paredzēts `Test-QuestObjectLootNative.ps1 -HonoringSuccess` ar privāto konfigurāciju. Abiem pēdējiem mēģinājumiem bija izejas kods 0 un tukšs `stderr`. Pārbaudēs neradās jaunu avāriju, DB kļūdu, servera brīdinājumu vai kļūdu.

Kanoniskajā `build-extractors/bin/Release` nomainīts tikai `worldserver.exe` un tā linkera karte. Pārbaudītā `worldserver.exe` SHA-256 ir `E886E779F216131355B29EB761FB850333375835811E8A2D2971F5332330B1FE`. Pārbaudīti faktiskie `Player.obj`, `Map.obj`, `MapScripts.obj` un `Spell.obj` linkera ieraksti un aizsargāto runtime failu summas. Pēc binārā faila pārbaudes atjauninātāja mapē ievietota migrācija `2026_12_05_08_honoring_success_toast.sql` ar SHA-1 `8B7FD17B5C1F28B83DDA71E2E66AF1C24F3C8E59`. Izvietošanas laikā abi spēles serveri bija apturēti.

Pēc Wampserver MySQL palaišanas darba atjauninātājs ielādēja migrāciju ar paredzēto SHA-1 un stāvokli `RELEASED`. Tikai lasāmā darba datubāzes pārbaude apstiprināja salaboto 210531 apgabala ierakstu. Kopīgais kontrolstarts un pagaidu būvju tīrīšana dokumentēta [90.–100. līmeņa auditā](level-90-100-quests-2026-12-04.md#darba-servera-pārbaude-5-decembrī). Klientā vēl jāpārbauda grauzdiņa pogas attēlojums, audio, cīņas norise un atgriešanās pēc īstas izlogošanās.

Arhīvā `fixed/2026-12-05-honoring-success/` saglabāti un pēc SHA-256 pārbaudīti 52 pārbaudes un izvietošanas diagnostikas faili. Arhīva manifesta SHA-256 ir `AF6950BFCB9CDAF1B37FD8E5F9178F2107660FFC52240F09726B71273F1DDC3E`.

## 15. decembra klienta pārbaude

Spēlētājs sasniedza Vanesas padošanos, bet sarunas izvēlnē pie Jorach jautājuma zīme bija pelēka, lai gan virs NPC tā bija oranža. Darba datubāzē 40950 bija `COMPLETE`, un bija ieskaitīti īstie 106265, 106257 un 102534 mērķi. Trūka slēptā mērķa 106260 *Able to Raise Glass*. 26972 datu burvestības 210520 sākotnējais efekts 90 piešķir tieši šo ieskaiti, bet 210531 nodrošina grauzdiņa pogu.

Kad atbilstošajam aktīvajam kvestam kamerā ir 210531, serveris piešķir 106260 vienreiz ar parasto personīgo mērķa ieskaiti. Ja agrākā spēles versijā visi pārējie mērķi pabeigti, saruna ar īsto Jorach kamerā atjauno vienīgi slēpto skaitītāju. Tādējādi esošajam tēlam nav jāatkārto cīņa. Parastā atlīdzības pārbaude joprojām izmanto pabeigtā kvesta statusu un nodošanu.

Kompilēts `Player.cpp`, pārbaudīts gala arhīva ieraksts, saites karte un darba `worldserver.exe` SHA-256 `46D21F161FE3E569F62C5C2D26839A5B8D450E7B051677A410AB12A8E08957A1`. Avāriju mapē pirms lietotāja starta nebija ziņojumu. Šoreiz atsevišķa zonde netika palaista. Ieskaites atjaunošana, ikonas krāsa un faktiska nodošana pēc jaunā starta vēl jāpārbauda klientā.

Pēc lietotāja starta spēlētājs attēlā apstiprināja oranžu jautājuma zīmi Jorach sarunas izvēlnē un *Ready for turn-in* kvesta sekotājā. Darba datubāzē 40950 tika nolasīts atlīdzināto kvestu sarakstā. Tas apstiprina gan attēlojumu, gan faktisko nodošanu jau iesāktam kvestam.

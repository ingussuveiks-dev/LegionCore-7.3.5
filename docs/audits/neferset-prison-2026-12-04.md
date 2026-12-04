# Neferset Prison 27707

Tanotep piedāvā *Neferset Prison* pēc 27632. Gūstekņa 46425 sākotnējam novietojumam 191290 trūka atlīdzības NPC karoga. Iepriekšējais SmartAI atjaunoja tikai dialoga karogu un meklēja tuvāko spēlētāju, kad saņēma ziņu par kapteini. Tas varēja piešķirt cita spēlētāja glābšanas ieskaiti.

Sākotnējā dialoga izvēle sāk personīgu glābšanu. Katram no pirmajiem diviem viļņiem jāpieveic divi Enforcer. Tikai pēc abu viļņu nāvēm parādās Captain. Pēc viņa faktiskās nāves ieskaita glābējam un tiesīgajiem grupas dalībniekiem. Grupas ieskaitē ievēro spēlētāja pieņemto kvestu un attālumu. Gūsteknis atbalsta tuvāko cīņu, pieņem atlīdzību pēc glābšanas, un Tanotep piedāvā *The Pit of Scales* 27738. Migrācija saglabā nesaistīto Enforcer un Captain SmartAI darbību.

Alianses un Ordas servera regresijas izmantoja tīkla pakas dialogam, pamešanai un atlīdzībai, kā arī īstus bojājumus un nāves visos trīs viļņos. Pārbaudīti abi dienesta vietā esošie grupas biedri, atkārtota pieņemšana, atkārtota dialoga izvēle, neiesaistīts tuvumā esošs spēlētājs, nesaistīts publiskā kapteiņa nāves gadījums un Ordas mājdzīvnieka pēdējais trieciens. Abās regresijās gūsteknis pieņēma atlīdzību, un Tanotep piedāvāja 27738. Atkārtošanas slēdži ir `-NefersetPrison` un `-NefersetPrisonHorde` skriptā `Test-QuestObjectLootNative.ps1`.

Pārbaudīto gūstekņa un Scout-o-Meter datu izdrukas SHA-256 ir `78D5894C36DE6FBF22E5868441F60128425B3886B202EDDC3BA1E1160E670159`. Divas abu migrāciju atkārtotas palaišanas saglabāja identiskus ierakstus. Abas frakciju regresijas tika atkārtotas, sasaistot tās ar kopīgās būves bibliotēkām. Pārbaužu laikā nebija jaunu servera brīdinājumu, kļūdu, avāriju, `stderr` vai `DBErrors.log` ierakstu.

Darba migrācija ir `RELEASED` ar kanoniskā ielādētāja SHA-1 `CE8AC915DEFE876D693C6002CBBFB459C44FC370`. Darba datos pārbaudīti gūstekņa karogi, trīs skriptu piesaistes un saglabātā publiskā Captain darbība. Kanoniskās `worldserver.exe` SHA-256 ir `9F72964772F059BFD230F57147D38FAD5205271372C41F32633580E3FE799FF5`. Linkera kartē pārbaudīts `zone_uldum.obj` un atbilstošie abi skripti. Kontrolstarts sasniedza gatavību un noslēdzās ar izejas kodu 0 bez jauniem brīdinājumiem, kļūdām vai avārijām. [Kopīgās būves arhīvs un tīrīšana](domination-point-scout-o-meters-2026-12-04.md)

Faktiskā pārvietošanās un cīņas izjūta ar diviem klientiem vēl jāpārbauda spēlē. [Vēsturiskais Uldum maršruts](https://www.wow-pro.com/source-code-uldum-neutral/)

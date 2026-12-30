# We Don’t Need No Library Card

Darba servera datubāzē pārbaudīts, ka kvests `39000` prasa 33 *Tomes of Chaos* `127115`. Parastajiem desmit bosu avotiem un īpašajiem avotiem pārbaudīti kvesta laupījuma ieraksti. Darba būvējuma binārās pārbaudes izgāja līķu laupījumam, *Hellfire Assault*, *Hellfire High Council* un Socrethar. Visi pieci saistītie labojumi ir `RELEASED`.

| Avots | Boss vai lāde |
| --- | --- |
| Desmit bosu līķi | Fel Lord Zakuun, Gorefiend, Tyrant Velhari, Iron Reaver, Shadow-Lord Iskar, Kilrogg Deadeye, Kormrok, Archimonde, Mannoroth un Xhul’horac |
| Hellfire Assault | Lāde `243309` pēc vārtu iznīcināšanas |
| Hellfire High Council | Pēdējā kritušā padomes locekļa līķis |
| Socrethar the Eternal | Lāde `243568` pēc dvēseles sakāves |

Katram tiesīgam reida dalībniekam serveris dod vienu 80% izlozi uz katru sastapšanos nedēļā, kopīgu visiem četriem grūtības režīmiem. Dalība pirmajā uzvarā izlieto šo iespēju arī tad, ja grāmata neizkrīt vai kvestu pieņem vēlāk. Izlozē iegūtu priekšmetu var savākt pēc vietas atbrīvošanas somās.

Visiem desmit bosu līķiem pārbaudītas īstās nāves un laupījuma apstrāde Normal, Heroic, Mythic un Raid Finder režīmos. Gorefiend pēdējo sitienu deva pets. Laupījums tika piešķirts tiesīgajiem reida dalībniekiem, pilnas somas saglabāja izlozē iegūtu grāmatu, un 33. saņemtā grāmata pabeidza kvesta mērķi. Vēls kvesta pieņēmējs saglabāja sākotnējo nedēļas ierobežojumu pēc ierakstu nolasīšanas ar parasto pieslēgšanās vaicājumu. Citas grūtības bosu nāve sekundi pirms atiestatīšanas papildu izlozi nedeva. Tieši atiestatīšanas brīdī jauna bosu nāve reģistrēja nākamās nedēļas izlozi, un jaunie ieraksti pēc saglabāšanas un nolasīšanas bija spēkā visiem desmit bosiem katrā režīmā. Datubāzē pārbaudīti 80 abu nedēļu ieraksti šiem četriem testa dalībniekiem. Laiku mainīja tikai izolētajā pārbaudē.

*Hellfire Assault* un Socrethar lāžu testos visos četros reida režīmos notika īsta priekšmeta izņemšana. Dalībnieks ar citas grūtības nedēļas ierakstu jaunu grāmatu nesaņēma. Socrethar pirmajā Heroic mēģinājumā abas tiesīgās izlozes bija tukšas, un jaunā testa reizē viens dalībnieks izņēma grāmatu. *High Council* pārbaudītas visas sešas padomes locekļu nāves secības, aptverot četrus režīmus. Tikai pēdējais līķis deva izlozi, un atkārtota uzvara citā grūtībā otru nedēļas izlozi nedeva.

Pirmajai līķu pārbaudei trūka divu *Hellfire Assault* skriptu piesaistes izolētajā datu kopijā. Atkārtotā pārbaude tās ielādēja. Pirmajā datubāzes nolasīšanā daļa jaunās nedēļas ierakstu vēl nebija saglabāti, tāpēc pārbaude tagad izsauc parasto saglabāšanu un pēc tam pārlasa ierakstus. Abas sākotnējās kļūmes saglabātas arhīvā. Vecajā testa kopijā izņemtas 114 vēsturiskās grāmatu izložu rindas un 98 reida pretinieku atdzimšanas ieraksti. Pēc pārbaudēm iztīrītas jaunās rindas. Spēles klientā vēl jāpārbauda laupījuma logs, izlozes attēlojums un pilna atkārtota pieslēgšanās.

Sekmīgie izolētie testi, to datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Sekmīgajās pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-tome-recheck` pārbaudītas 218 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `4C86B4C3BCC1AA64005BFAD004C37B39C5B21324C178A5E954CF754E9C7CB0E0`. Izdzēsti 12 testa būves faili, kopā 268 979 965 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `8C9DBB4F28103DAD05FC6C199B071BDDBDADAF0AC6B9856EFB1FE22271F291C2`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.

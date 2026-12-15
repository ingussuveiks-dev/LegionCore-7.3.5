# Burvestību atiestatīšana pēc 100. līmeņa uzlabojuma

14. decembra avārijā kuģa kartē 1557 ielogošanās apstrāde izsauca `Player::resetSpells`. Avārijas izmetne un atbilstošā darba būves saišu karte novieto piekļuves izņēmumu šīs funkcijas sākotnējā burvestību iterācijā. `removeSpell` drīkst izdzēst tikko iemācītu ierakstu un tā atkarības. Vecais cikls pēc dzēšanas turpināja izmantot to pašu iteratoru. Steka izsekojumā ir ielogošanās apstrāde. Talantu logs tika atvērts tajā pašā laikā. Iepriekšējs 60. līmenis dod papildu apgūtas burvestības un var atklāt kļūdu arī šajā ceļā.

Atiestatīšana atlasa burvestību ID pirms saraksta mainīšanas. Profesiju, jāšanas un ģildes burvestību atlases noteikumi un parastā atkārtotās apgūšanas secība saglabāti. Atiestatīšanas prasība atmiņā tiek noņemta pēc apgūšanas, un saglabāšanas cikls to raksta kopā ar burvestību stāvokli. Kuģa apmācības filtrs paliek tajā pašā ceļā.

Kontrolētajā pārbaudē izpildīts aktuālais `Player::resetSpells` kods ar pārbaudītiem MSVC iteratoriem, dzēšot arī atkarīgo ierakstu. Pārbaudīta profesiju, jāšanas un ģildes spēju saglabāšana, secīga apgūšana un atkārtojums pēc pārtrauktas apgūšanas. Atjaunotajā darba Release izpildfailā saišu karte identificē jauno `Player.obj`. Abi darba serveri sasniedza gatavību un korekti beidza pārbaudi ar kodu 0. Pēc pārbaudēm nebija jaunu servera diagnostikas rindu, avāriju vai papildinājumu `DBErrors.log`.

Avārijas dēļ viena saglabāta šamaņa burvestību atiestatīšanas atzīme jau bija nodzēsta. Apturētā serverī ar mērķētu, pārbaudītu transakciju atjaunota tikai šī atzīme. Datu bāzes pārbaude apstiprināja saglabāto kuģa atrašanās vietu un specializāciju. Oriģinālā avārijas izmetne un steks paliek aktīvajā `Crashes` mapē līdz ielogošanās pārbaudei. Cilvēka pārbaudei klientā paliek kuģa ielāde, talantu logs un parasto burvestību parādīšanās uz salas.

## Spēlētāja pārbaude 15. decembrī

Spēlētājs apstiprināja, ka šamanis vairs neizraisa avāriju, un attēlos redzama gan kuģa sākuma apmācība, gan vēlāk sasniegtais *Ribbit, Ribbit*. Darba worldserver darbojās no kanoniskās Release mapes ar labojumu `ea699b3be`. Neparādījās jauni avāriju faili, un `DBErrors.log` saglabāja 15 374 baitus. Pārbaude apstiprina šo šamaņa ielogošanos un pāriešanu līdz *Hex* posmam. Atkārtota talantu loga pārbaude un parasto burvestību parādīšanās uz salas vēl jāapstiprina.

Divi 14. decembra faili pēc kopiju SHA-256 pārbaudes pārvietoti no aktīvās `Crashes` mapes uz `build-extractors/bin/Release/fixed/2026-12-15-shaman-boost-client-login/`. Katra faila kontrolsumma pirms noņemšanas pārbaudīta vēlreiz. Arhīva `manifest.json` SHA-256 ir `6FF7AC951968F09DD345E94C97C7F36551EABB4064EBCC17578E9C0D6CD4945B`. Darbojošā servera žurnāli saglabāti.

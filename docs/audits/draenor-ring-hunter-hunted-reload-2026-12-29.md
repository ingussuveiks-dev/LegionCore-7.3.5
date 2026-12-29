# Hunter: Hunted (36006) saglabātais progress

Iepriekšējā būvē serveris pieļāva atlīdzību, ja kvesta žurnālā bija saglabāts `COMPLETE` statuss un trūka kāda no pieciem vajāšanas mērķiem. Pārbaudē ar izolētu tēlu datubāzi katrs no pieciem atsevišķi izlaistajiem mērķiem atkārtoja šo kļūdu.

Pēc mērķu ielādes serveris maina šādu ierakstu uz `INCOMPLETE` un noņem kvesta žurnāla pabeigšanas atzīmi. Atlīdzības pārbaude pie Kordanas dara to pašu, ja kļūdainais statuss ir aktīvā sesijā. Saglabātie mērķi paliek, un spēlētājs atsāk vajāšanu no pirmā trūkstošā posma. Atgriešanās aina pie Kordanas sākas pēc visu piecu mērķu izpildes.

Pasaules datubāzes nolasījums apstiprināja piecus mērķus `84938`–`84942` ar nepieciešamo skaitu `1`, vajāšanas burvestību sasaistes, Kordanas piedāvājumu un nodošanu, ainas `879` pakotni `1032` un tai sekojošo kvestu `36007`. Datu migrācija nebija vajadzīga.

## Servera pārbaudes

- Pārbaudīti seši saglabāti stāvokļi ar parastajiem kvesta ielādes vaicājumiem. Labotā būve atjaunoja visus piecus nepilnīgos ierakstus, saglabāja kvestu ar pilnu ieskaiti un ļāva turpināt agrāko trūkstošo pēdu vai cīņu, kad vēlāka ieskaite jau bija saglabāta.
- Ar īsto atlīdzības paketi pārbaudīts, ka Kordana noraida priekšlaicīgu nodošanu un saglabā jau atrastās pēdas. Abas frakcijas pēc vajāšanas, spēlētāja vai peta izraisītas Garonas padošanās un rūnas lietošanas nodeva kvestu Kordanai un pieņēma *Touch of the Kirin-Tor*. Pārbaudīta arī atkārtota pieslēgšanās pie sagūstāmās Garonas, alas jumta nošķiršana un privātā cīņa grupā.
- Tajā pašā gala būvē atkārtoti pārbaudīta *The Scrying Game* ainas ieskaite, nodošana Kordanai un *Hunter: Hunted* pieņemšana abām frakcijām. Visi trīs testi beidzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa tēlu dati iztīrīti, un izolētā MariaDB beidza darbu ar kodu `0`.

Spēles klientā vēl jāpārbauda pēdu redzamība, Garonas kustība, ainas attēls un skaņa.

## Izvietošana un tīrīšana

Gala saitē izmantoti pārbūvēti `Player.obj` un `zone_talador.obj`. Izvietotajā binārajā failā pārbaudīti visi pieci mērķi un to pārbaudes ielādes, atlīdzības un Kordanas ainas ceļā. Kanoniskā `worldserver.exe` SHA-256 ir `42C3D54853AC35CD222F6C4833E7E1741DA75378DB66B246FC139682F4FDCA83`. Serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jauniem diagnostikas ierakstiem. Esošais jauktais `DBErrors.log` saglabāts.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-29-hunter-hunted-recovery/` saglabāti 104 diagnostikas faili ar pārbaudītām kontrolsummām. Noņemti 12 pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 559 665 491 baitu. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie gala saites faili. Diagnostikas manifesta SHA-256 ir `499F3C892BCECAF8F1E7FBAABFF74382D1C33F1FD7DC25A1574CD053AC41D73E`. Dzēsto failu manifesta SHA-256 ir `C32B98FA307931ED53C2E943E0303763FAA0BB7EC8F33287048D9B76D99345AC`.

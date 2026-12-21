# Lost Isles — Blastshadow dvēseles akmens pie līķa

Pirms labojuma pēc Blastshadow nāves raktuvēs palika tikai jau izvietotās lādes. Izolētā serverī no līķa izpildītā 7.3.5 burvestība `73703` izsauca paredzēto akmens lādi `202574` uz 30 sekundēm. Arī atsauces ierakstā spēlētājs paņem akmeni no objekta pie abiem līķiem un pēc tam izlieto to uz Blastshadow līķa. [Izspēles ieraksts no akmens paņemšanas](https://www.youtube.com/watch?v=EvFqhnpYrYY&t=69s)

Labojums palaiž `73703` pēc viena no abiem raktuvēs izvietotajiem Blastshadow nāves gadījumiem. Izsaukums izmanto burvestības mērķa vietu un 30 sekunžu termiņu. Spēlētājs ar aktīvu kvestu un tiesībām uz konkrēto laupījumu saņem savai kvesta pieņemšanai piesaistītu lādi. Tuvumā esošie tiesīgie grupas biedri katrs atver savu lādi. Akmens jāpaņem ar parasto laupījuma darbību un jāizlieto uz īstā Blastshadow līķa. Vēsturiskajos TDB 735.00 datos ir arī stacionāri šīs lādes ieraksti. Darba serverī joprojām pieejama akmens paņemšana no esošajām lādēm un aktieru līķiem.

## Servera pārbaudes

- Pēc peta pēdējā sitiena pie Blastshadow līķa parādījās viena lāde. Citam spēlētājam ar to pašu kvestu tās slēdzene nedarbojās, un viņam lāde neveidoja šķērsli. Atkārtots izsaukums tam pašam spēlētājam otru lādi neradīja.
- Grupas pārbaudē abi tiesīgie spēlētāji saņēma katrs savu lādi. Viens spēlētājs varēja paņemt savu akmeni, kamēr otrs joprojām varēja atvērt savu lādi. Atmetot kvestu, pazuda tieši tā spēlētāja lāde, kura kvesta mēģinājums tika atcelts.
- Pēc 30 sekundēm neatvērtā izsauktā lāde pazuda, un kvests palika aktīvs. Spēlētājs varēja paņemt akmeni no sākotnējās stacionārās lādes un turpināt kvestu.
- Lāde atvērās ar sākotnējo slēdzenes burvestību un izsniedza akmeni ar parasto laupījuma pieprasījumu. Pēc akmens izlietošanas Greely pieņēma kvesta nodošanu. [Servera regresija](../../tools/tests/NativeLostIslesSoulstoneObject.cpp)
- Izgāja atkārtotās dvēseles akmens grupas ieskaites un raktuvju pārejas pārbaudes, 53 kataloga testi un Release sasaistes pārbaudes. Darba serveris ielādēja migrāciju, sasniedza gatavību un korekti izslēdzās bez jaunām avārijām, brīdinājumiem vai datubāzes kļūdām.
- Mapē `build-extractors/bin/Release/fixed/2026-12-21-lost-isles-soulstone-object` saglabāti 264 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. No 14 pabeigto testbūvju un vecākās atkāpšanās kopijas failiem atbrīvoti 562 337 523 baiti.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda akmens redzamība pie līķa, paņemšanas animācija, kursorā redzamā slēdzene un skats diviem grupas biedriem. Atsauces ieraksts rāda paņemšanu un izlietošanu. Grupas un atmešanas pārbaudes izpildītas serverī.

# Lost Isles — Blastshadow un Delicia

Gallywix raktuvēs ir divi Blastshadow un Delicia pāri. Pirms labojuma servera pārbaudē Blastshadow iesaistījās cīņā, bet blakus esošā Delicia nepievienojās un pēc viņa nāves palika dzīva. Atsauces ierakstā abi iesaistās cīņā ap 56. sekundi. 58. sekundē redzams Blastshadow līķis un Delicia pēdējā replika. Ap 59. sekundi Delicia jau redzama kā līķis. Izpētei atlasīti kadri visā 88 sekunžu ierakstā, ar biežākiem kadriem cīņas laikā. [2017. gada izspēles ieraksts](https://www.youtube.com/watch?v=EvFqhnpYrYY&t=55s)

Labojums sasaista Blastshadow `242607` ar Delicia `242608` un Blastshadow `242657` ar Delicia `242656`. Abi izmanto parasto cīņas mērķa pārbaudi. Kad Blastshadow mirst, viņa pāra Delicia iziet parasto nāves apstrādi un atstāj līķi. Ja Delicia jau mirusi, viņas līķis saglabā savu sākotnējo termiņu. Ielādētajām kaujas un nāves replikām izmantoti 7.3.5 `BroadcastText` ieraksti `39341` un `39297`.

## Servera pārbaudes

- Pārbaudīta abu aktieru iesaistīšanās cīņā, uzbrūkot jebkuram no tiem, kā arī peta pēdējais sitiens un Blastshadow nogalināšana vienā sitienā. Otrs pāris palika dzīvs un neiesaistījās cīņā.
- Kad spēlētājs vispirms nogalināja Delicia, viņš ar parasto laupījuma darbību ieguva dvēseles akmeni. Mēģinājums to izmantot uz vēl dzīva Blastshadow atstāja akmeni somā. Pēc Blastshadow nāves spēlētājs izlietoja akmeni uz viņa līķa un nodeva kvestu pie Greely. [Servera regresija](../../tools/tests/NativeLostIslesDelicia.cpp)
- Atkārtoti izgāja dvēseles akmens grupas ieskaites un raktuvju pārejas pārbaudes, kā arī 53 kataloga testi. Pirmajā Delicia laupījuma mēģinājumā privātajā kopijā trūka darba servera rindas `39195/52481`. Pēc tās ielādes spēlētājs saņēma akmeni un atkārtotajā pārbaudē neradās jaunu datubāzes kļūdu.
- Ar uzstādīto izpildfailu un migrāciju kanoniskais serveris startēja un korekti izslēdzās bez jaunām avārijām, brīdinājumiem vai DBErrors ierakstiem. Darba datos nolasītas abu aktieru skripta sasaistes, abas Delicia replikas un abu aktieru dvēseles akmens laupījuma rindas.
- Mapē `build-extractors/bin/Release/fixed/2026-12-21-lost-isles-delicia` saglabāti 210 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. Dzēsti 14 pagaidu būvju un vecākās atkāpšanās kopijas faili, atbrīvojot 562 169 263 baitus.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda abu aktieru iesaistīšanās cīņā, replikas, līķu attēlojums un pāra atjaunošanās. Dvēseles akmens lādes parādīšanās pēc Blastshadow nāves serverī pārbaudīta atsevišķi. [Dvēseles akmens lādes audits](lost-isles-soulstone-object-2026-12-21.md)

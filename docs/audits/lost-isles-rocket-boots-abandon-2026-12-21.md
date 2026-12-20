# Lost Isles — Zombies vs. Super Booster Rocket Boots (24942)

## Labojums

Pirms labojuma atteikšanās no kvesta aizvāca aizdoto priekšmetu 52013 no somas. Spēlētājs palika izsauktajos zābakos 38802, un bojājumu aura 72885 turpināja darboties.

Zābaku skripts piesaista braucienu izsaucējam un viņa konkrētajam kvesta mēģinājumam. Kad spēlētājs atsakās no kvesta, izkāpj vai zaudē tiesības izmantot zābakus, serveris aizvāc veco transportlīdzekli. Izsēdināšana atjauno parasto spēlētāja vadību un noņem auru. Derīga brauciena laikā sākotnējais priekšmets turpina izmantot burvestības 72891 un 72889, sēdvietu 0 un auras 72885 bojājumu burvestību 72886.

## Servera pārbaudes

- Pirmslabojuma pārbaude Oostan zonā 4900 ar sākotnējo priekšmetu iesēdināja spēlētāju zābakos un ar auru uzveica Goblin Zombie 38753. Kvesta atteikšana izņēma priekšmetu, bet atstāja spēlētāju sēdvietā ar aktīvu auru.
- Pēc labojuma ta pati darbība atjaunoja spēlētāja vadību un aizvāca auru un vecos zābakus. Pēc atkārtotas pieņemšanas Coach Crosscheck izsniedza jaunus zābakus ar nulles progresu. Ar tiem spēlētājs uzveica citu sākotnējā izvietojuma zombiju un saņēma ieskaiti. Parasta izkāpšana noņēma auru.
- Pārbaudes izmantoja servera priekšmeta lietošanas, transportlīdzekļa, auras un nāves apstrādi. Pirmajos mēģinājumos pārbaudes videi bija vecas skriptu sasaistes un zābaki tika lietoti ārpus atļautās zonas. Tie ir saglabāti atsevišķi no atkārtotajām veiksmīgajām pārbaudēm.
- Pārbaudījām, ka jaunais zābaku skripts ir sasaistīts kanoniskajā worldserver.exe. Kanoniskais serveris startēja un korekti beidza darbu ar kodu 0. Visas 53 kataloga pārbaudes izgāja, un pēc galīgajām pārbaudēm nebija jaunu servera brīdinājumu, avāriju vai datubāzes kļūdu.
- Mapē build-extractors/bin/Release/fixed/2026-12-21-lost-isles-volcano saglabāts SHA-256 pārbaudīts 241 diagnostikas faila arhīvs. Noņemti deviņi pagaidu būvju un vecākās atkāpšanās kopijas faili, atbrīvojot 492 052 599 baitus.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda zābaku vadība, pilnais 50 zombiju gājiens, atteikšanās brauciena laikā, atkārtota pieņemšana un atkārtota pieslēgšanās.

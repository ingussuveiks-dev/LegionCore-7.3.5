# 1.–100. līmeņa kvestu ieskaites audits

Darba MySQL pasaules un hotfix dati nolasīti tikai lasīšanas režīmā. Vienā un tajā pašā datu eksportā katalogs aptvēra 23 748 ierakstus, no tiem 22 105 ieslēgtus kvestus. Pirms labojuma katalogs neizsekoja divus jau serverī pārbaudītus maršrutus, kuros ieskaiti piešķir sasaistīts servera skripts.

- **Cooking the Books (39003).** Katalogs pārbauda abus Zangarras trigerus, privātās Cordana un grāmatu piesaistes, dialoga apstrādi un *Felblind* 186481 personīgās ieskaites efektu. Atsevišķi uzrādīti ierašanās 94052, grāmatu nodošanas 94053 un konfrontācijas 94054 ceļi. [Abu frakciju servera pārbaude](draenor-cooking-the-books-recheck-2026-12-30.md)
- **Mo’ Better Shredder (27622).** Katalogs pārbauda desmit izvietotos vrakus, signāla 85897 piesaisti ar aktīva kvesta nosacījumu, oriģinālo inženiera izsaukumu un sasaistīto aizstāvēšanas skriptu. Atsevišķi uzrādīta atrašanas 46108 un pabeigtas aizstāvēšanas 46109 ieskaite. [Servera pārbaude līdz atlīdzībai](mo-better-shredder-2026-12-17.md)

Salīdzinājumā mainījās tikai šie divi kvestu ieraksti. Neizsekotie aktieru vai ieskaites ceļi samazinājās no 1 013 līdz 1 011. Izgāja visas 67 kataloga pārbaudes, arī piecas jaunas pārbaudes abiem maršrutiem. Katalogs pārbaudīja darba izpildfaila un saišu kartes atbilstību. Atsevišķā binārā pārbaude apstiprināja arī Wrathion pārlidojuma sasaisti. Darba izpildfaila SHA-256 ir `FD80E1381B10BFDCFF269E1DECDB1A0346F295BC7F470DE193010407A76E4E78`.

Šajā kārtā labots audita rīks, tāpēc pārbaudes izmantoja esošo izvietoto būvi un agrāko servera izspēļu pierādījumus. Pirmajā kataloga izsaukumā iebūvētajam Python trūka moduļu ceļa. Pirmajā binārajā pārbaudē izsaukumam trūka Release mapes argumenta. Abi izsaukumi pēc precizēšanas beidzās ar izejas kodu 0. Darba avāriju inventārs un servera žurnāli pārbaudēs nemainījās. Lokālajā arhīvā `build-extractors/bin/Release/fixed/2026-12-30-level-quest-credit-catalog` salīdzinātas 32 diagnostikas datņu kontrolsummas. `diagnostics-manifest.csv` SHA-256 ir `DB0C041BA695F6CAF90C6803FDEFBF0D9E1149ED021D6ED3ED8FC4BF04455FE5`.

Atvērtas paliek abu kvestu klienta ainas un vizuālie efekti, kā arī *Mo’ Better Shredder* priekšgājēju piedāvājumu secība. [Wrathion klienta pārbaudes](draenor-wrathion-zangarra-flyover-2026-12-30.md)

Turpinājumā *Mo’ Better Shredder* priekšgājēju secība un Ordas izlūkošanas ieskaite salabota un pārbaudīta serverī. [Twilight Shores audits](twilight-shore-predecessors-2026-12-30.md)

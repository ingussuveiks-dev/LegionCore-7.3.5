# Veco testu būvju tīrīšana

No 20 pabeigtu pārbaužu grupu pagaidu atkāpšanās mapēm un trim aizstātām Kezan un Lost Isles atkāpšanās kopijām izņemts 51 būves fails. Kopā atbrīvoti 14 132 341 632 baiti jeb 13,16 GiB. Dzēsti uzskaitīti izpildfaili, saišu kartes un būves bibliotēkas pēc absolūto ceļu pārbaudes. Katram failam pirms dzēšanas fiksēts izmērs un SHA‑256, un pēc tam apstiprināts, ka fails vairs nepastāv.

Pirms un pēc tīrīšanas sakrita 186 aizsargāto failu kontrolsummas. Tajos ietilpst aktīvie saistīšanas ievadi, abu spēles serveru izpildfaili un konfigurācijas, darba saišu karte, jauktais `DBErrors.log` un divi jaunākie atkāpšanās pāri pirms *Necessary Roughness* un *Infrared*. Datubāzu kopijas, testu avoti un diagnostikas arhīvi ir saglabāti. Darbs veikts bez darbojoša spēles servera vai kompilācijas procesa. Pēc tīrīšanas kanoniskajā `Crashes` mapē bija 0 failu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-21-superseded-audit-builds/superseded-audit-builds-deleted-2026-12-21.jsonl`. Tā SHA‑256 ir `3C925C563C5485E56AAD78AB7CB64755F8F7BFC4CF6655374D31A0D7F6CE1875`.

Pēc *The Imposter* abu āķu izvietošanas dzēstas arī četras aizstātas atkāpšanās kopijas pirms *Trial of Shadow*, Waruk kalēja ķēdes un abiem Tormmok labojumiem. Dzēsti astoņi faili ar 722 339 610 baitiem. Pirms dzēšanas pārbaudītas 1017 diagnostikas datņu kontrolsummas četros attiecīgajos arhīvos un visu četru labojumu esamība `origin/main`. Saglabātas divas jaunākās atkāpšanās kopijas pirms *The Imposter* un Dar’gud pēcnāves sarunas labojuma.

Pēc dzēšanas pārbaudītas darba bināru, saišu kartes, konfigurāciju, jauktā `DBErrors.log` un abu paturēto atkāpšanās kopiju kontrolsummas. `Crashes` mapē bija 0 failu. Dzēsto failu manifests ir `build-extractors/bin/Release/fixed/2026-12-21-superseded-quest-rollbacks/deleted-build-files.json` ar SHA-256 `FDEA77682E864882B907CCA090DD4A10FD6870BC292B163BE6B43A20D6105E37`.

## Draenor 11.–13. decembra atkāpšanās būves

No astoņām aizstātām Draenor atkāpšanās mapēm izņemti 24 būves faili ar 3 458 708 664 baitiem. C diska izmērītā brīvā vieta pieauga par 3 458 740 224 baitiem jeb 3,22 GiB. Pārbaudīti publicētie audita komiti un 1 977 diagnostikas faili septiņos arhīvos. Dzēsti tikai uzskaitītie izpildfaili, saišu kartes un būves bibliotēkas.

Pirms un pēc dzēšanas sakrita 211 aizsargāto failu kontrolsummas. Pārbaudīti faktiskie linkera ievadi, abu darba serveru binārie faili un konfigurācija, jauktais `DBErrors.log` un divas jaunākās *The Imposter* atkāpšanās kopijas. Paturēti testu avoti, datubāzu kopijas un diagnostika. Tīrīšanas laikā abi spēles serveri bija apturēti, un kanoniskajā `Crashes` mapē bija 0 failu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-21-retired-draenor-rollbacks/deleted-build-files.jsonl`. Tā SHA-256 ir `465EB48DCEB3FD6EFB934422D5EAD0676802E7AFD0D394A7D2403A55DB79D69E`.

## 16. decembra testu būvju tīrīšana

22. decembrī noņēmu 15 failus ar kopējo apjomu 597 686 535 baiti. Tie bija pabeigto Riko, Rell un Ravenholdt kurjera testu izpildfaili, objekti, simboli un saišu kartes, kā arī trīs aizstāti Paw’don un White Tiger izpildfaili. Izmērītā brīvā vieta C diskā pieauga par 597 700 608 baitiem.

Arhivēju 84 testu diagnostikas datnes un pārbaudīju 48 iepriekšējā Paw’don arhīva kontrolsummas. Riko, Rell un kurjera labotajiem testiem bija izejas kods 0 un tīra noslēguma diagnostika. Tīrīšanas laikā serveri un kompilācija nedarbojās. Pēc tās sakrita 197 aizsargāto failu kontrolsummas, tostarp darba serveriem, to konfigurācijām, gala saites ievadēm, abām jaunākajām atjaunošanas kopijām un pašreizējām Netherstorm testa būvēm. Kanoniskajā avāriju mapē bija 0 failu.

Lokālais arhīvs ir `build-extractors/bin/Release/fixed/2026-12-22-retired-december-16-probes/`. Dzēšanas manifesta SHA-256 ir `66AF12C3AF800D07384F40A9BE53EA5B6BF5F7472237D89765B2F93BBBCFBE4A`. Diagnostikas manifesta SHA-256 ir `4BEF91D9FA83975E1DFC98E617E7EE9A52971EA412C310669206D47E3449DE8E`.

## 22. decembra aizstāto būvju tīrīšana

No septiņām mapēm izņemti 19 aizstāti būves faili ar kopējo apjomu 3 714 765 629 baiti. Tie bija Draenor kroga viesu, Larthogg un Slippery Stormrays, Wardens, Karg, Kingslayers un *The Imposter* agrākie būvju faili. Izmērītā brīvā vieta diskā pieauga par 3 714 793 472 baitiem jeb 3,46 GiB.

Pirms dzēšanas pārbaudīta labojumu esamība `origin/main`. Pirms un pēc tīrīšanas sakrita 218 aizsargāto būves un darba vides failu un 912 arhivēto diagnostikas datņu un manifestu SHA-256 kontrolsummas. Saglabāti abu darba serveru binārie faili un konfigurācija, jauktais `DBErrors.log`, aktuālās Netherstorm testu būves un divi jaunākie pieejamie atjaunošanas pāri pirms Protectorate Demolitionist un *The Imposter* patruļas labojumiem. Divas Shattrath bibliotēkas joprojām ir aktuālās gala sasaistes ievades. Serveri un kompilācija tīrīšanas laikā nedarbojās, un darba avāriju mapē bija 0 failu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-22-retired-verified-quest-builds/deleted-build-files.jsonl`. Tā SHA-256 ir `49A8322FA37242CA1F4949F57740CCF37BF2D6C074EC09C1E9C53CB915940045`.

## 9. decembra atkāpšanās būves

23. decembrī noņemtas trīs aizstātas atkāpšanās būves pirms Travard atgriešanās, Jotun padošanās un Oro ierašanās labojumiem. Dzēsti deviņi izpildfaili, saišu kartes un bibliotēkas ar kopējo apjomu 1 660 427 937 baiti. Pārbaudīta labojumu esamība `origin/main` komitos `9af3fa320`, `41cd20feb` un `48b7a65ce`.

Pārbaudītas 15 arhivēto diagnostikas datņu kopijas. Pēc dzēšanas sakrita visu 214 aizsargāto failu kontrolsummas, tostarp darba bināriem, konfigurācijām, gala saites ievadēm, abām jaunākajām atjaunošanas kopijām un jauktajam `DBErrors.log`. Serveri un kompilācija nedarbojās, un darba avāriju mapē bija 0 failu.

Lokālais arhīvs ir `build-extractors/bin/Release/fixed/2026-12-23-retired-december-9-builds/`. Dzēšanas manifesta SHA-256 ir `FBCD778F2197BAE06690B858F480D78A6BAFB499C17066E75D981928CF5C637E`. Diagnostikas manifesta SHA-256 ir `EBC0F495DA25A826597C25A005160E350962B6030DB92478DFC8FE15F0074606`.

## Silver Hand aizstātās atkāpšanās būves

No četrām 9.–11. decembra atkāpšanās kopijām izņemti 15 būves faili ar kopējo apjomu 2 869 303 613 baiti. Pārbaudīti publicētie labojumi `66fee48df`, `8016b557a`, `ad9cbc164` un `9b17e8331`. Šīs kopijas vairs nebija vajadzīgas darbam ar pārbaudītajām Travard un Silver Hand posmu izmaiņām. To ceļi nebija aktīvās Release saites vai sagatavotās Sharas’dal būves ievadēs.

Arhivētas un pārbaudītas 32 diagnostikas datnes. Pēc dzēšanas sakrita visu 214 aizsargāto failu kontrolsummas. Spēles serveri un kompilācija nedarbojās, un darba avāriju mapē bija 0 failu.

Lokālais arhīvs ir `build-extractors/bin/Release/fixed/2026-12-23-retired-silver-hand-builds/`. Dzēšanas manifesta SHA-256 ir `11785230F910DEA87175DC106F107862972C434FEAD663B2C9F8E9B6FC85AAEE`. Diagnostikas manifesta SHA-256 ir `BEB2765FEB124C7CD9D3165B8C6564ACC44671B1EEA210EF878B6E6F3035D672`.

## Šamaņa apmācības starpbūves

No divām 15. decembra šamaņa apmācības būvju mapēm noņemti seši starpfaili ar kopējo apjomu 949 806 667 baiti. Pārbaudīti publicētie Hex mērķa un lidojuma pārejas labojumi `8ce490f3a` un `38500e7ea`. Dzēsto failu ceļi nebija aktīvās Release saites vai sagatavotās Sharas’dal būves ievadēs. Paturēta sākotnējā lidojuma atkāpšanās kopija turpmākam klienta salīdzinājumam.

Arhivētas un pārbaudītas deviņas diagnostikas datnes. Pēc dzēšanas sakrita visu 214 aizsargāto failu kontrolsummas. Spēles serveri un kompilācija nedarbojās, un darba avāriju mapē bija 0 failu.

Lokālais arhīvs ir `build-extractors/bin/Release/fixed/2026-12-23-retired-shaman-boost-stages/`. Dzēšanas manifesta SHA-256 ir `C15B47A54FB64A86BB7DAB5BA93D2F9C8CE1C8D0298BB457C2D26271AB793503`. Diagnostikas manifesta SHA-256 ir `6DD71D7DFB67BC8F071CF1BB67121444067802DB27D937C57D16A6A15D532F4D`.

## 26. decembra Netherstorm būves

No piecām aizstātām Netherstorm atkāpšanās mapēm un četrām aizstātām starpbūvēm dzēsti 14 būves faili ar kopā 908 795 525 baitiem. C diska izmērītā brīvā vieta pieauga par 908 816 384 baitiem. Pārbaudīti publicētie labojumi un 1 617 diagnostikas datnes un manifesti. Pēc dzēšanas sakrita visu 218 aizsargāto datņu kontrolsummas, tostarp gala saites ievades, darba izpildfaili, konfigurācija, jauktais `DBErrors.log` un abas jaunākās atkāpšanās kopijas. Darba `Crashes` mapē bija 0 datņu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-26-retired-netherstorm-builds/deleted-build-files.jsonl`. Tā SHA-256 ir `1BDFB67C181D3B200E191636DCF2718AA0B7E3874B38D5E1AA7F399145DD0B33`. Līdz ar pieciem *Consume* testa būves failiem šajā tīrīšanā noņemtas 19 datnes ar 1 156 258 802 baitiem. [Consume audits](netherstorm-dimensius-consume-2026-12-26.md)

Pēc uzvaras secības izvietošanas dzēstas vēl divas aizstātas atkāpšanās versijas un divi aizstāti `zone_netherstorm.obj` faili. Sešas datnes aizņēma 364 393 798 baitus. Pārbaudītas 736 arhīva datnes un manifesti. Pēc dzēšanas sakrita visu 218 paturēto datņu kontrolsummas, tostarp gala saites ievades un abas jaunākās atkāpšanās versijas. Darba avāriju mapē bija 0 datņu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-26-retired-ultris-builds/deleted-build-files.jsonl`. Tā SHA-256 ir `B4C2842C006AC6DCDFA33306E09E0F7F3399E1947CB91BAFD1EC29528E38A30F`. Ieskaitot trīs labojumu testa būves, kopā noņemtas 38 datnes ar 2 082 050 983 baitiem. [Ultris efekti](netherstorm-ultris-effects-2026-12-26.md) [Dimensius uzvaras secība](netherstorm-dimensius-victory-2026-12-26.md)

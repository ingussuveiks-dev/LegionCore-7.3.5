# Veco testu būvju tīrīšana

No 20 pabeigtu pārbaužu grupu pagaidu atkāpšanās mapēm un trim aizstātām Kezan un Lost Isles atkāpšanās kopijām izņemts 51 būves fails. Kopā atbrīvoti 14 132 341 632 baiti jeb 13,16 GiB. Dzēsti uzskaitīti izpildfaili, saišu kartes un būves bibliotēkas pēc absolūto ceļu pārbaudes. Katram failam pirms dzēšanas fiksēts izmērs un SHA‑256, un pēc tam apstiprināts, ka fails vairs nepastāv.

Pirms un pēc tīrīšanas sakrita 186 aizsargāto failu kontrolsummas. Tajos ietilpst aktīvie saistīšanas ievadi, abu spēles serveru izpildfaili un konfigurācijas, darba saišu karte, jauktais `DBErrors.log` un divi jaunākie atkāpšanās pāri pirms *Necessary Roughness* un *Infrared*. Datubāzu kopijas, testu avoti un diagnostikas arhīvi ir saglabāti. Darbs veikts bez darbojoša spēles servera vai kompilācijas procesa. Pēc tīrīšanas kanoniskajā `Crashes` mapē bija 0 failu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-21-superseded-audit-builds/superseded-audit-builds-deleted-2026-12-21.jsonl`. Tā SHA‑256 ir `3C925C563C5485E56AAD78AB7CB64755F8F7BFC4CF6655374D31A0D7F6CE1875`.

Pēc *The Imposter* abu āķu izvietošanas dzēstas arī četras aizstātas atkāpšanās kopijas pirms *Trial of Shadow*, Waruk kalēja ķēdes un abiem Tormmok labojumiem. Dzēsti astoņi faili ar 722 339 610 baitiem. Pirms dzēšanas pārbaudītas 1017 diagnostikas datņu kontrolsummas četros attiecīgajos arhīvos un visu četru labojumu esamība `origin/main`. Saglabātas divas jaunākās atkāpšanās kopijas pirms *The Imposter* un Dar’gud pēcnāves sarunas labojuma.

Pēc dzēšanas pārbaudītas darba bināru, saišu kartes, konfigurāciju, jauktā `DBErrors.log` un abu paturēto atkāpšanās kopiju kontrolsummas. `Crashes` mapē bija 0 failu. Dzēsto failu manifests ir `build-extractors/bin/Release/fixed/2026-12-21-superseded-quest-rollbacks/deleted-build-files.json` ar SHA-256 `FDEA77682E864882B907CCA090DD4A10FD6870BC292B163BE6B43A20D6105E37`.

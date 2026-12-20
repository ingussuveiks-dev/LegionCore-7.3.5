# Lost Isles kvesta priekšmetu audita ieraksti

1.–100. līmeņa pārskats tagad atpazīst septiņus Lost Isles kvestus ar serverī pārbaudītu priekšmetu izņemšanu pēc atmešanas: `14014`, `24741`, `24744`, `24816`, `24859`, `24954` un `25093`. Ierakstam jāsakrīt ar konkrēto kvestu, priekšmetu un daudzumu darba datos un ar sasaistīto `Player::TakeQuestSourceItem` būvējumu. Audits saglabā brīdinājumu, ja priekšmets ir kopīgs ar citu kvestu, kvesta karogs saglabā avota priekšmetus vai attiecīgā rinda nav atrodama pārbaudāmajā izpildfailā.

Pārskats atjaunots no darba World un Hotfix datubāzu lasījumiem un Release būvējuma. Tajā ir 23 748 kvesti, no kuriem 22 107 ir aktīvi. Atmešanas kandidātu skaits mainījās no 2 911 uz 2 904. Kvestam `14014` joprojām redzama atsevišķa statisko avotu redzamības pārbaude. Sasaistes lasītājs pieņem gan tieši sasaistītu Lost Isles objekta failu, gan tā paša faila sasaisti no skriptu bibliotēkas.

Izgāja visas 51 automātiskās kataloga pārbaudes. Pārskata palaišanai ar portatīvo Python bija jānorāda vietējo moduļu direktorija. Atkārtotā palaišanā nebija jaunu servera diagnostikas ierakstu. Esošo spēles pārbaužu robežas dokumentētas attiecīgajos auditos. [Instrumentu kastes](lost-isles-tool-crates-2026-12-20.md), [olu vākšana](lost-isles-eggs-2026-12-20.md), [līķu laupījums](lost-isles-corpse-gathering-2026-12-20.md)

# Power Unleashed (36004) saglabātais progress

Iepriekšējā būve ļāva pie Khadgara saņemt gredzenu ar vecu `COMPLETE` ierakstu, kurā bijusi tikai ierašanās tornī. Tas pats statuss slēpa rituāla sākšanas izvēli.

Pēc saglabāto mērķu ielādes un atlīdzības pieprasījumā serveris pārbauda gan ierašanos tornī (`84792`), gan rituālu (`84794`). Ja kāds mērķis trūkst, serveris atjauno statusu `INCOMPLETE`, noņem kvesta žurnāla pabeigšanas atzīmi un saglabā iegūtās ieskaites. Pēc abu mērķu izpildes gredzenu izsniedz esošais Khadgara atlīdzības ceļš.

## Servera pārbaudes

- Izolētā būve ar iepriekšējo `Player.obj` izsniedza gredzenu par vecu pabeigšanas ierakstu, kurā ieskaitīta tikai ierašanās tornī. Labotā būve noraidīja šo atlīdzību, saglabāja ierašanās ieskaiti un atvēra rituālu. Mērķu ielādētājs ar testa žurnālu atjaunoja arī ierakstu bez abiem mērķiem un saglabāja īsti pabeigtu ierakstu.
- Abas frakcijas serverī izmantoja Glade portālu, apstiprināja ierašanos tornī un pabeidza oriģinālo rituālu. Pārbaudīta arī ierašanās pa sauszemi, īstā gaismas kolonna un spēlētāja nosacījums `28915`, kvesta atmešana un atkārtota pieņemšana, iziešana pēc ieiešanas kolonnā, priekšlaicīga ainas pabeigšana, citu spēlētāju kolonnas, atlīdzības mēģinājums ar pilnu somu un tieši viena gredzena saņemšana. Ainai, balsīm un kameras pārejai vēl vajadzīga klienta pārbaude.
- Pirmajā salīdzinājuma mēģinājumā privātajā datu kopā nebija ielādētas divas vēlākā Khadgara dialoga kvestu veidnes `36016` un `37836`. Pēc to ielādes abi gala mēģinājumi beidzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa inventāra, priekšmetu un kvesta atlīdzības rindas izņemtas no izolētās datubāzes. Tās atkārtotā pārbaude atgrieza nulles, un MariaDB korekti apstājās.

## Izvietošana un tīrīšana

Binārā pārbaude apstiprina abu mērķu nosacījumus `Player.obj` un to izsaukumus no ielādes un atlīdzības pārbaudes. Taladoras rituāla reģistrācija gala būvē nāk no `zone_talador.obj`. Izvietotā `worldserver.exe` SHA-256 ir `DCFDFAE72C9149DD78976F3D3178C4A2EE3C11E00B91350AF829138D5D45D534`.

Darba serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. MySQL nolasījums apstiprināja abu mērķu skaitu `1`, ainu `841` ar pakotni `1028` un esošās migrācijas `2026_12_19_29_khadgar_power_unleashed.sql` statusu `RELEASED`.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-28-power-unleashed-recovery/` saglabāti 99 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. Izdzēsti deviņi pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 494 531 835 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie saites ievades faili. Dzēsto failu manifesta SHA-256 ir `744317AB7C6CFF85B492A26CA8E95EE912366D671956A7645985A77CFB9B91DD`.

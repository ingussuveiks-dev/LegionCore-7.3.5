# Orb of Dominion alas atklāšana un lodes saņemšana

Darba datubāzē `Orb of Dominion` (`37834`) ir piedāvājams pēc nodota `Prisoner of the Mind` (`36017`). `2026_12_19_43_den_of_secrets_orb.sql` ir `RELEASED` ar SHA-1 `F15558E24C85F43061BB316085579406ECF2C0A0`. Alas atklāšanas notikums `2657`, izvietojums `400714`, lieto burvestību `180144` ar 14 jardu rādiusu. Lāde `240124`, izvietojums `25800024`, ar slēdzeni `1690` dod vienu personisku lodi `122155`. Laupījuma nosacījumi prasa alas atklāšanas ieskaiti un nepieļauj otru lodi, ja tā jau ir somā vai bankā.

Izolētajā serverī vispirms pārbaudīta virszeme virs alas, spēlētājs bez kvesta un spēlētājs, kas piegāja pie lādes pirms ieejas notikuma. Ieejas notikums deva `90464` ieskaiti un palaida izvēles kvestu `The Shadow War`. Atgriežoties pie ieejas, skaitītājs palika `1`. Pārbaudē lietota oriģinālā lāde un slēdzene, kā arī servera laupījuma paņemšanas un loga aizvēršanas apstrāde.

Ar pilnu somu divi mēģinājumi saglabāja gaidošo personisko laupījumu un nepabeidza kvestu. Cits spēlētājs no tās pašas lādes saņēma savu lodi, kamēr sākotnējais mēģinājums vēl gaidīja. Pēc atkārtotas ieiešanas alā pietika atbrīvot vienu somas vietu, lai saņemtu tieši vienu lodi. Abām frakcijām pārbaudīta nodošana Khadgaram un `Breaking Badness` piedāvājums. Atkārtoti izturēta `The Shadow War` grupas ieskaites pārbaude ar 15 pretiniekiem un spēlētāja vai peta pēdējo sitienu.

Darba servera kodam un SQL izmaiņas nebija vajadzīgas. Pārbaudes izmantoja esošos spēles servera saistīšanas objektus. Darba izpildfaila kartē pārbaudītas `zone_shadowmoon_valley.obj`, `Player.obj` un `LootHandler.obj` saistītās funkcijas. Klientā vēl jāpārbauda pārvietošanās alā, lādes izskats un pilnas somas paziņojums.

Pārbaudēs un darba servera palaišanā nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai ierakstu `DBErrors.log`. Darba serveris sasniedza gatavību un tika korekti apturēts ar izejas kodu `0`. Privātajā datubāzē izņemtas testa inventāra, priekšmetu, kvesta un atlīdzības rindas. Izolētā datubāze tika korekti apturēta.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-orb-discovery` pārbaudītas 57 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `5820F7A5A18C4BBAB2D9DBC0154D7CF55293D27DD341864C1DF55E77D1AC3862`. Izdzēsti trīs liekie testa būves faili, kopā 66 246 935 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `24D5D906699885344C90105FED9596F8DCC0C465337F06535AB2E80855A2BBEB`.

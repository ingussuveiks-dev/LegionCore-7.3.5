# Battle on the High Seas frakciju posmi

Kartes 1099 abiem `scenario_data` ierakstiem bija norādīta tikai Normal grūtība. Heroic rindas 588 un 800 tāpēc pārbaudē izvēlējās Horde scenāriju 239, lai gan 26972 `LFGDungeons` abām paredz Alliance scenāriju 182. Pretējās frakcijas posmi varēja bloķēt arī iepriekš atjaunoto *Heroic Deeds* fināla ieskaiti.

Migrācija abiem precīzi identificētajiem ierakstiem ļauj atlasīt scenāriju pēc frakcijas abās grūtībās. Saglabāti Normal rindas ID 654 un 655 un to sākotnējie scenāriji. Pārbaudē ar darba atlases kodu, reālajām LFG ieejām un 26972 datiem Alliance 588, 655, 800 un 817 izvēlējās 182, bet Horde 652, 654, 815 un 816 izvēlējās 239. Iepriekšējo datu pārbaudē nepareizi bija tieši abi Alliance Heroic ieraksti. Grupas rinda, iekāpšana un cīņa līdz admirālim klientā vēl nav izspēlēta. [Pamatpārbaude](heroic-deeds-2026-12-16.md)

`2026_12_16_33_high_seas_faction_scenario_routes.sql` darba datubāzē ir `RELEASED` ar SHA-1 `4AEC5DEFB55DB2E468A660A291CBEBC552E853CC`. Darba `worldserver.exe` SHA-256 ir `A12D74FDCD1DA02104C6C036C0689D4C527DDF5C8EFA40DE288A4BE6DD60EDFF`. Serveris sasniedza gatavību un noslēdzās ar kodu 0. Gala zondēs un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` rindu. Privātās datubāzes sākotnējās divas rindas atjaunotas, un process noslēdzās ar kodu 0.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-16-high-seas-faction-routes/` ir 62 pārbaudītas diagnostikas kopijas. Pierādījumu manifesta SHA-256 ir `3A4A704A63996D998B4309A24CCF81AE017ED16B54D3A0ADCF9B9B43FC8C7E7F`. Izņemti četri pagaidu būves faili jeb 149 962 136 baiti. Dzēsto failu manifesta SHA-256 ir `DBA13638E3510225D940462E5F8AFEE63E3C7A0191E6CEA5D2DD0B27D1022B10`.

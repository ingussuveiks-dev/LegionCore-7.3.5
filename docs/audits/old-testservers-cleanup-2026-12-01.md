# Veco testu būvējumu tīrīšana

Pārbaudīti abi 18. novembra diagnostikas arhīvi, kas iepriekš uzskaitīja dzēšanai atliktos Priest Formation, Ring Reforged un saistīto regresiju būvējumus. Oriģinālo manifestu un arhivēto diagnostiku SHA-256 sakrita. Izdzēsti 118 atbilstošie ģenerētie faili. Četri manifestos norādītie faili jau bija izņemti.

No 40.–50. līmeņa kvestu darba mapēm izņemti vēl 25 faili. Tajos bija arhivēto Weapons of Darkness un instanču krājumu zonžu būvējumi, kanoniskajam serverim identiskā staging kopija un aizstātā Badlands atcelšanas kopija. Nesenās Dark Iron un Blackrock atcelšanas kopijas paturētas.

Kopā izņemti 143 faili ar 8 013 346 345 baitiem. C diska izmērītā brīvā vieta pieauga par 7 774 359 552 baitiem. Pēc tīrīšanas sakrita kanonisko serveru, konfigurāciju, sertifikātu, saišu karšu un nepieciešamo bibliotēku kontrolsummas. Saglabāti testu avoti, datubāzu kopijas un diagnostikas žurnāli. Kanoniskajā avāriju mapē nav failu, un esošais jauktais 828 baitu `DBErrors.log` ir saglabāts.

Dzēšanas manifesti atrodas zem ignorētā `build-extractors/bin/Release/fixed/2026-12-01-retired-test-builds/`. `removed.ndjson` SHA-256 ir `FDB5AEAC00872A727BDB685D48E5E7962073F3B87BC43E32901BF0673FD5ABC1`. `current-quest-builds-removed.ndjson` SHA-256 ir `C61F31198C4D35A22AEC90A204098DA39EAD95A34703709B8D8567093AC7647A`.

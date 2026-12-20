# Lost Isles piekrastes un gūstekņu fāzes

Darba datos *Quest Phase 05* `68750` un *Quest Phase 06* `72157` beigu nosacījumos bija maska 64. LegionCore to izmanto kā atļauto statusu kopu, tāpēc attiecīgā fāze ieslēdzās tikai pēc tā kvesta atlīdzības, ar kuru tai vajadzēja beigties. Bāzes pārbaude atkārtoja neredzamu Megs pēc *It’s a Town-In-A-Box* un neredzamu Izzy pēc *Surrender or Else!*.

Migrācija abiem esošajiem nosacījumiem iestata masku 43. Piekrastes fāze paliek pieejama līdz *Surrender or Else!* `24868` atlīdzībai, un gūstekņu fāze paliek līdz *Send a Message* `24929` atlīdzībai. Atļautie beigu statusi ir nepieņemts, nepabeigts, pabeigts pirms nodošanas un neizdevies. Pēc atlīdzības nākamo fāzi nodrošina esošie sākuma nosacījumi. [Migrācija](../../sql/updates/world/2026_12_20_42_lost_isles_quest_phases.sql)

- Servera pārbaudē izmantoti Megs `38432/240915` un Izzy `38647/241569` faktiskie novietojumi, kvesta pieņemšana, statusa pāreja un atlīdzība. Pārbaude mērķu ieskaiti ievadīja caur parasto servera ieskaites funkciju. Megs palika redzama līdz atlīdzībai un pēc tās piedāvāja *Get Back to Town*. Izzy palika redzama līdz ziņojuma atlīdzībai, pēc kuras iedarbojās Volcanoth fāze. Klienta izspēle un kauju un eskorta norise paliek atsevišķas pārbaudes. [Servera pārbaude](../../tools/tests/NativeLostIslesQuestPhases.cpp)
- Darba atjauninātājs reģistrēja migrāciju ar SHA-1 `6E007D3DE1CF7A124E712AB5E0A4C7C99728FD5B`. Darba datos nolasītas abas jaunās maskas un abas jau izvietotās Volcanoth posmu maskas. Darba serveris startēja un korekti izslēdzās ar kodu 0. Pēc pārbaudes nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu.

Arhīvā `fixed/2026-12-20-lost-isles-phases` saglabātas 65 datnes. Arhīva manifesta SHA-256 ir `A51B843AA0398FEFD235D7867AB4DD94078F49755DEAC56515AAEF27287128CC`. Izņemtas trīs pagaidu būves datnes ar 65 752 139 baitiem. Dzēšanas manifesta SHA-256 ir `DA45FBE6620EF8B4C1A80046F35905867D4A76B68EDB2A2C579D92EBEA828C66`.

# Kodo Roundup (5561)

Vecais skripts pie Smeed nodeva tukšu mērķa GUID, kuru parastā `TalkedToCreature` ieskaite noraida. Tas noņēma pievilināšanas auru arī tad, ja ieskaite netika saņemta. Otra kodo vedēja mēģinājums apskatīt svešu kodo noņēma viņa paša auru. Abi rezultāti reproducēti ar īsto `18153` priekšmeta burvestību un parasto sarunas apstrādi.

Apskate izmanto īsto pieradinātā kodo GUID un ir atļauta tā vedējam ar konkrēto aktīvo kvesta mēģinājumu. Apskate kļūst pieejama pie sākotnējā Smeed `11596/173285` novietojuma. Saglabātas trīs oriģinālās kodo formas un burvestības `18153`, `18172`, `18377`, `18362`. Atjaunotas trīs Smeed replikas ar Legion `BroadcastText` 7301–7303, kas sakrīt ar vietējo TrinityCore ScriptDev2 vēsturi. Atmešana un jauna pieņemšana pārtrauc iepriekšējā kodo sekošanu.

Native pārbaudē īstā burvestība pieradināja visus trīs kodo tipus. Apskati ieskaitīja tikai vedējam un tikai vienreiz. Pārbaudīta atmešana un atkārtota pieņemšana, trīs piegādes, parastā atlīdzība un priekšmeta izņemšana. Zonde novietoja aktierus maršruta beigās. Faktiska kodo sekošana pa visu ceļu un dialoga attēlojums paliek klienta pārbaude. [Native pārbaude](../../tools/tests/KodoRoundupNative.cpp)

Darba migrācija `094FCC48FE96C66A12124E81DD9DEE06AC9A6B77` ir `RELEASED`. Kanoniskais worldserver `13BDB61E656C316D131AD6B4D0E93286239912902471B703998E9BD04FC9583F` sasniedza gatavību un korekti noslēdzās. Sekmīgajās sākotnējā un labotā varianta native pārbaudēs un kanoniskā startā nav jaunu avāriju, `DBErrors` ierakstu vai brīdinājumu.

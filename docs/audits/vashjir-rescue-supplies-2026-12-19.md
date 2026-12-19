# Come Prepared un Unfurling Plan krājumi

Abas *Come Prepared* versijas 25895 un 25970 izturēja pārbaudi ar esošajiem datiem. Pēc *Desperate Plan* atlīdzības spēlētājs pie īstā inženiera saņēma uzdevumu, atvēra savas frakcijas nogrimušā kuģa lādi un ar parasto laupījuma darbību saņēma 56181 vai 56251. Inženiera atlīdzība patērēja īsto komplektu.

Abu *Unfurling Plan* versiju 25897 un 25971 Kvaldir laupījums darbojās. Izolētajās veco datu pārbaudēs astoņas virves 56183 savāca no reāli nogalinātiem Kvaldir ar spēlētāja un peta pēdējiem sitieniem. Otrais vēsturiskais ceļš bija pazudis, jo `Coil of Kvaldir Rope` objektam 203312 darba datubāzē bija laupījuma tabula un neviena pasaules novietojuma. Abu sākotnējo frakciju ceļveži min abas iespējas. [Alliance ceļvedis](https://www.wow-pro.com/arixans-alliance-leveling-guide-vashjir-80-82/) [Horde ceļvedis](https://www.wow-pro.com/source-code-vashjir-horde/)

Migrācija `2026_12_18_90_vashjir_kvaldir_ropes.sql` atjauno 14 vietējā TDB 735.00 atrastās grunts virvju vietas ar to koordinātām, rotācijām un 120 sekunžu atjaunošanos. Abām frakcijām pārbaudīti visi 14 novietojumi ar 7.3.5 kartes grīdas un ūdens datiem. Abās pārbaudēs spēlētājs savāca astoņas virves ar īsto 1691 slēdzeni un laupījuma darbību, un nodeva tās frakcijas inženierim. Pēc abām krājumu atlīdzībām *Honor and Privilege* gaidīja arī *Hostile Waters* atlīdzību.

Darba servera pārbaude sasniedza gatavību un pabeidza izslēgšanu ar statusu 0. Darba datos nolasīti visi 14 novietojumi ar jaunajiem GUID 240151–240164. Migrācijas SHA-1 `37440BE90CDC386CB3D774FB6A51641F241B78E7`, statuss `RELEASED`. Servera un izolētajās pārbaudēs nebija jaunu kļūdu, brīdinājumu vai avāriju. Agrākais jauktais `DBErrors.log` ir saglabāts. Klientā vēl jāpārbauda peldēšana līdz lādēm, modeļu redzamība un uzdevumu atzīmes.

143 pierādījumu datnes arhivētas `build-extractors/bin/Release/fixed/2026-12-18-vashjir-kvaldir-ropes/`. Manifesta SHA-256 ir `DB38B58D6C31062EBCF8E2F7F0A49D088131CFA0DF68FEA1517B033A6C0D1257`. Pēc darba būves saišu un aizsargāto datņu pārbaudes izņemtas četras pagaidu būves datnes ar 198 761 521 baitu.

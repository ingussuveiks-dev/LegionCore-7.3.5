# Stonecrag Gorge nodarbības

## Pieņemšanas secība

Sākotnējā darba datubāzē `34809`, `34811`, `35632` un `35663` bija pieņemami pirms Gabby ievaduzdevuma. Datu labojums prasa vispirms nodot `34810` Gazmolfam, lai saņemtu abus lauka uzdevumus. *A Lesson in Archaeology* un *A Lesson in Teamwork* atveras pēc abu lauka atlīdzību saņemšanas jebkurā secībā. Pārbaudīti vietējie piedāvātāji, nodošanas aktieri un abu frakciju tā laika ceļveži. [Alliance maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/) · [Horde maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

`NativeStonecragLessons.cpp` pārbauda īstās pieņemšanas un atlīdzības paketes, Gabby `318329` un Gazmolf `318748`, četrus oriģinālos Crusher upurus un nodošanu Gold-O-Matic `121161`, kā arī desmit reliquaries no īstajiem Highmaul ogriem un Teamwork nodošanu Gazmolfam. Ir pārstāvēts spēlētāja un mājdzīvnieka pēdējais sitiens. Laupījuma izredzes vienmērīgai pārbaudei mainītas tikai privātā testa pagaidu tabulā. Izolētā pieņemšanas pārbaudē Trixi atlīdzības atzīmi ielādē kā zināmu stāvokli un pārbauda katru atsevišķo priekšnoteikumu. Trixi faktiskā atlīdzības pakete ir atsevišķa pārbaude zemāk.

`Test-QuestObjectLootNative.ps1 -StonecragLessons` lieto privātu fixture konfigurāciju. `STONECRAG_ORIGINAL_DATA=1` paredz pirmsmigrācijas datus. Noklusējums pārbauda salaboto Alliance ceļu, `STONECRAG_HORDE_FIXTURE=1` pārbauda Horde ar pretēju nodošanas secību. `STONECRAG_OBSERVE_TRIXI=1` atsevišķi pārbauda īsto Trixi atlīdzības paketi un atstāj burvestības diagnostiku redzamu.

Pirms labojuma atkārtota pārbaude apstiprināja visus četrus priekšlaicīgos piedāvājumus. Privāti migrācija piemērota divreiz. Pēc tās abu frakciju pieņemšanas un atlīdzības pārbaudes izgāja bez jauniem brīdinājumiem, kļūdām vai avārijām. Kanoniskie `worldserver` un `bnetserver` sasniedza gatavību un korekti izslēdzās ar kodu 0. Darba MySQL reģistrēja migrāciju `RELEASED` ar SHA-1 `8AD50DB17A7FDD5B2A86061F6EF6485DE311DA4D`. Atkārtoti nolasīti abi aktīvie priekšnoteikumi un četri atlīdzības nosacījumi. Privātā MariaDB arī korekti izslēdzās. Kanoniskā avāriju mape ir tukša, un failu kontrolsummas sakrīt ar iepriekšējo būvi.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-09-stonecrag-admission/` ir 97 pārbaudītas diagnostikas kopijas. Manifesta SHA-256 ir `E93B7D1D827465427FA07D8E2D039122C2410FF27C0739426D265B830E41E98E`. Iztīrīti 42 pagaidu faili ar kopā 2 566 269 550 baitiem. Neatrisinātie ainas žurnāli saglabāti `.codex/level-90-100-continuous-2026-12-07/stonecrag-archaeology/`, mapēs `original-trixi-scene*` un `restored-*-lessons*`.

## Atvērta Trixi atlīdzības aina

Abām frakcijām ar īstu atlīdzības paketi pārbaudīts, ka Trixi `82658` pieņem astoņas senlietas no astoņām Loose Soil `230866` vietām, izņem tās no somas un ieraksta `34811` atlīdzību. Gan pirms priekšnoteikumu migrācijas, gan pēc tās atlīdzība izsauc `161977` un ziņo `Spell::EffectForceCast of spell 161977: triggering unknown spell id 161990`. Servera pusē ir septiņi derīgi oriģinālie aktieru izsaukumi, savukārt efekta ar indeksu 7 norādei `161990` 26972 `Spell` un `SpellEffect` datos nav definīcijas. Septiņi esošie izsaukumi un diagnostika saglabāti. Kļūdainās norādes paredzētā darbība joprojām jānoskaidro.

Lokālajās 7.3.5 datubāzēs un jaunākā TDB 1210.26091 arhīvā netika atrasta atbilstoša burvestības definīcija. Jaunākā arhīva sakritošie ID ir no citām datu tabulām. Spēlētāju ziņojumi piemin strādnieku replikas pie augsnes rakšanas, un 7.3.5 lokāli ir Foreman Thazwix un strādnieku teksti. Atradumi neapstiprina astotā efekta funkciju. Ir atrasti oriģinālajai ķēdei atbilstoši video, kuru saturs šajā pārbaudē netika noskatīts. [Kvesta apraksts un video saites](https://www.wowhead.com/quest=34811/good-help-is-hard-to-find)

## Atvērta bākas secība un Teamwork rezerves avots

`35632` pareizi izsniedz bāku `113217`. Tālāk jāpārbauda īstā `CMSG_USE_ITEM` lietošana pie Vault of the Titan fokusa `232570` (`120992`) un abu mērķu faktiskā secība. 26972 datos `166074` izsauc `82455` un ieskaita `82500`. Esošais SmartAI `82455` tūlīt mēģina ieskaitīt `82502`. Publicētajā maršrutā pēc bākas nolikšanas jāgaida aina. Vietējos datos ir `166072` ar četriem izrakumu dalībniekiem, viņu oriģinālie sarunu laiki, kā arī `166160` ar relikvijas izsaukumu un `82502`. Klienta darbība un kļūdas atkārtojums ar pilnu servera bākas testu vēl nav apstiprināti. Vispirms pārbaudi normālo priekšmeta ceļu un attālumu līdz fokusam, saglabā faktisko aktieru publicēšanu un spēlētāja īpašnieku. [Arheoloģijas maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

Oriģinālais Teamwork ogre avots darbojas. Izvēles lādēm `233036` un `233053` ir laupījuma ieraksti. Tām joprojām vajadzīgs pārbaudāms sākotnējais izvietojums.

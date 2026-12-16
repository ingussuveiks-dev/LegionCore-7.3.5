# Extended Shore Leave 32607 un 32676

Taoshi 69413 izsniedz abu frakciju dienas kvestus. Alliance versijai 32607 bija visu rasu maska, tāpēc tā varēja parādīties arī Horde. Abas versijas prasa Workshop Orders 95371 un Arcweaver Uzan 69272 vai Beastcaller Tuk’wa 69201 sakāvi. Tuk’wa jau dod dzimto 69272 kredītu. Atlīdzību izsniedz Jaina 67992 vai Lor’themar 67990. [Alliance kvesta gaita](https://warcraft.wiki.gg/wiki/Quest%3AExtended_Shore_Leave_%28Alliance%29)

26972 kuģa 218815 veidnei bija taksometra ceļš 3779 un pasažieru karte 1133. Trūka kuģa palaišanas rindas un abu kapteiņu izvietojuma. Atjaunota palaišanas rinda 24 un Uzan naidīgā frakcija no TrinityCore 735.00 datiem. Kapteiņu vietas rekonstruētas uz esošā modeļa 13656 grīdas un pārbaudītas pret sadursmju ģeometriju. [Arcweaver Uzan](https://warcraft.wiki.gg/wiki/Arcweaver_Uzan) [Beastcaller Tuk’wa](https://www.wowhead.com/npc%3D69201/beastcaller-tukwa)

Darbnīcas pasūtījumi paliek pie esošā objekta 218084 un dzimtās burvestības 140262 → 140260. Izmantošanai vajag savas frakcijas aktīvu kvestu, dzīvu spēlētāju un sasniedzamu objektu. Pēc priekšmeta saņemšanas atkārtots klikšķis otru eksemplāru nepiešķir.

`NativePandariaShoreHeroic.cpp` abām frakcijām pārbaudīja pieņemšanu no Taoshi, otras frakcijas atteikumu, pieprasījumu bez kvesta, attālu un atkārtotu klikšķi, kuģa ierašanos pie Stormsea Landing un desmit sekunžu pieturu. Zonde pārbaudīja kapteiņu izvietojumu uz kustīgā kuģa un abu kvestu atlīdzības. Uzan pēdējo sitienu deva spēlētājs, Tuk’wa — mājdzīvnieks. Iekāpšana un kuģa kustības attēlojums klientā vēl jāpārbauda.

Migrācija `2026_12_16_31_extended_shore_leave_warship.sql` darba datubāzē ir `RELEASED` ar SHA-1 `6BB69504AE70FE960468B7BE8A830D398BABBFC3`. Izvietotās būves un kopīgās diagnostikas pārbaudes ir [Heroic Deeds auditā](heroic-deeds-2026-12-16.md).

# Removing the Reinforcements Nagrand

*Removing the Reinforcements* 34877 (Alliance) un 35159 (Horde) izmanto vienu Highmaul portālu 81374 ar izvietojumu 317011 kartē 1116. Legion 7.3.5.26972 dati sasaista Alliance burvestību 162268 ar ieskaiti 80357 un Horde burvestību 164131 ar ieskaiti 81374. Darba MySQL abas burvestības jau izsauca no atsevišķiem SmartAI klikšķa notikumiem. Trešais neatkarīgais klikšķa notikums pēc piecām sekundēm paslēpa portālu arī tad, ja spēlētājam nebija neviena no abiem kvestiem. Izolētajā servera zondē šo gadījumu atkārtoja ar sākotnējiem datiem. [Alliance kvesta mērķis](https://www.wowhead.com/quest%3D34877/removing-the-reinforcements) · [Horde kvesta mērķis](https://www.wowhead.com/quest%3D35159/removing-the-reinforcements)

`2026_12_10_22_highmaul_reinforcement_portal.sql` padara sākotnējo paslēpšanu par abu frakciju klikšķa darbību turpinājumu. Katrā no abiem esošajiem nosacījumu atzariem klikšķim jābūt no dzīva spēlētāja piecu jardu attālumā ar attiecīgās frakcijas aktīvu, nepabeigtu kvestu. Saglabāti portāla izvietojums, abas burvestības un paslēpšanas aizkave.

Ar labojumu zonde ar īsto `CMSG_SPELL_CLICK` apstiprināja, ka spēlētājs bez abiem kvestiem portālu vairs nepaslēpj. Abām frakcijām tika pārbaudīta sākotnējā pieņemšana, noraidīta ieskaite no 35 jardiem, saņemta īstā burvestības ieskaite no tuvuma un pie sākotnējā saņēmēja izmaksāta viena atlīdzība. Zonde izmantoja izolētu rakstāmo datu kopu tēliem un pagaidu pasaules tabulas.

Darba MySQL migrācija nolasīta kā `RELEASED` ar abām sākotnējām burvestībām, saistīto darbību un desmit nosacījumiem. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Pēc palaišanas nebija jaunu avāriju, datubāzes kļūdu vai servera brīdinājumu.

Spēles klientā vēl jāpārbauda portāla efekts, parādīšanās secība un pieejamība, ja dalībnieks atmet kvestu vai pārtrauc mijiedarbību starp klikšķi un atliktās burvestības izpildi. Saglabātā SmartAI aizkave pati par sevi neapstiprina burvestības izpildi.

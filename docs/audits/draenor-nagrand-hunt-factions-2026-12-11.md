# Nagrand medību kvestu frakcijas

Telaari Station Alliance medību ceļš izmanto 35337, 35338, 35350 un 35357. Horde Ring of Trials ceļš izmanto 35374, 35375, 35376 un 35378. Abās ķēdēs ir pāri ar vienādiem nosaukumiem un mērķu priekšmetiem. Darba datos visiem astoņiem ierakstiem bija visu rasu maska. [Alliance maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/), [Horde maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

Sākotnējā servera pārbaudē pretējās frakcijas tēls varēja pieņemt 35337, 35350, 35376 un 35378, izmantojot attiecīgās ķēdes priekšvēsturi. Migrācija `2026_12_11_15_nagrand_hunt_factions.sql` piešķir katram ierakstam tā frakcijas masku. Pēc migrācijas izolētajā pārbaudē visas astoņas pretējās frakcijas pieņemšanas tika noraidītas. Paredzētās frakcijas tēli visos astoņos kvestos savāca īstos priekšmetus un saņēma katru atlīdzību vienreiz. Klienta pārbaude paliek atsevišķa.

Darba servera pārbaudē migrācija reģistrēta kā RELEASED ar SHA-1 5905EB6618D00F0D4C574B8C510A47F19B809EEF. Nolasītas abu frakciju maskas visiem astoņiem ierakstiem. Worldserver un bnetserver palaidās un korekti beidza darbu ar kodu 0. Pārbaudē nebija jaunu avāriju, DBErrors ierakstu vai servera brīdinājumu.

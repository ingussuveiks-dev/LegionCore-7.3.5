# The Coming Storm portāli uz nodošanas vietu

Spēlētājam ar nodošanai gatavu 43334 kvesta norāde nosauca Pandariju, bet nepateica, kuru portālu izmantot. Esošais Dalaranas ceļa punkts bija pie Krasus’ Landing. Xuen 60968 nodošanas vieta ir Kun-Lai Summit pie Temple of the White Tiger. Kvesta mērķis un Xuen punkts paliek oriģinālie.

Kvesta angļu teksts tagad min abus ceļa posmus un nosauc portālus un frakciju telpas. Maelstrom kartes punkts rāda `Portal to Dalaran` 251313 pie `1003, 1095`. Dalaranas punkti rāda `Portal to Vale of Eternal Blossoms` 246007 pie `-724, 4421` Horde spēlētājiem un 246006 pie `-951, 4572` Alliance spēlētājiem. Frakciju nosacījumi 923 un 924 pārbaudīti 26972 `PlayerCondition.db2` pret vietējām spēlējamo rasu maskām un tā paša veida norādēm kvestiem 40990 un 40991. Portālu galapunkti pārbaudīti pēc vietējām burvestību un mērķa koordinātu piesaistēm.

Darba MySQL pēc migrācijas nolasīti četri kartes punkti, abi angļu teksta avoti un sākotnējais kvesta mērķis un nodošanas NPC. Atkārtota migrācijas izpilde nemainīja nevienu rindu. Pirms un pēc SQL `Crashes` bija tukša un `DBErrors.log` palika 15 944 baiti. Jaunajā `Server.log` daļā nebija brīdinājumu vai kļūdu.

Spēlētāja palaistais worldserver ielādēs norādes nākamajā startā. Atsevišķa servera palaišana un automatizēta spēles pārbaude netika veikta. Vēl jāpārbauda abu frakciju marķieri klientā un to attēlojums, kad kvests ir gatavs nodošanai.

# Mutiny, Mon! (14063)

Darba Legion dati sasaista `Pirate Signal Horn` burvestību `66204` ar notikumu `21888`, kas izsauc Tony `34749`. Alicia `34782` faktiskā nāve nodod tuvumā esošajiem Tony `DATA(1,1)`. Šai ievadei nav SmartAI izraisītāja. Vecā rinda izvēlējās `ACTION_INVOKER_PARTY`, bet native `66226` joprojām atlasīja tuvumā esošus spēlētājus un piešķīra ieskaiti arī svešiniekam ārpus grupas.

Tony tagad izpilda to pašu `66226` uz savu īsto izsaucēju. Tās apgabala efekta nosacījumi pielaiž tikai īsto Tony izsaucēju ar pieņemtu vai pabeigtu 14063. Ieskaites efekts tālāk izmanto parasto tuvuma un grupas pārbaudi. Saglabāti sākotnējie dialogi, deviņi ceļa punkti, nāves izsaukums, desmit sekunžu novākšana un prasība pēc paša `Pirate Signal Horn`.

Native zonde ielādēja īstos notikuma un SmartAI datus, pārbaudīja kvesta priekšmeta saņemšanu, palaida burvestībai piesaistīto `21888`, apstiprināja summonera identitāti un izsauca faktisko Alicia nāves ceļu. Sākotnējā variantā Tony izsaucējs, tuvākais grupas biedrs un svešinieks saņēma 1, bet attālais grupas biedrs 0. Labotajā variantā ieskaite ir attiecīgi 1, 1, 0, 0. Agrīnajā zondē pilna priekšmeta burvestība socketless sesijā atgrieza `SPELL_FAILED_ERROR`. Raga lietošana klientā un reāls eskortgājiens paliek pārbaudāmi spēlē. [Native zonde](../../tools/tests/MutinyNative.cpp)

Migrācija `7A4C852E539ED6516B72E1404EA6D0EACB5B9EB4` ir `RELEASED`. Tās atkārtota lietošana privātajā DB nemainīja rezultātu. Pārbaudīti dzīvie četri atlases nosacījumi un Tony SmartAI rinda. Pabeigtajās sākotnējā un labotā varianta pārbaudēs un kanoniskajā startā nav jaunu avāriju, DBErrors vai servera brīdinājumu.

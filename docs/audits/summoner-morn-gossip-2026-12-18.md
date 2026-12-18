# Summoner Morn vervēšanas izvēlne

Spēlētājs pie Summoner Morn redzēja trīs vienādas atbildes. NPC 106457 izvēlnē 19959 atbildēm 0, 1 un 2 bija viens teksts 115692 un viens darbības veids `ShipmentCrafter` (28). Šis veids izsauc `Garrison::OnGossipSelect`, kas vervēšanas konteineru nosaka pēc NPC un spēlētāja klases.

Migrācija noņem tikai identiskās atbildes 1 un 2. Pēc izmaiņas darba MySQL palika sākotnējā atbilde 0. Pārbaudīta tās nemainītā kontrolsumma, NPC karogi, šamaņa vervēšanas konteiners 156 un kvesta `Recruiting The Troops` 42142 mērķis 283748. Pirmā izpilde izņēma divas rindas, atkārtota izpilde izņēma nulle.

Izmaiņa ir darba datubāzē. Spēlētāja palaistais worldserver turpina izmantot ielādēto izvēlni līdz nākamajai palaišanai. Atsevišķa servera palaišana un automatizēta spēles pārbaude netika veikta. Klientā vēl jāpārbauda viena atbilde, vervēšanas loga atvēršana un `Train Lesser Elementals` ieskaite pēc pasūtījuma.

Pirms un pēc SQL izpildes `Crashes` bija tukša un `DBErrors.log` palika 15 944 baiti. Jaunajā `Server.log` daļā bija četri `INFO` pieprasījumi par citiem kvesta devējiem, kurus serveris spēlētāja kartē vairs neatrada. Ieraksti saglabāti darba žurnālā. Ar Mornu saistītu kļūdu vai jaunu `WARN` vai `ERROR` līmeņa ierakstu šajā intervālā nebija.

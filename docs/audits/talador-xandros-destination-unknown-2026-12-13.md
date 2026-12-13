# Destination: Unknown 34154 un 34564

Abi frakciju varianti sākas pie Soulbinder Nyami 77582/331438 pēc 34157. Ieejas Demonic Gateway 227675/124131 izsauc 160035 → 159326. Burvestība deva vienu 79171 ieskaiti un pieprasīja pāreju uz 1268 pie 404.814, 505.161, 243.199. Atpakaļceļa Demonic Gateway 230146/105136 izsauc 160036 → 159720, deva vienu 79173 ieskaiti un pieprasīja pāreju uz Draenor pie 1452.82, 3158.04, 101.967.

**Mongrethod avots.** Gul’dan 78366/338249 sāk 7836600 secību, ja redzesloka darbības attālumā ir spēlētājs ar aktīvu 34154 vai 34564. Secības darbība 13 izsauc 77579 pie 453.99, 513.373, 244.944 ar 120 sekunžu termiņu. Abi vārti un abi stāsta aktieri atrodas sākotnējās tabulās. Vārtu 79173 mērķis ir secīgs un nepieciešams atlīdzībai. Pasaules datu labojums šai ķēdei nebija vajadzīgs.

**Servera pārbaude.** Katrā frakcijas variantā kvesta pieņemšanai un nodošanai izmantotas servera paketes un sākotnējie aktieri. Abām pārejām pārbaudīts burvestības pieprasījums un ieskaite. Zonde pēc pieprasījuma pārcēla tēlu uz tā koordinātām īstā parastas grūtības `InstanceMap` vai atpakaļ uz sākotnējo pasaules karti. Pārbaudīts viens Gul’dan izsaukums, viena Mongrethod nāves ieskaite ar pet un aizbildni un viena atlīdzība pie Tuulani 79434/338273. Atkārtots atlīdzības pieprasījums naudu otrreiz neizmaksāja.

**Diagnostika.** Pirmā zonde sākotnēji izmantoja vienkāršu `Map` instancē, kas izraisīja `GameObject::Create` piekļuves kļūdu pašā zondē. Vēlākā zondē tika ielādētas dalītās 77579 laupījuma rindas. Galīgais tests `xandros-reward-verified` beidzās ar kodu 0 bez pievienotiem avāriju ziņojumiem, `DBErrors.log` ierakstiem vai servera diagnostikas.

Klientā vēl jāapstiprina karšu ielāde, Gul’dan un Teron’gor dialoga atskaņošana, kaujas animācijas un reāla atkārtota ieiešana pēc pārtraukuma.

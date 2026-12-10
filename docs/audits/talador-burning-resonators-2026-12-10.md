# Disrupting the Flow (33917)

Vindicator Nobundo 78482 gan piedāvā, gan pieņem kvestu pie Shattrath. Darba MySQL ir četri Burning Resonator 229139 izvietojumi 1116 kartes 7021 apgabalā. Saglabāta slēdzene 99, burvestība 158262 un tās efekta ķēde uz 158255. Kvesta pieņemšanai paliek spēkā esošie četri `REWARDED` nosacījumu atzari 34981, 34711, 34971 un 34712. [Kvesta mērķis un NPC](https://warcraft.wiki.gg/wiki/Disrupting_the_Flow)

Pirms labojuma parastais `CMSG_GAME_OBJ_USE` ieskaitīja rezonatoru no 30 jardiem abām frakcijām. `GameObject::Use` tagad konkrētajai rezonatora veidnei izmanto tos pašus aktīvā kvesta, attāluma, redzamības, fāzes un objekta stāvokļa nosacījumus kā citi pārbaudītie Draenor objekti. Ieskaiti, burvestību un atlīdzību turpina apstrādāt sākotnējais koda ceļš.

Izolēta servera zonde katrai frakcijai pārbaudīja atteikumu pirms priekšnoteikuma, pieņemšanu no Nobundo, apmeklētāju bez aktīva kvesta, pieprasījumu no 30 jardiem, visus četrus oriģinālos objektus, atkārtotas lietošanas atteikumu, nodošanu pie Nobundo un atkārtota atlīdzības pieprasījuma atteikumu. Atkārtoti izpildītas abu *Vile Defilers* un abu *Removing the Paper Trail* versiju pārbaudes līdz atlīdzībai.

Kanoniskajā `worldserver.exe` gala saite izmantoja aizstāto `GameObject.obj`. `worldserver.exe` un `bnetserver.exe` sasniedza gatavību un pēc korektas izslēgšanas atgrieza kodu 0. Zondēs un palaišanā nebija jaunu vai mainītu avāriju, `DBErrors.log` ierakstu vai neizskaidrotu servera brīdinājumu un kļūdu. Servera diagnostikas saglabātas zem ignorētā `build-extractors/bin/Release/fixed/2026-12-10-draenor-quest-batches/`.

Klientā vēl jāpārbauda rezonatoru animācija, mijiedarbības marķieris un Nobundo dialogs.

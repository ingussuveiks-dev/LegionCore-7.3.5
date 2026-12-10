# Removing the Paper Trail 34597 un 35156

## Nagrand piedāvājums un astoņas kastes

Abu frakciju 98. līmeņa uzdevumu piedāvā *Ogre Scrolls* 231901 sākotnējā vietā. Alliance nodod 34597 pie Rangari Mirana 81144, Horde nodod 35156 pie Dalgorsh 81361. Darba datos Mar’gok’s Overwatch apgabalā 7067 ir 18 *Box of Ogre Research* 231806 ar slēdzeni 43 un burvestību 160224. [Alliance maršruts](https://www.wowhead.com/quest%3D34597/removing-the-paper-trail) · [Horde maršruts](https://warcraft.wiki.gg/wiki/Removing_the_Paper_Trail_%28Horde%29)

Salīdzinājumā ar iepriekšējo kodolu abām frakcijām attāla kastes lietošana deva ieskaiti. Izvietotās kastes tagad pārbauda aktīvo mērķi, objekta gatavību, fāzes sakritību, mijiedarbības attālumu un redzamības līniju. Ieskaiti turpina piešķirt sākotnējā kastes darbība.

## Servera un darba būves pārbaude

Abām frakcijām pārbaudīta pieņemšana no īstā *Ogre Scrolls* 98. līmenī, otras frakcijas varianta noraidīšana un astoņu atsevišķu kastu ieskaite. Bez aktīva kvesta un ārpus mijiedarbības attāluma kaste nedeva ieskaiti. Tūlītējs atkārtots klikšķis ieskaiti nedublēja. Pie katra faktiskā saņēmēja pārbaudīta atlīdzība un atkārtotas nodošanas noraidīšana. Atkārtoti sekmīgas arī abas *Vile Defilers* versijas. [Servera zonde](../../tools/tests/NativeDraenorQuestObjects.cpp)

Pārbaudīts, ka darba izlaidumā un zondē izmantota viena labotā spēles bibliotēka, un saišu kartē pārbaudīts `GameObject.obj`. Darba `worldserver.exe` SHA-256 ir `425E5EF7A0595FB6C3A746A6EC23052B7B16BCBEF139FCEF64D55BEC0D849DF7`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Klientā vēl jāpārbauda kastu degšanas attēlojums un pilnā izspēle.

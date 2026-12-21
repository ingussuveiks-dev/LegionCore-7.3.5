# Sisters of the Sea (14295)

Pie Ravencrest Monument Lady Silisthra un Lady Vesthra saņēma *Empowered* no pašu veidņu aurām. Abi izvietotie spēka akmeņi pieņēma burvestības klikšķi, taču vairogi palika un māsas uz klikšķi nereaģēja. Kvestu joprojām varēja pabeigt ar tiešu cīņu.

## Labojums

| Māsa un izvietojums | Akmens un izvietojums | Klikšķis | Akmens kanāls | Vairogs |
| --- | --- | --- | --- | --- |
| Silisthra 35880 / 98786 | 35892 / 98785 | 68259 | 68255 | 46933 |
| Vesthra 35881 / 98782 | 35968 / 98798 | 68262 | 68266 | 68268 |

Katrs akmens uztur savas māsas kanālu. Dzīvs spēlētājs ar aktīvu kvestu var tuvumā un redzamības līnijā pārraut kanālu arī cīņā. Akmens paliek redzams, māsa zaudē attiecīgo vairogu un izspēlē *BroadcastText* 36101. Silisthras neatkarīgā zibens aura 15507 paliek. Novājinājumā izmanto 7.3.5 parasto māsu 35884 un 35883 veidņu veselības un bojājumu attiecības. Tie ir vietējos datos balstīti skaitļi. Pēc atkāpšanās un atgriešanās māsa atgūst stiprinājumu un akmeni var lietot atkārtoti. Nāves ieskaiti joprojām apstrādā servera parastais ceļš.

## Servera pārbaudes

- Sākotnējā zonde abiem īstajiem izvietojumiem konstatēja pašas māsas kā auras avotu un nemainīgu vairogu pēc klikšķa. Pirmajā zondes iterācijā trūka kanāla atjauninājuma. Nākamajās iterācijās labota liekā mērķa nosacījuma vērtība, sākotnējā klikšķa mērķa izgūšana pēc servera normalizācijas un abu klikšķa burvestību aizliegums cīņā.
- Labotajā būvē īstais `CMSG_SPELL_CLICK` abiem akmeņiem tika izmēģināts ar garāmgājēju un kvesta īpašnieku. Zonde pārbaudīja pareizo kanāla avotu, vairoga noņemšanu, faktisko veselības samazinājumu, atkārtota klikšķa ietekmi, atjaunošanu pēc atkāpšanās un klikšķi notiekošā cīņā. Spēlētāja un mājdzīvnieka pēdējie sitieni katrs deva vienu attiecīgās māsas ieskaiti. Zonde pabeidza kvestu ar abām nāvēm, un klikšķi vieni paši ieskaiti nedeva. Iepriekšējā Sea Shrine pārbaudē tiešā cīņa, mājdzīvnieka sitiens un Torg atlīdzība pārbaudīti bez akmeņu lietošanas.
- Izolētā datubāzē migrācija izpildīta divreiz. Labotajā zondē un darba servera palaišanā nebija jaunu avāriju, brīdinājumu, assertion vai `DBErrors.log` ierakstu. Darba serveris sasniedza gatavību un aizvērās ar kodu 0. Darba datubāzē pārbaudītas abas reģistrācijas, abas akmeņu burvestības, četri nosacījumi, vairogi un emote. Migrācijas `RELEASED` SHA-1 ir `1AB429F8354FAEC690C5719F94679B7624024CFD`.
- Darba izpildfaila SHA-256 ir `67F4B78420964A2F3A3D96AF8E4022633A954DFF29D161BECDC43962EF9789DC`. Zonde un darba būve saistīta ar tām pašām pārbaudītajām `zone_azshara.obj` un `SpellMgr.obj` versijām. Diagnostikas un būvju tīrīšanas manifests ir lokālajā `build-extractors/bin/Release/fixed/2026-12-21-azshara-sister-stones/` mapē. Esošais jauktais `DBErrors.log` ir saglabāts.

## Klienta pārbaudes

2015. gada ierakstu pārskatīju visā 318 sekunžu garumā, ar detalizētāku attēlu apskati pie abām cīņām. Redzams, ka akmeni var lietot kaujā, stars pārtrūkst un akmens paliek vietā. Pārbaudīti attēli. 2016. gada ierakstā redzama arī abu māsu nogalināšana bez akmeņu lietošanas un kvesta nodošana. [2015. gada spēles ieraksts](https://www.youtube.com/watch?v=RpufQ1DcpDc) [2016. gada spēles ieraksts](https://www.youtube.com/watch?v=_1tQKtpGum0)

Darba klientā vēl jāpārbauda abu staru un vairogu attēlojums, emote, māsas ranga rādījums, atkārtota lietošana pēc atkāpšanās un Torg atlīdzība gan pēc akmeņu lietošanas, gan pēc tiešas cīņas.

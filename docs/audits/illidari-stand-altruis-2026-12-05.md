# Into the Fray pie Illidari Stand

44137 tagad var pieņemt pie sākotnējā Khadgar 93337 pēc *Down to Azsuna* un faktiskās Altruis izvēles atzīmes 40375. Pārējiem spēlētājiem darbojas 38834. Abi varianti ir savstarpēji izslēdzoši. *Demon Souls* un *Reignite the Wards* var sākt pēc jebkura varianta atlīdzības. Veco pieņemto 38834 joprojām var nodot pie Kayn.

Legion kartes punkti abiem kvestiem novieto nodošanu vienā vietā. Laikabiedra pieraksts apstiprina katrā atzarā izmantoto vadītāju un abus kopīgos kartes punktus. Altruis 101927 izvietojums atjaunots pie esošā Kayn, izmantojot sakrītošo punktu un vietējās kartes augstumu. Izolētajā serverī katrs spēlētājs redzēja un varēja uzrunāt tikai savam aktīvajam variantam paredzēto vadītāju. Precīzā atjaunotā poza un atveide vēl jāpārbauda klientā. [Legion maršruta pieraksts](https://www.wow-pro.com/azsuna-neutral/) [Altruis Azsunā](https://www.wowhead.com/npc=101927/altruis-the-sufferer)

Pirms labojuma izolētais serveris neatrada Altruis izvietojumu un Khadgar nepiedāvāja 44137. Pēc labojuma pārbaudīti gan nakts elfs, gan asins elfs ar Altruis izvēli, Kayn izvēle, vecais variants bez izvēles atzīmes un citas klases spēlētājs. Native kvesta paketes pieņēma, pabeidza un atlīdzināja pareizo variantu, un pēc atlīdzības kļuva pieejami abi turpinājumi. Atkārtota migrācija mainīja 0 rindu. Agrīnā pārbaudē testa ielādētājs divreiz pārindeksēja skriptu nosaukumus. Pēc pielāgošanas darba servera ielādes secībai redzamības, sarunas un atlīdzības pārbaudes bija sekmīgas.

Migrācija 25 darba MySQL ir `RELEASED` ar SHA-1 `45BD52B830D8AF1A334D5BCBBEA8E0C5AA34502B`. Darba būvē pārbaudīti `game:Player.obj` un `scripts:faronaar_chain.obj`. Kontrolstarts sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām servera kļūdām vai avārijām.

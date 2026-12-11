# News from Spires of Arak frakciju piedāvājumi

Horde 35537 dod Shadow Hunter Kajassa, un atlīdzību izsniedz Rokhan. Alliance 35554 dod Vindicator Icia, un atlīdzību izsniedz Bodrick Grey. Vietējā datubāzē abiem ierakstiem bija visu rasu maska. Migrācija uzliek katram ierakstam tā frakcijas masku. [Horde Talador maršruts](https://www.wow-pro.com/horde-talador-guide-source/), [Alliance Talador maršruts](https://www.wow-pro.com/alliance-talador-source-code/), [Spires of Arak abu frakciju maršruts](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/)

Abiem ierakstiem pārbaudīta pretējās frakcijas noraidīšana un paredzētās frakcijas pieņemšana. Horde saņēma 35537 atlīdzību pie Rokhan 344781. Alliance saņēma 35554 atlīdzību pie Bodrick 351725 korektā Lunarfall 1158 garnizona instancē. Pēc tam Bodrick piedāvāja kopīgo *Arakkoa Exodus* 34653, un Azik 323245 izsniedza 34653 atlīdzību. Stāvoklis starp kartēm pārnests testa vidē, un klienta pārvietošanās vēl jāpārbauda.

Pirmajos Alliance mēģinājumos pārbaudes process nepareizi inicializēja Lunarfall navigācijas karti un izmantoja parastu karti garnizona instances vietā. Pēc pārejas uz `GarrisonMap` Bodrick atrasts pēc izvietojuma ID pašā kartes režģī. Atkārtotā pārbaude beidzās bez jauniem servera brīdinājumiem, kļūdām vai avārijām.

Pēc migrācijas abi darba serveri sasniedza gatavību un aizvērās ar kodu 0. Darba MySQL pārbaudītas abas jaunās maskas un 34653 pieejamība abām frakcijām.

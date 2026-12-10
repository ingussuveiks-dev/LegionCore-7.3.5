# Operation: Just Arrowhead (34717, 34720)

Rangari Ogir 79722 piedāvā 34717, bet garnizona aktieris 79576 piedāvā 34720 kā alternatīvu pēc *Operation: Surprise Party* 34682. Abiem variantiem vajadzīgas 15 Warsong ieskaites pie Telaar un nodošana pie 79576. Darba datos 34720 bija bez priekšnoteikuma, un abi varianti varēja atrasties vienā kvesta žurnālā. [Rangari Ogir variants](https://www.wowhead.com/quest%3D34717/operation-just-arrowhead) [Garnizona variants](https://www.wowhead.com/quest%3D34720/operation-just-arrowhead)

Migrācija piesaista 34720 tam pašam 34682 priekšnoteikumam un abus variantus ievieto savstarpēji izslēdzošā grupā 34717. Kvesta atteikšana ļauj izvēlēties otru piedāvājumu. Pēc viena varianta atlīdzības otrs vairs nav pieņemams. Esošajiem mērķiem, izvietojumiem un atlīdzībām saglabātas sākotnējās saites. Izmaiņa attiecas uz pieņemšanu. Iepriekš saglabātas kvesta žurnāla rindas netika pārrakstītas.

Sākotnējo agrīno piedāvājumu un abus vienlaikus aktīvos variantus atkārtoja ar kvesta pieņemšanas paketēm izolētā 7.3.5.26972 serverī. Ar migrāciju pārbaudīts atteikums pirms 34682, savstarpējā izslēgšana abās secībās, iespēja mainīt variantu pēc atteikšanās, 15 oriģinālie pretinieki un atlīdzība abiem variantiem atsevišķi. Pārbaudīts spēlētāja, mājdzīvnieka un tā aizbildņa pēdējais sitiens, kā arī atteikums pieņemt otru variantu pēc faktiskas atlīdzības. Sabiedroto loka šāvēju uzvedība un klienta dialogs paliek atvērta pārbaude.

Abi kanoniskie serveri sasniedza gatavību un korekti beidzās ar izejas kodu 0 bez jaunas diagnostikas. Darba MySQL apstiprināja migrāciju `2026_12_10_21_operation_just_arrowhead.sql`, abu variantu `PrevQuestID=34682` un `ExclusiveGroup=34717`.

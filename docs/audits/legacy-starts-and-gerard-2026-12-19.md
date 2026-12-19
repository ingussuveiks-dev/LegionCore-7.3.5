# Vēsturiskie kvestu piedāvājumi un Give Gerard a Drink

Darba datos pārbaudīti agrīnie kandidāti, kuriem audits neatrada sākšanas ceļu. Zemāk minētajiem vēsturiskajiem ID nav atrasta dzīva sākšanas saite. Auditā tie piesaistīti precīziem ID un kvesta kategorijai. Ja eksportā parādās piedāvājums, rīks atstāj gadījumu izskatīšanai.

| Kvesti | Pārbaudītā vēsture |
| --- | --- |
| 6, *Bounty on Garrick Padfoot* | Vecā Northshire ķēde pēc *Brotherhood of Thieves* (18), kura ievads darba datos jau ir atslēgts. [Garrick kvesta arhīvs](https://www.wowhead.com/cata/quest=6/bounty-on-garrick-padfoot) |
| 10, 110, 113, 32 un 162, Tanaris silitīdu izpēte | Vecā Fizzledowser ķēde sākas ar izņemto *Noxious Lair Investigation* (82), turpinās caur Scrimshank un Pestlezugg un noved pie atsevišķiem Horde un Alliance ziņojuma saņēmējiem. [Scrimshank kvesta arhīvs](https://www.wowhead.com/cata/quest=10/the-scrimshank-redemption) · [Kvestu ķēde](https://warcraft.wiki.gg/wiki/Rise_of_the_Silithid_quest_chain) |
| 4267, *Rise of the Silithid* | Atsevišķs Feralas ziņojums pēc 4266. [Feralas kvesta arhīvs](https://www.wowhead.com/cata/quest=4267/rise-of-the-silithid) |
| 17 un 2202, *Uldaman Reagent Run* | Agrīnie Thelsamar un Kargath kvesti prasa vienādus 12 Magenta Fungus Caps. 17 jau bija klasificēts pēc atslēgtā 2500 priekšnoteikuma. 2202 pievienots vēsturiskajam auditam. [Alliance priekšnoteikums](https://warcraft.wiki.gg/wiki/Quest:Badlands_Reagent_Run) · [Horde kvesta arhīvs](https://www.wowhead.com/cata/quest=2202/uldaman-reagent-run) |
| 26–31 un 272, druīda Aquatic Form | Abas vecās apmācības ķēdes ar Dendrite Starblaze. Pārbaudītas iepriekšējā kvesta saites no diviem ievadiem līdz ezera un kulona pārbaudēm. [Apmācības ievads](https://www.wowhead.com/cata/quest=26/a-lesson-to-learn) · [Trial of the Sea Lion](https://www.wowhead.com/ptr-2/quest=30/trial-of-the-sea-lion) |

*Give Gerard a Drink* (16) izturēja servera pārbaudi ar esošajiem datiem. Elwynn Forest spēlētājs divreiz nopirka Refreshing Spring Water `159` pie Joshua Maclure `258` un katru reizi pie Gerard Tiller `255` to apmainīja pret vienu Shiny Red Apple `4536`. Atlīdzības pieprasījums bez ūdens un atkārtots pieprasījums pēc jau izmantotā ūdens ābolu nepiešķīra. Kvestam pietiek ar parasto tirgotāja pirkumu. Klienta logi vēl nav pārbaudīti. [Kvesta apraksts](https://warcraft.wiki.gg/wiki/Give_Gerard_a_Drink)

Visas 41 audita vienību pārbaudes izturētas. Viena un tā paša darba datu eksporta pārskatā neizsekoto sākšanu skaits samazinājās no 5591 uz 5576. Pārskatā saglabāti citi mērķu, priekšmetu un novietojumu atradumi. Nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu.

`gerard-r1` un izolētā MariaDB aizvērās ar kodu 0. Arhīvā `fixed/2026-12-18-legacy-quest-starts-gerard` ir 40 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `C0FDCBAAC5E6C684A65DB348EC40EEC6397E1656D9FE7322628CBBEC8F777946`. Izņemti četri pārbaudes būves faili, atbrīvojot 202 277 652 baitus. Dzēšanas manifesta SHA-256 ir `1C6B7C31E50C4B78E2053693C9E056C0E783C43C0B3219027ABB52E34DE481F3`. Pēc tīrīšanas pārbaudītas darba izpildfaila, konfigurācijas un jauktā diagnostikas žurnāla kontrolsummas.

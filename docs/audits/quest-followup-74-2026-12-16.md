# 74 audita ierakstu turpinājums

Pārbaudīti tieši 74 atšķirīgie kvesta ieraksti, kuri tika precizēti salīdzinājumā no `a50fbe5cf` līdz `0542469e7`. Katras rindas pašreizējais statuss ir tās sākotnējā audita tabulā. [Pirmā grupa](quest-ten-by-ten-2026-12-16-1.md) · [Otrā grupa](quest-ten-by-ten-2026-12-16-2.md) · [Trešā grupa](quest-ten-by-ten-2026-12-16-3.md)

| Jauna servera pārbaude līdz atlīdzībai | Kvesti |
|---|---|
| [Garnizona darbnīcas](draenor-crafting-work-orders-2026-12-16.md) | 36641, 36642, 36643, 36645, 36646, 36647, 37568, 37570, 37571, 37572, 37574, 37575 |
| [Arboretum aploka savākšana](jade-forest-cloud-serpent-gathering-2026-12-16.md) | 30150, 30154, 31708, 31710 |
| [Ashran fragmenti](ashran-reporting-for-duty-2026-12-16.md) | 36133 |
| [Garnizona Bronze Trial](garrison-proving-grounds-2026-12-16.md) | 37433, 37434 |
| [Ashran Domination caur Stadium Racing](ashran-continue-the-domination-2026-12-16.md) | 38924, 38926 |
| [Stormwind infiltratori un portāli](demons-among-us-reveal-2026-12-05.md) | 40593 |

Diviem vecajiem alternatīvajiem sākuma priekšmetiem pārbaudīta sākuma saite un pamata kvesta avoti. 11196 vēsturiskajam Blood of Zul’jin kritumam ir zināms izņemšanas iemesls. 29600 Mogu Pocket Lint paliek katalogā ar nedokumentētu izsniegšanas avotu. Abiem ir izvietots parastais questgiver. [Sākuma priekšmetu dati](legacy-quest-start-items-2026-12-16.md)

Ashran uzdevumus var pabeigt pa pārbaudīto Stadium Racing ceļu. Risen Spirits, Collect Empowered Ore, Ogre Fires un Ashran Excavation vēl trūkst pilnu servera kontrolieru. Papildu 40593 nodošanas saitei 100973 nav izvietota aktiera. Klienta izspēle un agrākajos auditos īpaši norādītie alternatīvie ceļi paliek pārbaudāmi. [Ashran atlikušās spēles darbības](ashran-continue-the-domination-2026-12-16.md)

Vecā boss metodes testa sagatavošanu apturēja nepārbaudīts `Player.cpp` vēsturiskais kontrolsummas ieraksts. Tā neatbilstība pastāvēja jau pirms šīs kārtas, un diagnostika saglabāta uzdevuma mapē `checks/boss-model-fixed-retry`. Mūsdienu servera testā abas faktiskās komandieru nāves, mājdzīvnieka pēdējais sitiens, kvesta atlīdzība un atkārtota izsaukuma atteikums tika pārbaudīti.

Abi darba servera kontrolstarti pabeidzās ar kodu 0. Gala izpildfaila SHA-256 ir `0219DF22E41641F2F8F88EBEB08E7A561B6AF7333A19D9860A709F1990F0818F`. `DBErrors.log` saglabāja agrākos 15 659 baitus. Pagaidu MariaDB procesi noslēdzās ar kodu 0. To pārtraukto savienojumu brīdinājumi atbilst agrīnajām testa zondes kļūmēm, kas tika izlabotas un atkārtoti pārbaudītas.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-16-quest-followup-74/` ir 506 ar kontrolsummām pārbaudīti diagnostikas faili. Noņemti 52 lieki būvējumu faili ar 1 340 971 149 baitiem. Saglabāta pēdējā pārbaudītā atjaunošanas kopija `rollback-proving`. Arhīva manifesta SHA-256 ir `0AA2B1F8364885A895520E1C5F0195615BA3D277AAB946BCB0B8C0CC9AE1E008`, dzēšanas manifesta SHA-256 ir `6C323370F538163C76F3915B6090FD650F28D1EFE94ADA35B56430EC99938507`.

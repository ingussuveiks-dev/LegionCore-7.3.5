# Words of Wind and Earth titullapa

Maelstrom grāmata **Words of Wind and Earth** spēlē atvēra tukšu lapu. Objektam `252823` bija norādīta lapa `5793`, taču darba datubāzē šīs lapas teksts bija tukšs un nākamā lapa bija `0`.

No Legion 7.3.5 TDB arhīva atjaunots oriģinālais titullapas teksts un vāka attēls, kā arī saite uz pirmo nodaļu `6122`. Pārbaudīti visi 47 esošie ieraksti no `6122` līdz `6168`. Nodaļu atbloķēšanu joprojām nosaka esošie spēlētāja nosacījumi. [Vietējais TDB 735.00 pasaules arhīvs](../../sql/base/TDB_full_735.00_2018_02_19/TDB_world_735.00_2018_02_19.sql#L3222)

Migrācija `2026_12_17_29_maelstrom_shaman_book_cover.sql` uzlikta darba `legion_world` datubāzē ar apturētu worldserver. Atkārtoti nolasīta 385 baitu titullapa, oriģinālais attēla ceļš un saite uz `6122`. Atkārtots atjauninājums mainīja 0 rindas. Maiņas SQL kontrolsumma ir `647A558523F53EEC13A76211A9B6F3F2CC74432DE148C4814CE84527EB92E0E4`. Titullapas attēlojums jāpārbauda spēlē pēc tam, kad worldserver ielādē atjaunotos datus.

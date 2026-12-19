# Aktīvo alternatīvo priekšnoteikumu spēles maršruti

Četri uzdevumi ar veciem atslēgtiem priekšnoteikumiem izturēja pārbaudi ar esošo darba kodu un datiem. Testa sākuma stāvoklī bija saglabāta aktīvā priekšnoteikuma atlīdzība. Turpmākās darbības izmantoja parastās pieņemšanas, atmešanas un atlīdzības paketes, faktiskos aktierus un standarta nāves ieskaiti.

| Uzdevums | Pārbaudītais maršruts |
| --- | --- |
| 9696 *Translations…* | Vindicator Boros pēc 9779 izsniedza vienu 24399. Atmešana to izņēma, nākamā pieņemšana izsniedza jaunu. Interrogator Elysia paņēma priekšmetu, piešķīra atlīdzību un piedāvāja 9698. |
| 13623 *Delivery for Orendil* | Evenar pēc 26473 izsniedza vienu 45025. Pārbaudīta izņemšana pēc atmešanas, atkārtota pieņemšana un faktiskā nodošana Orendil. |
| 10136 *Cruel’s Intentions* | Pēc 10392 Nazgrel pieņēma uzdevumu. Peta sitiens nogalināja Arazzius 19191/250638, dodot vienu ieskaiti īpašniekam un tiesīgam grupas dalībniekam. Abi saņēma savu atlīdzību pie Nazgrel. |
| 10400 *Overlord* | Pēc 10395 Danath pieņēma uzdevumu. Spēlētājs nogalināja to pašu pasaules pretinieku ar vienu sitienu. Katrs tiesīgais grupas dalībnieks saņēma vienu ieskaiti un savu Danath atlīdzību. |

Pārbaudīti arī visi četri atteikumi pirms priekšnoteikuma un abu Hellfire atlīdzību atteikumi pirms nāves. Pirmajā Hellfire zondē nebija ielādēta sākotnējā Arazzius laupījuma tabula, tāpēc pārbaudes radīja `DBErrors.log` ierakstus. Darba datos nolasītas astoņas sākotnējās laupījuma rindas. Tās tika ielādētas testa vidē, un visas četras `alt-*-r2` pārbaudes izgāja ar statusu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem.

Divi citi maršruti šajā izlasē jau bija pārbaudīti līdz atlīdzībai. *Securing the Supply Lines* 8280 ir pārbaudīts abās frakcijās līdz 8281 atlīdzībai. *The Scryer’s Scryer* 11490 ir pārbaudīts abās grūtībās pēc 29684, ieskaitot īsto lodi, pūķa ierašanos un saņēmēju. [Silithus pārbaude](level-50-60-quests-2026-12-01.md) [Magisters’ Terrace pārbaude](level-60-70-quests-2026-12-01.md#the-scryers-scryer-11490)

Pārbaudīto ziņojumu arhīvā `build-extractors/bin/Release/fixed/2026-12-18-active-quest-alternatives` ir 133 datnes. Manifesta SHA256 `B8EB512BAB771085A59388186575F1FEA10F57098D4BD26092D289ACA6B94C3D`. Noņemtas četras pagaidu būves datnes ar 198 834 000 baitiem. Koplietotā izolētā testa datubāze paturēta nākamajām Ashenvale pārbaudēm. Darba būve un pasaules dati šai pārbaudei palika tādi paši kā Abyssal Breach laidienā.

Seši vēl pārbaudāmie aktīvie maršruti šajā priekšnoteikumu izlasē ir 10297, 11434, 13698, 13766, 25323 un 26905. Iepriekšējo četru kvestu pieņemšanas logi un fiziskais ceļš līdz aktieriem klientā šajā kārtā netika izspēlēti.

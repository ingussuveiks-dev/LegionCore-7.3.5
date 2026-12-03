# Kota Blend (30744)

Uncle Keenbean piedāvāja kvestu un izsniedza vienu Kafa’kota ogu. No oriģinālajiem krūmiem 211454 un ogu kaudzēm 211480 varēja savākt 100 ogas, bet kvestu nevarēja nodot. 30744 nebija saņēmēja, un `Flags=0` bloķēja attālināto nodošanu. Vietējā 5.4.8 bāze saglabā 30744 karodziņus `0x10070008`. Atsevišķajam 30825 variantam 7.3.5 jau bija `0x10010008`, un tas saglabāts. [Kota Blend maršruts](https://warcraft.wiki.gg/wiki/Kota_Blend)

Dzimtā kontrole apstiprināja, ka pirms labojuma faktiskā attālinātās atlīdzības pakete atstāja 30744 pabeigtu bez nodošanas. Labotajā izolētajā pārbaudē priekšlaicīgs pieprasījums nedeva atlīdzību. Pēc savākšanas ar faktiskajiem ogu laupījuma pieprasījumiem atlīdzība patērēja 100 ogas un ar ierasto pēctecības ceļu izsniedza *A Fair Trade* un vienu saini. Atkārtots atlīdzības pieprasījums nemainīja inventāru. Turpmākā saņēmēja pārbaude aprakstīta atsevišķi. [A Fair Trade pārbaude](kota-fair-trade-2026-12-03.md)

Migrācija `2026_12_03_11_kota_blend_remote_turn_in.sql` katrā atkārtotā piemērošanā deva identisku rezultātu. Darba MySQL to uzrāda kā `RELEASED` ar SHA-1 `A02FB90C6A1EE48B30BFB281DFF9D6E33319CC5A`. Dzimtā pārbaude un darba servera gatavības pārbaude beidzās bez jauniem brīdinājumiem, kļūdām vai avārijām. Klientā vēl jāpārbauda attālinātās nodošanas logs.

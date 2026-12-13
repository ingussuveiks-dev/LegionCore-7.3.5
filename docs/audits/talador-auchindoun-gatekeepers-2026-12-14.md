# Gatekeepers of Auchindoun un The True Path

Horde Aeda Brightdawn 79978 piedāvā 34776 un 36518. Alliance Defender Illona 79979 piedāvā 34777 un 36519. Visi četri aktieri atjaunoti WoD izspēles arhīva Auchenai Precipice vietās. Dalu un Halaari vietas sakrīt abos WoD datu failos. Visu četru 26972 reljefa augstumi sakrīt līdz 0,085 jardiem.

| Aktieris | WoD ieraksts | 26972 pasaules koordinātas |
|---|---|---|
| Vindicator Dalu 79970 | `@CGUID+39303` | 2332.34, 2412.58, 126.565 |
| Soulbinder Halaari 79977 | `@CGUID+39304` | 2334.95, 2414.60, 126.566 |
| Aeda Brightdawn 79978 | `@CGUID+26004` | 2319.82, 2369.62, 126.644 |
| Defender Illona 79979 | `@CGUID+61166` | 2397.33, 2409.49, 126.644 |

Sākotnējām izvēlnēm 16447 un 16448 atjaunotas abas dueļu izvēles. Tās lieto abus sākotnējos tekstu ierakstus 81956 un 107195. Ar aktīvu savas frakcijas uzdevumu izvēle sāk īstu kauju. Dalu un Halaari padodas bez nāves, un tuvākie atbilstošie grupas biedri saņem katra pretinieka ieskaiti. Izmantoti zināmo spēju nosaukumiem atbilstošie 26972 burvestību ieraksti un oriģinālie runas ieraksti. Spēju intervāli un padošanās slieksnis ir rekonstrukcija, jo sākotnējais kaujas skripts nav atrasts. [Dalu spējas](https://warcraft.wiki.gg/wiki/Vindicator_Dalu) · [Halaari spējas](https://warcraft.wiki.gg/wiki/Soulbinder_Halaari) · [WoD dueļu secība](https://www.wowhead.com/quest%3D34777/gatekeepers-of-auchindoun)

Pēc attiecīgā dueļu kvesta nodošanas un Draenor garnizona izveidošanas tas pats aktieris piedāvā *The True Path*. Sākotnējās 171202 un 171221 atlīdzības burvestības piesaista atbilstošo 207 sekotāju. Pārbaudīts atteikums pirms dueļu atlīdzības un pirms garnizona izveidošanas. [Alliance maršruts](https://www.wow-pro.com/alliance-talador-source-code/) · [Horde sekotājs](https://www.wowhead.com/quest%3D36518/the-true-path)

Pārbaudītas abas frakcijas, īstās sarunas, spēlētāja, mājdzīvnieka un aizbildņa izšķirošie sitieni, abi pretinieki dzīvi pēc padošanās un pa vienai ieskaitei. Tuvais grupas biedrs saņēma abas ieskaites. Attālais tās nesaņēma. Pirmā kaujas pārbaude atklāja, ka `RewardPlayerAndGroupAtEvent` šai mērķu formai atgriežas jau pēc ieskaites izaicinātājam. Labojumā lietota katra atbilstošā dalībnieka parastā ieskaite ar sākotnējā aktiera GUID. Katram uzdevumam pārbaudīta viena atlīdzība.

Sākotnējā zonde pierādīja trūkstošos aktierus. Tās garnizona misiju tabulas ielāde bija platāka par zondes kvestu atlasi, un tika sašaurināta. Pēc kandidāta un uzliktās migrācijas pārbaudes nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Abu kanonisko serveru palaišana izdevās, un tie korekti apstājās ar kodu 0. Klientā vēl jāapstiprina runas, abu dueļu temps un sekotāja parādīšanās garnizona saskarnē.

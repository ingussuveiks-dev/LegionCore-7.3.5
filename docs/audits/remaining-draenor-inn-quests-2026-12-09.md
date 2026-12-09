# Draenor viesnīcas atlikušie priekšmetu kvesti

Viesu piedāvājumus atjaunoju Lunarfall un Frostwall rotācijā. Katrs
pirmreizējais kvests atver sava viesa dienas kvestu pēc atlīdzības.
Dienas nosacījums paliek spēkā jaunām pieņemšanām. Pabeigtu kvestu
var nodot pēc viesu maiņas. Viesu stāvvietas un rotācijas dienas ir
rekonstruētas. Stāvvietu augstumu pārbaudīju abu frakciju ēku
modeļos visos trīs līmeņos un sešos laukumu variantos.
[Vēsturiskais viesu un kvestu saraksts](https://www.wowhead.com/guide/garrisons/buildings/guide-to-the-garrison-lunarfall-inn-frostwall-tavern)

Pārbaudīju īstās pieņemšanas, atvēršanas, laupījuma un atlīdzības
paketes. Alliance ceļi sasniedza abas atlīdzības Heroic režīmā,
Horde ceļi sasniedza abas Mythic režīmā. Pārbaudīju gan priekšmetu
pirms bosa, gan bosu pirms priekšmeta, kā arī atmešanu, atkārtotu
pieņemšanu, dienas atiestati, personīgo priekšmeta laupījumu grupā un
ieskaiti pēc mājdzīvnieka pēdējā sitiena. Katrā grupas pārbaudē abi
tiesīgie spēlētāji saņēma savu priekšmetu no viena objekta. Gamon
pārbaudīti abi *Iron Limbcleaver* izvietojumi, arī avārijas vietā pēc
testa pārvietošanas. Pilnie cietumu maršruti, kameras un viesu
attēlojums vēl jāpārbauda klientā.
[Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Divas migrāciju piemērošanas izolētajā datubāzē deva vienādu
rezultātu bez brīdinājumiem. Darba MySQL atkārtotais nolasījums
sakrita ar pārbaudītajiem datiem. Abi darba serveri un privātā MariaDB
korekti izslēdzās ar kodu 0, bez jaunām avārijām, kļūdām, brīdinājumiem
vai `DBErrors.log` ierakstiem. Darba `worldserver.exe` SHA-256 ir
`EC0E0C7A35131EEDEC3F58600D0E8997A5B7EACF6F3C3CA8D8DD40382459DDA0`.

Arhīvā `fixed/2026-12-09-remaining-inn-quests/` ir 68 pārbaudītas
kopijas. Manifesta SHA-256 ir
`F0AC98227B403309779DCAC1F14E51FEA822BD78CF03D602ECE64ABE232C3D6B`.
Noņēmu 20 pagaidu būves failus, atbrīvojot 2 187 950 213 baitus.
Dzēšanas manifesta SHA-256 ir
`D4800250E86FFFB17DA28F776DFFEB9A8D009BCF08FEBEEF6011C18F744B9699`.
Saglabāta iepriekšējās būves atrites kopija.

| Viesis | Kvesti | Pārbaudītais priekšmeta avots un boss | Vēsturiskā izvietojuma rinda | Darba migrācijas SHA-1 |
| --- | --- | --- | --- | --- |
| Olaf | Time-Lost Vikings 37153, Like A Dwarf In A Mine 37229 | Olaf’s Shield 237461, Bloodmaul Slag Mines, Gug’rokk. Gug’rokk esošais Mythic izvietojums publicēts kopīgajā fāzē | 6730411 | C756FDC7B9FC11CFBE17C6D1639AEBBF88347F54 |
| Moroes | Feeling A Bit Morose 37157, Bloody Expensive 37230 | Horribly Acidic Solution 237462, Iron Docks, Skulloc | 83194477 | 9E8A1A8BED4469E3B9C0FCE653AA960980283E04 |
| Fleet Master Seahorn | The Brass Compass 37155, The Search Continues 37231 | Strange Brass Compass 237463, Iron Docks, Skulloc | 83194426 | B96EDB1B4D324878E2D2DB8E89605A27E9F48A86 |
| Sunwalker Dezco | Gloriously Incandescent 37158, The Dark Within 37234 | Sun Crystal 237466, Skyreach, High Sage Viryx. Izmantota Legion izvietojuma rinda, kas sakrīt ar darba datiem | 105699 | 6343314E8B36ACEF0C4B28B08CFA7C5EE6F519D9 |
| Skylord Omnuron | Aviana’s Request 37159, A Plea to the Sky 37235 | Pristine Plumage 237467, Skyreach, High Sage Viryx | 83192925 | 17E8D58497E505330BB3715C850D70A4A83DEDE6 |
| Finkle Einhorn | Family Traditions 37161, Like Father, Like Son 37236 | Finkle’s Improved Skinner 237468, Upper Blackrock Spire, Warlord Zaela | 5644015 | 0607A8A9DF6D2382916F57490306CCB145BBF421 |
| Highlord Darion Mograine | Shadowy Secrets 37163, Secrets of Soulbinding 37238 | Void Totem 237470, Shadowmoon Burial Grounds, Ner’zhul | 19723217 | FD569C389A17DD7F3B3CDE0CF9151B2343C868B0 |
| Zen’kiki | Cenarion Concerns 37165, The Leaf-Reader 37240 | Strangely-Glowing Frond 237472, The Everbloom, Yalnu | 83194495 | F578661C28818045D7AC7719AFE9E8F424CB1F59 |
| Lorewalker Cho | Titanic Evolution 37166, Lessons of the Past 37241 | Overgrown Artifact 237473, The Everbloom, Yalnu | 83194494 | 404B3FA61B8F469A19497412261ED91C21C8CCD0 |
| Gamon | Cleaving Time 37160, An Axe to Grind 37243 | Iron Limbcleaver 237475, Grimrail Depot, Skylord Tovra | 83194318 un 83194319 | 3D1D937C30A1780046BF76F22D900AA9421798FD |

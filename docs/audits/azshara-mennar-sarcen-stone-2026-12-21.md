# Mystery of the Sarcen Stone (14216)

Pēc Selwyn atmiņas pabeigšanas un `14215` attālinātās nodošanas spēlētājs pieņem `14216` no saņemtā piedāvājuma. Ezera dzelmē esošā Ancient Stone Cask `195513/34758` izmanto slēdzeni `1691` un izsniedz vienu Sarcen Stone `48921`. Sākotnējā būvē garāmgājējs bez kvesta varēja atvērt šo lādi ar tukšu laupījumu un iedarbināt tās atjaunošanās taimeri. Savāktais akmens palika somā pēc kvesta atmešanas.

Konkrētajai lādei tagad izmanto esošo kvestu lāžu pārbaudi. Atvēršanai vajag aktīvu, nepabeigtu `14216` un vēl nepieciešamu akmeni. Saglabāta vietējā slēdzene, atjaunošanās laiks, lādes izvietojums un laupījuma tabula. Kvesta atmešana izņem vienu savākto akmeni. Iepriekšējā kvesta gredzenam `48835` turpina piemērot esošo priekšmetu apstrādi.

## Servera pārbaudes

- `NativeAzsharaMennarMemories.cpp` sākotnējā būvē atsevišķi reproducēja tukšās lādes atvēršanu un akmeni, kas palika somā pēc atmešanas. Labotajā būvē spēlētājs sāka pie Malynea, sarunājās ar Kalytha un Selwyn, pabeidza `14215` un pieņēma īsto `14216` piedāvājumu. Garāmgājējs nevarēja atvērt lādi, un nākamajā darbībā spēlētājs ar kvestu to atvēra ar vietējo slēdzenes burvestību un paņēma vienu akmeni ar parasto laupījuma pieprasījumu.
- Atmešana izņēma akmeni. Malynea ļāva pieņemt kvestu atkārtoti, un tā pati lāde pēc zondē paātrinātās parastās atjaunošanās izsniedza vienu akmeni. Malynea pieņēma atlīdzības izvēles paketi un izsniedza atlasīto `QuestPackage` priekšmetu. Akmens un gredzens somā nepalika, un pēc atlīdzības lāde vairs neatvērās. Pagaidu testa tēlu kvestu, somu un priekšmetu ieraksti pēc pārbaudes izņemti.
- Sākotnējais mēģinājums atvērt lādi uzreiz pēc garāmgājēja atvēršanas reproducēja servera brīdinājumu par objektu atjaunošanās laikā. Sākotnējā un labotā pilnā zonde beidzās bez jauniem brīdinājumiem, kļūdām vai avāriju ziņojumiem. Divās starppārbaudēs precizēts migrācijas ceļš un zondes objektu atjaunošanas intervāls. Darba servera lādes atjaunošanās laiku nosaka esošais datu ieraksts.
- Zondes un gala saistīšanas atbildes failos pārbaudīti tie paši `GameObject.obj` un `Player.obj`. Darba `worldserver.exe` pārbaudīta konkrētās lādes un kvesta pārbaude un viena akmens noņemšanas ieraksts. SHA-256 ir `8D2B848B0E2F006D3F3B8E4921D3E8A15F969CE1A7617DA00D801B14C203DB23`. Darba serveris sasniedza gatavību un pabeidza darbu ar kodu `0`. Pēc palaišanas nebija jaunu servera brīdinājumu, `DBErrors.log` ierakstu vai avāriju ziņojumu. Darba datu nolasījums apstiprināja sākotnējo lādes slēdzeni, izvietojumu un laupījumu.
- Atjaunotajā 1.–100. līmeņa katalogā ir 23 748 kvesti pārbaudes tvērumā un 22 106 iespējojami kvesti. Visas 54 kataloga pārbaudes izgāja.
- Lokāli `build-extractors/bin/Release/fixed/2026-12-21-mennar-sarcen-stone/` arhivēti 113 pārbaužu faili ar SHA-256 manifestu `504C74516AC5DF2A5DA93A4963180616F5D29770AC2B163C6CEBCCF192F605BB`. Vecās un pagaidu būvēs noņemti deviņi faili ar kopā 492 310 426 baitiem. Dzēsto failu manifesta SHA-256 ir `588FC1FA355E8ECA48C11BCF447C8A905EFB8E321331896EC6165F2E0C20BD73`. Saglabātas divas jaunākās atjaunošanas kopijas un gala saistīšanā lietotie objekta faili.

## Klienta pārbaudes

Jāpārbauda īstā zemūdens pieeja ar peldēšanu, lādes izcēlums un atvēršanas animācija, mijiedarbība divos klienta logos, parastais atjaunošanās laiks un Malynea nodošanas un atlīdzības logs. Servera zondē tēli tika pārvietoti uz izvietojumu pie lādes. [Iepriekšējais Lake Mennar kvests](azshara-mennar-memories-2026-12-21.md)

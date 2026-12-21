# Taking Care of Business 14138

Pārbaudīts agrīnais Kezan maršruts no Sassy Hardwrench 34668 izvietojumā 189797 līdz Foreman Dampwick 34872 izvietojumā 190817. Darba dati izsniedz vienu *Sassy’s Incentive* 60203 un prasa to nogādāt Dampwick. Šim priekšmetam darbojas esošā izsniegto priekšmetu apstrāde.

Servera zonde lietoja norādītos spēles tēlus un īstās pieņemšanas, atmešanas un atlīdzības paketes. Dampwick nākamais uzdevums 14069 bija slēgts pirms nodošanas. Sassy izsniedza vienu priekšmetu, atmešana to izņēma, un atkārtota pieņemšana izsniedza vienu jaunu eksemplāru. Dampwick nodošanā patērēja 60203 un atvēra *Good Help is Hard to Find*. Zonde ielādēja esošos kvesta sākuma un beigu skriptus. Atlikto beigu darbību attēlojums jāpārbauda spēles klientā.

Pārbaude izmantoja jau uzliktās `c455f39fc` servera būves saistīšanas ievadus. Tās laikā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Privātā datubāze apstājās ar kodu 0, un testa tēla ieraksti izņemti. 25 diagnostikas datnes arhivētas `build-extractors/bin/Release/fixed/2026-12-21-kezan-taking-care/`. Arhīva manifesta SHA-256 ir `5D8B6833AECD6450FB23F4436A899852F090318B26C5C8D87DFA5DBC8692EC57`. Noņemtas trīs testa būves datnes, kopā 65 912 168 baiti.

Klientā vēl jāpārbauda abi sākotnējie marķieri, dialogs un Dampwick noslēguma darbību attēlojums.

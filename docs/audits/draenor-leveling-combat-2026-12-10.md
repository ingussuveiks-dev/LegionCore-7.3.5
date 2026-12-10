# Draenor kaujas kvestu pārbaudes līdz atlīdzībai

Zonde izmantoja `7.3.5.26972` datus, kvesta pieņemšanas un atlīdzības paketes, darba datos izvietotos aktierus un parasto bojājumu un nāves apstrādi. Iepriekšējo kvestu atlīdzības sākumstāvoklī bija iestatītas atbilstoši pārbaudāmajam variantam. Starp cīņas un nodošanas vietām zonde pārvietoja testspēlētājus. Spēlētāja, mājdzīvnieka un spēlētāja aizbildņa pēdējie sitieni pārbaudīti pa īsto ieskaites ceļu. Atlīdzību pakotnēm zonde izvēlējās konkrētu personāžam derīgu priekšmetu un pārbaudīja tā saņemšanu.

| Kvests | Frakcija | Parastie mērķi un nodošana |
| --- | --- | --- |
| 33120 A Curse Upon the Woods | Alliance | Desmit `73101` ieskaites no oriģinālajiem Cursed Woods ienaidniekiem un nodošana pie Delas Moonfang `72623`. |
| 33582 Kura’s Vengeance | Abas | Wing-Guard Kuuan `75353`, nodošana pie Kura `75324`. |
| 33740 Burning Sky | Abas | Divpadsmit `75283` ieskaites no trim Adherent veidnēm, nodošana pie Barum `75913`. [Labojuma audits](talador-burning-sky-2026-12-10.md) |
| 33828 The Master Siegesmith | Horde | Pēc `33785` un `33826` uzveikts Uratok `76594`, saņemta pakotnes `529` atlīdzība pie Frostwolf Champion `72940`. |
| 33884 Sher’KHAAAAAAANNNN! | Abas | Astoņi Sharpfang Stalker `76685` un viens Sher’khaan `76687`, nodošana pie `76826`. |
| 34066 Savage Vengeance | Horde | Desmit Iron Thunderguard `77147`, pakotnes `541` atlīdzība pie `77210`. |
| 34075 Vul’gath’s End | Horde | General Vul’gath `77104`, pakotnes `540` atlīdzība pie `77210`. |
| 35023 Echoes of the Past | Abas | Astoņas `80905` ieskaites no oriģinālajiem Tormented Echo un Void-Crazed Spirit, nodošana pie Dahaka `80866`. [Labojuma audits](nagrand-echoes-of-the-past-2026-12-10.md) |
| 35024 Golmash Hellscream | Abas | Abi `35022` un `35023` priekšnoteikumi, Golmash `80747`, pakotnes `537` atlīdzība pie Gar’rok `80864`. |
| 35259 Sol Sisters | Abas | Veoryx `81933` un Krashyx `81934`, nodošana pie Inactive Apexis Destroyer `82123`. |
| 35640 Vengeance for the Fallen | Alliance | Septiņi Fungal Lurcher `80714`, nodošana pie `82476`. |
| 35644 Mercy for the Living | Alliance | Seši Fungus Covered Shambler `80721`, pakotnes `464` atlīdzība pie `82476`. |

Visi 18 frakciju varianti atkārtoti izpildīti ar sākumā izvēlētu aizbildņa pēdējo sitienu un ar parasto spēlētāja un mājdzīvnieka kombināciju. Vēl viena visa komplekta pārbaude svaigā MariaDB sesijā pabeigta bez jaunas diagnostikas. Agrīnajā *Burning Sky* zondes avārijā astoņi datubāzes savienojumi pārtrūka vienā sekundē. Sākotnējais izolētās MariaDB žurnāls un zondes steks ir saglabāti ar pārbaudītām kontrolsummām.

Klientā vēl jāpārbauda pasaules pārejas, kauju pilnā norise, balsis, gaismas efekti un dialogi. Vairāku spēlētāju grupas izspēle paliek atsevišķa pārbaude.

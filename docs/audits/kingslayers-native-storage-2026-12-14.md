# Kingslayers devītā posma ieskaite

Spēlētājs saņēma dunčus no sākotnējā 251107 objekta un tos uzlika, bet *Wield the Kingslayers* palika 0/1. Sākotnējais koda ceļš ieroča ainai gaidīja konkrētā objekta laupījuma aizvēršanas notikumu. Spēlētāja ekrānattēli apstiprina priekšmeta saņemšanu un neieskaitītu posmu. Klienta laupījuma pakotņu ieraksts no šī mēģinājuma nav pieejams.

Tagad prasījums sākas, kad parastā laupījuma izsniegšana patiešām ielikusi 128870 īpašnieka inventārā no šī paša aktīvā scenārija objekta. Tas saglabā priekšnieka un scenārija priekšnosacījumus, aktīvā kvesta piederību, vietējo 215112/215114/215113 secību, aprīkojuma un specializācijas noteikumus un sākotnējo 51616 ieskaiti. Atkārtota laupījuma aizvēršana jau aktīvam prasījumam nepalaidīs otru ainu.

Kontrolētajā servera koda pārbaudē īstais laupījuma glabāšanas fragments sasniedza ainu bez laupījuma aizvēršanas. Pārbaudīta arī identitātes neatbilstība, pilna soma un atkārtota aizvēršana, abi kvestu ID, posma un kvesta nosacījumi, pēcspēles dialogs un pasaules sakopšana. Darba build saistīts ar jaunajiem `Player.obj` un `Kingslayers.obj`. Darba serveru palaišanā nebija jaunu servera kļūdu, avāriju vai rindu `DBErrors.log`.

Pēc spēlētāja lūguma apturētā serverī izņemts konkrētais uzvilktais Kingslayers pamatduncis un tam piesaistītais otrs duncis. Pārbaudītais saglabātais ieejas punkts tagad atver jaunu scenārija instanci, un kvesta 42627 žurnāla ieraksts ir aktīvs ar atiestatītiem šī kvesta mērķiem. Pārbaudīts, ka ierakstā vairs nav neviena no abiem dunčiem. Sākuma posma atvēršana, devītā posma aina un portāls vēl jāpārbauda klientā.

## Pārbaude spēles klientā

15. decembrī spēlētājs atkārtotā izspēlē sasniedza devīto posmu. Ekrānattēlā redzams pareizais 108325 dunču izskats pirms laupījuma paņemšanas. Spēlētājs apstiprināja, ka paņemšanas animācija atskaņojās un mērķis ieskaitījās. Pēc portāla izmantošanas spēlētājs nonāca Dalaran. Darba `Crashes` mapē nebija avāriju un `DBErrors.log` saglabāja 15 374 baitus. Kvesta nodošana Dalaran un konkrētais laupījuma aizvēršanas pakotņu brīdis šajā pārbaudē nav apstiprināti.

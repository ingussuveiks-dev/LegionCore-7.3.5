# Jorach atlikušo Rogue artefaktu izvēle

Pēc *The Unseen Blade* nodošanas lietotājs pie Lord Jorach Ravenholdt joprojām redzēja trīs aktīvas izvēles. Darba datu lasījums apstiprināja *A Worthy Blade* 40840 un *The Unseen Blade* 42627 atlīdzību. Izvēli 262 ar atbildēm 568–570 abi servera apstrādes ceļi līdz šim izlaida no artefaktu izvēļu nosacījumu pārbaudes.

Saraksta sūtīšana un izvēles saņemšana tagad pārbauda vienus un tos pašus nosacījumus. Kingslayers izvēle pazūd pēc jebkura no abiem fināliem 42504 un 42627, Dreadblades pēc 40849 un Fangs of the Devourer pēc 41924. Ieskaita gan pabeigtu kvestu, kas vēl gaida nodošanu, gan jau saņemtu atlīdzību. Ieroča klātbūtne somā pati par sevi izvēli neizslēdz. Pārbaudīti darba datubāzes atbilžu un burvestību pāri 568/201345, 569/201346 un 570/201347.

Kompilēti `Player.cpp` un `MiscHandler.cpp`, pārbaudīti to gala arhīva ieraksti un saistītās funkcijas kartē. Darba `worldserver.exe` SHA-256 ir `46D21F161FE3E569F62C5C2D26839A5B8D450E7B051677A410AB12A8E08957A1`. Serveri bija apturēti. Migrācija 06 ievietota pēc binārā faila pārbaudes, tās SHA-1 ir `3BCE9DD2E0E83B2C90D51C4C3AE46874944FDBAA`. Pirms klienta pārbaudes avāriju mapē nebija ziņojumu. Aktīvās spēles laikā netika palaista atsevišķa zonde. Jāpārbauda abi atlikušie piedāvājumi un izvēlētā ceļa sākums klientā.

Pēc lietotāja starta migrācija reģistrēta kā `RELEASED` ar paredzēto SHA-1. Darba datos nolasīti seši izvēlnes un astoņi atbilžu nosacījumi. Palaišanā netika pievienoti jauni `DBErrors.log` ieraksti vai avāriju ziņojumi.

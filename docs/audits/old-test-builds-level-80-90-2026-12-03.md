# Novecojušo pārbaudes būvējumu tīrīšana

Noņemti četri iepriekšējie pārbaudes būvkatalogi `build-autodetect-check`, `build-default-check`, `build-extractors/verify-release` un `build-extractors/verify-artifact-shop`, kā arī aizstātās `blood-rollback` un `tidemist-rollback` izpildfailu un saišu karšu kopijas. Tuvākā iepriekšējā pasaules servera versija ar tās saišu karti palika `wayward-rollback`.

Kopā izdzēsti 1 555 faili ar 487 401 247 baitiem. Pirms dzēšanas pārbaudīti 111 *Blood Is Thicker* un Tidemist Cap diagnostikas arhīva faili. Saglabāti abu CMake konfigurēšanas pārbaužu žurnāli. Kanonisko izpildfailu, saišu karšu, konfigurāciju, sertifikātu, DLL un jauktā `DBErrors.log` SHA-256 sakrita pēc tīrīšanas. Pasaules un autentifikācijas serveri bija apturēti, un kanoniskajā `Crashes` mapē bija un palika nulle failu.

Lokālais dzēšanas manifests ir `build-extractors/bin/Release/fixed/2026-12-03-retired-validation-configurations/removed.ndjson`, SHA-256 `F3A881425A3579B5B83B21DF4D843933AC2636D316C6C48AF89423B70C0F1195`.

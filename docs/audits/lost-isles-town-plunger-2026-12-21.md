# Lost Isles — Town-In-A-Box (14245)

## Labojums

Plunžeris 201938/63398 varēja iedarbināt lēcienu ar burvestību 68938 pirms kvesta pieņemšanas, lai gan mērķa ieskaiti spēlētājs nesaņēma. Objekta datos norādītais nosacījums 9024 vietējā 7.3.5 nosacījumu tabulā nebija atrodams, un šī tipa objekta lietošana to nepārbaudīja pirms burvestības.

World migrācija piesaista plunžerim skriptu, kas pārbauda dzīvu spēlētāju ar aktīvu, nepabeigtu kvestu 14245, sasniedzamību, redzamību un atbilstošu fāzi. Apstiprināta lietošana turpinās pa tā paša objekta sākotnējo ceļu. Burvestība 68938 iedarbina lēcienu 68935 un ieskaita mērķi 38024. Pēc pabeigšanas sākotnējā aura 68750 parāda Foreman Dampwick 36471/240801, pie kura kvestu var nodot.

## Servera pārbaudes

- Pirms labojuma lietošana pirms kvesta pieņemšanas uzlika lēciena auru 68935. Pēc labojuma tādā pašā pārbaudē serveris neuzlika auru, nesāka lēcienu un nepiešķīra ieskaiti.
- Pēc īstas kvesta pieņemšanas no Foreman Dampwick 36470/240739 tā paša plunžera lietošana piešķīra vienu ieskaiti un ieslēdza fāzi 2048. Spēlētājs serverī nodeva kvestu Foreman Dampwick 36471/240801.
- Pārbaudījām skripta sasaisti kanoniskajā izpildfailā un migrāciju dzīvajā world datubāzē. Objekta veids 22, burvestība 68938 un izvietojums 63398 sakrita ar pārbaudes datiem. Migrācija reģistrēta kā RELEASED ar SHA-1 4ADE1F8B75EE53A40605C6281433AE0E53A215B3.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda plunžera lietošana pirms un pēc kvesta pieņemšanas, lēciena animācija, pilsētas parādīšanās un kvesta nodošana pie Foreman Dampwick.

# Tethys pasažiera sēdvieta Dead Man’s Bay

Spēlētājs pirmajā Dreadblades posmā varēja uzlēkt uz Fleet Admiral Tethys. Kartei 1545 paredzētais Tethys 102179 izmanto transportlīdzekli 4563. Sēdvietā 0 native pasažieris ir Crackers 102184. Tethys klikšķa burvestībai 46598 trūka pasažiera nosacījuma. Pirmajā posmā spēlētājs dodas garām sargiem līdz First Mate DeGauza uz Horizon’s Edge. [Dreadblades norise](https://www.wowhead.com/guide/artifact-weapons/the-dreadblades)

55. migrācija pieļauj 46598 klikšķi tikai NPC 102184. Spēlētāja izvēlnes iespēja un servera klikšķa apstrāde izmanto to pašu nosacījumu. Iekšējā pasažiera uzlikšana joprojām izmanto Crackers sākotnējo sēdvietu un `EnterVehicle`. Migrācijas tvērums ir scenārija Tethys 102179.

Atsevišķā SQL sesijā uzlikta viena nosacījuma rinda un pārbaudītas esošās četru Tethys variantu klikšķa un pasažieru piesaistes. Serveris strādāja spēlētāja sesijai, tādēļ migrācija paredzēta nākamajai parastajai palaišanai. Spēlētāja klients vēl nav apstiprinājis pazudušo iekāpšanas iespēju un redzamu Crackers pēc migrācijas.

# The Dreadblades tempļa sabrukums

Līdzšinējais Raging Current 360457 skripts pārbaudīja tuvumā esošu dzīvu Dread Squallshaper un pēc tam sāka sarunu 1160. Tas nepalaida atlūzu ainu. Trīs īstie Squallshaper 102298 izvietojumi ir 360454–360456. Kartē 1545, fāzē 6199, jau ir 22 *Falling Debris* objekti ar izvietojumiem 133682–133703 un veidnēm 247353–247355.

Instances nāves apstrādātājs `OnUnitDeath` tagad fiksē katra no šiem trim aktieriem faktisko nāvi scenārija 1012 ceturtajā posmā. Nāves ieskaita neatkarīgi no tā, vai pēdējo sitienu izdara spēlētājs vai viņa aizbildnis. Pēc trešās nāves esošie atlūzu objekti kļūst redzami, Raging Current noņem *Rising Tide* 201981 un *Torrent* 201992 un izpilda esošo nāvi un sarunu. Atkārtoti nāves paziņojumi atlūzu ainu neiedarbina vēlreiz. Spēlētājs tālāk pats nonāk pie Elizas sākotnējā 48538 sprūda.

No uzstādītā 26972 klienta nolasītajiem lielo, vidējo un mazo atlūzu modeļiem ir trīs 8333 ms `Stand` variācijas. Labojums izmanto šos jau izvietotos modeļus. Atsauces kadrā ap 12:15 redzami arī zeltaini apļi uz grīdas. To burvestības saikne ar scenāriju vēl nav apstiprināta. Klientā jāpārbauda atlūzu redzamība, to sākuma brīdis un izskats. [Lietotāja atsauces kadrs video](https://www.youtube.com/watch?v=147d9Uv84xc&t=735s)

Gala saites kartē pārbaudīti atjaunotie `instance_class_art_scenarios.obj` un `Dreadblades.obj`. Darba `worldserver.exe` SHA-256 ir `448FB4DFB10CC584A6EA110AB567BDC8892853D1B33EAB9A2049A7B86DF8EC73`. Pirms lietotāja palaišanas saglabāts avāriju saraksts un abu servera žurnālu izmēri. Atsevišķa servera palaišana un automātiska spēles zonde šajā aktīvajā klienta izspēlē netika veikta.

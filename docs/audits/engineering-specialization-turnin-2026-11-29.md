# Goblin Engineering (29475) un Gnomish Engineering (29477)

Franklin Lloyd, Danwe, Ockil un Tana Lentner ir abu Engineering specializāciju nodošanas adresāti. Sākotnējās veidnēs trūka `UNIT_NPC_FLAG_QUESTGIVER`, tāpēc parastais servera paketes apstrādātājs pie viņiem noraidīja pabeigtu kvestu. Atjaunots tikai nepieciešamais karogs četriem jau piesaistītajiem treneriem.

Native pārbaudē ar īstajiem novietojumiem un `QuestGiverChooseReward` katrs no četriem treneriem pieņēma kvesta materiālus. Serveris iemācīja izvēlēto `20222` vai `20219` specializāciju. Pārbaudīta prasme 190, abu specializāciju savstarpējais ierobežojums un prasīto materiālu izņemšana. Materiāli zondei tika sagādāti kā sākuma stāvoklis. Klienta marķieru attēlojums un materiālu izgatavošana nav bijuši šīs zondes daļa. [Native pārbaude](../../tools/tests/EngineeringTurnInNative.cpp)

Migrācija `C5338D7AA695F6AF33E714D96569034A9F0CABF2` ir `RELEASED`. Darba serveris sasniedza gatavību un korekti noslēdzās. Pabeigtajās sākotnējā un labotā varianta pārbaudēs nav jaunu avāriju, `DBErrors` ierakstu vai brīdinājumu.

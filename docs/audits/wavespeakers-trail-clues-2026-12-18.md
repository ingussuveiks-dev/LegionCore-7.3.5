# Wavespeaker’s Trail norādes

Spēlētājam ar aktīvu 43645 kartē rādījās Erunaka punkts, bet neviena no trim norādēm nebija izvietota darba datubāzē. Ekrānattēlā atvērtais `Broken Prong` 203140 ir cita Vashj’ir objekta veidne. [Legion laika kvesta norādes](https://www.wowhead.com/quest=43645/wavespeakers-trail)

Native POI X un Y saglabāti katrai norādei. Izvilktajā kartes ģeometrijā pie šiem punktiem grīda bija attiecīgi `-595.904`, `-594.514` un `-610.004`. Žurnāla punktā bija arī vairāki augšējie stāvi. Izvēlēta zemākā grīda atbilstoši tās pašas telpas NPC augstumam un vēsturiskajām norādēm. Objekti atrodas nedaudz virs grīdas.

| Norāde | Izvietojums | Ieskaite |
| --- | --- | --- |
| Adelee’s Staff | 940645 pie `-7180, 4717, -595.88` | 221238 ieskaita 111102 un sāk sarunu 3122 |
| Ancient Wavestone | 252304 pie `-6584, 4782, -594.48` | Esošā 10. tipa objekta 252304 ieskaite |
| Adelee’s Journal | 940646 pie `-6932, 5077, -609.95` | 221250 ieskaita 111104 un sāk sarunu 3123 |

Abām NPC veidnēm bija vieni un tie paši divi vispārīgie redzamības modeļi. Zizlim un grāmatai izmantoti esošie redzamie `GameObjectDisplayInfo` 12162 un 560. Jaunie objekti izmanto stock 10. tipa lietošanu un vietējo `GameObject::CastSpell` pašmērķa ceļu. Nosacījumi prasa dzīvu šamani ar aktīvu 43645 un liedz atkārtotu sarunu un ieskaiti pēc attiecīgā mērķa izpildes. Savākšanas secība ir brīva. Katram kartes punktam ir savs `BlobIndex` un īstais `QuestObjectiveID`. Nodošanas punktu nodrošina esošais `ObjectiveIndex=-1`.

Izmaiņas ielādētas darba MySQL, kad lietotāja serveris bija apstādināts. Atkārtoti izpildot migrāciju, saglabājās tie paši trīs objekti, trīs mērķa punkti, nodošanas punkts, desmit klikšķa burvestību nosacījumi un atjaunotā norāde. Kanoniskās būves maiņa nebija vajadzīga. Klientā vēl jāpārbauda atzīmes, modeļi, sarunas, visi trīs klikšķi un nodošana.

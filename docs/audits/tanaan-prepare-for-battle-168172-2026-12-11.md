# Prepare for Battle un burvestība 168172

*Prepare for Battle* 35005 un 35019 serverī ieskaita 30 ieročus un izsniedz atlīdzību. Atlīdzības burvestība 159390 izsauc 168172 un serveris ziņo, ka šo burvestību nepazīst. Tās sākotnējais efekts paliek atvērts.

## WoD katalogi un pakešu pierādījumi

Pārbaudīju pilnus `Spell.dbc` un `SpellEffect.dbc` failu pārus WoD būvēs 18379, 18738, 19034, 19116, 19243, 19678, 19865, 20779 un 21742. Katrā failā salīdzināju galvenē norādīto rindu un virkņu izmēru ar faktisko garumu. 18379 ir 159390 rinda 223246 ar efektu 215 un bāzes vērtību 4. 18738 un vēlākajās pārbaudītajās būvēs tai pievienota rinda 238031 ar efektu 140, spēlētāja mērķi 25 un `EffectTriggerSpell=168172`. Nevienā no pilnajiem pāriem nav 168172 burvestības vai efektu ar šo vecākburvestības ID. 19116 un 19243 attiecīgie faili ir identiski. [18379 efekti](https://wago.tools/api/casc/801787?download&version=6.0.1.18379) · [18738 efekti](https://wago.tools/api/casc/801787?download&version=6.0.1.18738) · [21742 burvestības](https://wago.tools/api/casc/841662?download&version=6.2.4.21742) · [21742 efekti](https://wago.tools/api/casc/801787?download&version=6.2.4.21742)

WoD apraksts 159390 attiecina uz atlikušo klases spēju atbloķēšanu. Efekts 215 nosauc šo uzdevumu arī 7.3.5 kodā. Šie pierādījumi apraksta 159390, bet neatklāj atsevišķā 140. efekta izsauktās burvestības darbību. WoD TrinityCore 6.01–6.04 un Legion 703.00/720.00 SQL arhīvu burvestību tabulās un vietējā `6.2.4/21742` kodā definīcijas nav. Atrastie lokālie pakešu ieraksti nesedz attiecīgo WoD atlīdzības brīdi.

## Video

2015. gada Horde ierakstā apskatīju atsevišķus sākuma un ieroču vākšanas kadrus un nodošanas posmu ap 2:45–2:55. Spēlētājs atgriežas pie Thrall. Pēc atlīdzības redzama draudzīgo NPC grupas kustība pa karjera ceļu. Vēlākā Alliance ierakstā apskatīju sākumu un nodošanas posma kadrus ap 1:45–1:55. Pēc atlīdzības parādās NPC replika un grupa virzās tālāk pa ceļu. Video rāda redzamo norisi. Tajos nav burvestības ID vai datu, kas piesaistītu NPC kustību tieši 168172. [2015. gada Horde izspēle](https://www.youtube.com/watch?v=b3s1hH47Fwk&t=165s) · [Alliance salīdzinājums](https://www.youtube.com/watch?v=JxFSr4FlQa8&t=105s)

Lai atjaunotu 168172, vajadzīgs WoD servera burvestības vai hotfix ieraksts ar efekta un mērķa laukiem, vai oriģināls nodošanas pakešu fragments, kurā 168172 sasaistāms ar konkrētu darbību. Esošie pierādījumi un kļūdas diagnostika saglabāti.

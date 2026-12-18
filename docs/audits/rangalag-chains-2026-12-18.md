# Rangalaga ķēdes

Spēlētāja parādītajos divos atsauces kadros Rangalags ir pie Adelee’s Staff. Pirmajā kadrā ķēdes iet uz abiem pīlāriem. Otrajā kadrā kauja ir sākusies un ķēdes vairs neredz. Pieraksts balstās uz abiem attēliem un Legion 26972 datiem. Pilns video šajā labojumā netika skatīts.

NPC 111181 darba datos bija bez izvietojuma un ar esošu 98–110 līmeņa mērogošanas rindu. Pie zizļa uz `Vashjir_Palace_Buildings.wmo` grīdas ap `-595.904` pievienots NPC 460443645. Šim izvietojumam pievienoti divi neredzami 22515 pīlāru enkuri. Izmantotas 26972 vizuālās burvestības 153166 un 153167, kuru nosaukumi un mērķi atbilst kreisās un labās rokas ķēdei ar pārraušanu kaujā. Precīzie pīlāru enkuri ir rekonstruēti pēc vietējās ģeometrijas.

Izvietojuma SmartAI ļauj Rangalagam aizstāvēties, kad viņam uzbrūk. Pirms kaujas abi enkuri uzliek savas auras, un aggro vai nāve noņem abas. Pēc atdzimšanas vai atgriešanās savā vietā tās atkal tiek piemērotas. Uzbrukums no tēla, peta vai aizbildņa izmanto parasto kaujas sākumu. Arī vienā trāpījumā nogalināta NPC nāves notikums noņem auras. Zizļa ieskaiti joprojām dod tā izmeklēšana.

Darba MySQL apstiprināti trīs izvietojumi, deviņas SmartAI rindas, abas burvestības un abu enkuru GUID. Pēc sākotnējās datu pārbaudes palīgaktieriem aizstāta 12999 OutdoorPvP veidne ar 22515 bez pielāgota AI. Servera process izpildes laikā bija apturēts. `DBErrors.log` pirms lietotāja palaišanas bija 16 058 baiti, un `Crashes` bija tukša. Klientā vēl jāapstiprina vizuālais stiprinājums, pazušana kaujas sākumā, atjaunošanās un parasta cīņa.

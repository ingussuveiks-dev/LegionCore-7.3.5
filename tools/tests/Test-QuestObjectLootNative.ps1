param([switch]$Baseline,[string]$OutputDirectory='',[string]$BaselineDirectory='',[switch]$PassingWisdomBaseline,[switch]$PassingWisdomOrphanBaseline,[switch]$WanderingIsleBalloon,[switch]$WanderingIsleBalloonBaseline,[switch]$WanderingIsleMandori,[switch]$WanderingIsleMandoriBaseline,[switch]$WanderingIsleSouth,[switch]$WanderingIsleSouthBaseline,[switch]$WanderingIsleMedicalBaseline,[switch]$WanderingIsleRescue,[switch]$WanderingIsleRescueBaseline,[switch]$WanderingIsleThorn,[switch]$WanderingIsleThornBaseline,[switch]$WanderingIsleHealing,[switch]$WanderingIsleHealingBaseline,[switch]$WanderingIsleDeparture,[switch]$WanderingIsleDepartureBaseline,
      [switch]$Flightmare,[switch]$MorganStern,[switch]$DesolacePortals,[switch]$WhrrrlHorn,[switch]$ScholomanceTomes,[switch]$ScholomanceFinale,[switch]$RazorfenRitual,[switch]$PlaguewoodTarenar,[switch]$TheramoreCourt,[switch]$PlaguewoodRescue,[switch]$PirateAccuracy,[switch]$MarleyFlight,[switch]$BaeldunRescue,[switch]$Frazzlecraz,[switch]$DustwallowEggs,[switch]$ZorbinShrinker,[switch]$LittlePayback,[switch]$HoldfastTreasure,[switch]$GadgetzanCooking,[switch]$ScourgeEngineer,[switch]$NorthpassCaravan,
      [switch]$MoonkinQuestPOI,[switch]$MoonkinMonitoring,[switch]$CameraQuestPOI,[switch]$CrystalClarityPOI,[switch]$CrystalClarity,[switch]$GnomereganRings,[switch]$BlackfathomBloodsail,[switch]$SoothingSpirits,[switch]$SoothingSeeds,[switch]$HonoringDead,[switch]$CryOfTheBanshee,[switch]$Bramblestaff,[switch]$BramblestaffBaseline,[switch]$BertsBots,[switch]$LegionAnniversary,[switch]$OnTheMend,[switch]$DreadlordsPrizePortal,[switch]$DreadlordsPrizePortalBaseline,[switch]$SunGate,[switch]$SunGateBaseline,
      [switch]$AzsharaDetonator,[switch]$AzsharaDetonatorBaseline,[switch]$LowLevelWorldSpawns,[switch]$GilneasFlank,[switch]$GilneasRapier,[switch]$GilneasBattleOpening,[switch]$GilneasHunt,[switch]$GilneasBat,[switch]$WoodsEndCoffer,[switch]$WoodsEndCofferBaseline,[switch]$FromTheShadows,[switch]$FromTheShadowsBaseline,
      [switch]$Volcanoth,[switch]$VolcanothBaseline,[switch]$OldFriends,[switch]$ScorpidVenom,[switch]$ScorpidVenomBaseline,[switch]$PricelessTreasures,[switch]$PricelessTreasuresBaseline,[switch]$WestfallRise,[switch]$WestfallVision,[switch]$WestfallVisionObserve,[switch]$WestfallVisionScene,[switch]$WestfallStew,[switch]$WestfallStewBaseline,[switch]$NoTanks,[switch]$NoTanksBaseline,[switch]$PaintItBlack,[switch]$PaintItBlackBaseline,
      [switch]$DownWithCrushcog,[switch]$DownWithCrushcogBaseline,[switch]$StaggeringEffort,[switch]$StaggeringEffortBaseline,
      [switch]$RedridgeSeaforium,[switch]$RedridgeSeaforiumBaseline,[switch]$DeeprunRat,[switch]$DeeprunRatObserve,[switch]$HighestQuestPOI,[switch]$VisionQuestPOI,[switch]$LegacyQuestPOI,[switch]$OslowQuestPOI,[switch]$EtchedNote,[switch]$ForemanOslow,[switch]$DarkshoreWildlifeFlight,[switch]$BrazieBasicBotany,[switch]$BrazieFlowerPower,[switch]$BrazieGhouls,[switch]$BraziePumpkin,[switch]$BrazieWarden,[switch]$BrazieGarden,
      [switch]$BlackrockPrisoners,[switch]$BlackrockPrisonersBaseline,[switch]$WanderingFirstLesson,[switch]$TrialOfFire,[switch]$Mutiny,[switch]$BlackenTheSkies,[switch]$BuddingFlowers,[switch]$KodoRoundup,[switch]$QuestArrival,[switch]$EngineeringTurnIn,[switch]$GurubashiChallenge,[switch]$DefendTheTree,[switch]$LashtailRituals,[switch]$SharedQuestChests,[switch]$HotLava,[switch]$ClassWeaponOffers,[switch]$Siegebreaker,[switch]$EasternQuestObjects,[switch]$CozzlesPlan,[switch]$SearchTheBole,[switch]$DartolRod,[switch]$TruePowerOfTheRod,[switch]$FoulwealdDefense,[switch]$DefiledRelics,[switch]$WindshearHuntressCages,[switch]$GnomereganTeam,[switch]$StonetalonItemTargets,[switch]$BarrierToEntry,
      [switch]$StonetalonTapBaseline,[switch]$IlgalarWard,[switch]$IlgalarWardBaseline,[switch]$AdericRepose,[switch]$KeelHarbor,[switch]$KeelHarborObserve,[switch]$EndgameGunship,[switch]$EndgameGunshipObserve,
      [switch]$ChallengerFires,[switch]$ChallengerFiresBaseline,[switch]$SkitteringSpiderling,[switch]$SkitteringSpiderlingBaseline,
      [switch]$Recruitment,[switch]$RecruitmentBaseline,[switch]$RitualMaterials,[switch]$RitualMaterialsBaseline,[switch]$Greymist,[switch]$Verog,[switch]$Ataeric,[switch]$AxisOfAwful,[switch]$RunawayShredder,[switch]$SurrenderOrElse,[switch]$IceCold,[switch]$WolfKodoFable,[switch]$ProtectingTheShipment,[switch]$CentaurDefense,[switch]$ClubFoote,[switch]$StoneCold,[switch]$AzshariteRat,[switch]$HackingConstruct,
      [switch]$OrgrimmarGatekeeper,[switch]$HandMeDowns,[switch]$WingsOfSteel,[switch]$AzshariteCore,[switch]$AllianceParatrooper,[switch]$AgamandExtraction,[switch]$BloodpetalSeed,[switch]$TanarisSwarmer,[switch]$EarlyQuestRepairs,[switch]$HuoOfferings,[switch]$HuoOfferingsBaseline,[switch]$SingingPools,[switch]$SingingPoolsBaseline,[switch]$SingingPoolsWaterBaseline,
      [switch]$SingingPoolsReedsBaseline,[switch]$SingingPoolsRockBaseline,[switch]$SingingPoolsPearlBaseline,[switch]$SingingPoolsShuAdmissionBaseline,[switch]$SingingPoolsReflectionBaseline,[switch]$SingingPoolsCoaxBaseline,[switch]$SingingPoolsSpoutBaseline,[switch]$SingingPoolsCartBaseline,[switch]$SingingPoolsFarmBaseline,[switch]$SingingPoolsMalletBaseline,[switch]$SingingPoolsGongBaseline,[switch]$SingingPoolsWugouBaseline,[switch]$SingingPoolsScrollBaseline,[switch]$SingingPoolsBreezeSuppliesBaseline,[switch]$SingingPoolsFeFengBaseline,[switch]$SingingPoolsRuffianBaseline,[switch]$SingingPoolsWindEscortBaseline,[switch]$SingingPoolsZhaoBaseline,
      [switch]$ForestEttin,[switch]$ForestEttinBaseline,
      [switch]$KezanHotRod,[switch]$KezanHotRodBaseline,
      [switch]$TakingPrecautions,[switch]$CandyBuckets,[switch]$ShadowmoonCandy,[switch]$Collector,[switch]$Scenes,[switch]$Kyle,[switch]$Seasoning,[switch]$SeasoningBaseline,
      [switch]$Firestarter,[switch]$FirestarterBaseline,
      [switch]$HordeClassIntroductions,[switch]$OriginalSharedPlantLoot,
      [switch]$MuddlecapBaseline,[switch]$DeathforgePacks,[switch]$DeathforgePacksBaseline,
      [switch]$NetherstormTransforms,[switch]$NetherstormTransformsBaseline,
      [switch]$ManaforgeConsoles,[switch]$ManaforgeConsolesBaseline,
      [switch]$NetherResidue,[switch]$NetherResidueBaseline,
      [switch]$ZulDrakProphet,
      [switch]$RexxarsWhistle,[switch]$RexxarsWhistleBaseline,
      [switch]$ShatteredSunOffers,[switch]$ShatteredSunOffersBaseline,
      [switch]$RazaaniOrbs,[switch]$RazaaniOrbsBaseline,
      [switch]$DunArgolWarGolem,[switch]$DunArgolWarGolemBaseline,
      [switch]$ArgentChampionOffers,[switch]$ArgentChampionOffersBaseline,
      [switch]$ArgentChillmaw,[switch]$ArgentChillmawBaseline,
      [switch]$FrostfinBait,[switch]$FrostfinBaitBaseline,
      [switch]$QuetzlunRitual,[switch]$QuetzlunRitualBaseline,
      [switch]$HellHathFury,[switch]$HellHathFuryBaseline,
      [switch]$ShadowVaultFlags,[switch]$ShadowVaultFlagsBaseline,
      [switch]$DarkmenderTincture,[switch]$DarkmenderTinctureBaseline,[switch]$Scalps,
      [switch]$IcecrownRiders,[switch]$IcecrownRidersBaseline,
      [switch]$IcecrownBloodbane,[switch]$IcecrownBloodbaneBaseline,
      [switch]$IcecrownBattlescar,[switch]$IcecrownBattlescarBaseline,[switch]$IcecrownBansheeBaseline,[switch]$IcecrownBanshee,
      [switch]$DragonblightThelzan,[switch]$DragonblightThelzanBaseline,
      [switch]$StormPeaksDrakkensryd,[switch]$StormPeaksDrakkensrydBaseline,[switch]$StormPeaksHodirHelm,[switch]$KingOfTheMountain,[switch]$KingOfTheMountainBaseline,
      [switch]$StormPeaksHodirMaterials,[switch]$StormPeaksHodirMaterialsBaseline,
      [switch]$IcecrownOpportunity,[switch]$IcecrownOpportunityBaseline,
      [switch]$FjornsAnvil,[switch]$FjornsAnvilBaseline,
      [switch]$Krolmir,
      [switch]$KrolmirBaseline,
      [switch]$TerraceOfTheMakers,
      [switch]$BrothersBronzebeard,[switch]$BrothersBronzebeardBaseline,
      [switch]$FrenzyheartDailies,[switch]$SarthisRitual,[switch]$Rethhedron,
      [switch]$LegionObelisks,[switch]$LegionObelisksBaseline,
      [switch]$Slitherblade,[switch]$SlitherbladeBaseline,
      [switch]$DesolaceVortex,[switch]$DesolaceVortexBaseline,
      [switch]$StratholmeWeaponPlans,[switch]$StratholmeWeaponPlansBaseline,
      [switch]$RetiredQuestPrerequisites,[switch]$RetiredQuestPrerequisitesBaseline,
      [switch]$LevelFiftyOpenRoutes,[switch]$LevelFiftyOpenRoutesBaseline,
      [switch]$FeralfenMessenger,[switch]$FeralfenMessengerBaseline,
      [switch]$HellfireTransformQuests,[switch]$HellfireTransformQuestsBaseline,
      [switch]$BoreanResearchQuests,[switch]$BoreanResearchQuestsBaseline,
      [switch]$DetaCuller,[switch]$DetaCullerBaseline,[switch]$ZethGorCatalog,
      [switch]$ZethGorBurn,[switch]$ZethGorBurnBaseline,
      [switch]$TakenInTheNight,[switch]$BloodForBlood,[switch]$NetherwingFeeding,[switch]$DragonmawMutton,[switch]$TitaniumPowder,[switch]$Zuluhed,[switch]$ZuluhedBaseline,
      [switch]$NetherwingFeedingBaseline,
      [switch]$HalaaDefense,[switch]$HalaaDefenseBaseline,
      [switch]$RiftLords,
      [switch]$DurnholdeDiversion,[switch]$DurnholdeDiversionBaseline,
      [switch]$DurnholdeEscape,[switch]$DurnholdeEscapeBaseline,
      [switch]$SvalaQuest,
      [switch]$VioletHoldContainment,[switch]$VioletHoldContainmentBaseline,
      [switch]$ScryersScryer,
      [switch]$PitSaronDeliverance,[switch]$PitSaronDeliveranceBaseline,
      [switch]$ShatteredMercy,[switch]$ShatteredMercyBaseline,
      [switch]$QuenchingTheBlade,
      [switch]$EmeraldAcorns,[switch]$EmeraldAcornsBaseline,[switch]$EmeraldAcornsPortalBaseline,
      [switch]$ArathiAssaultQuests,
      [switch]$UnGoroBadlandsCollections,[switch]$UnGoroBadlandsCollectionsBaseline,
      [switch]$TarasTarScraper,[switch]$TarasTarScraperBaseline,
      [switch]$TributeCollectionQuests,[switch]$TributeCollectionQuestsBaseline,
      [switch]$RazorfenLoomingThreatBaseline,
      [switch]$SearingGorgeTowers,[switch]$SearingGorgeTowersBaseline,
      [switch]$BurningSteppesWorgs,[switch]$BurningSteppesWorgsBaseline,
      [switch]$SearingGorgeFlasks,[switch]$SearingGorgeFlasksBaseline,
      [switch]$WinterspringEarthTotems,[switch]$WinterspringEarthTotemsBaseline,
      [switch]$SearingGorgeSpherules,
      [switch]$BlackrockFireguards,[switch]$BlackrockFireguardsBaseline,
      [switch]$ShadowHoldBraziers,[switch]$ShadowHoldBraziersBaseline,
      [switch]$TwilightCreed,[switch]$TwilightCreedBaseline,
      [switch]$BadlandsTheldurin,[switch]$BadlandsTheldurinBaseline,
      [switch]$BadlandsLucien,[switch]$BadlandsLucienBaseline,
      [switch]$BadlandsMartek,[switch]$BadlandsMartekBaseline,
      [switch]$BadlandsCompanions,[switch]$BadlandsCompanionsBaseline,
      [switch]$BadlandsRhea,[switch]$BadlandsRheaBaseline,
      [switch]$DarkIronRations,[switch]$DarkIronRationsBaseline,
      [switch]$BlackrockWeapons,[switch]$BlackrockWeaponsBaseline,
      [switch]$DungeonSupplyQuests,[switch]$DynamicQuestReceivers,[switch]$HallsOfReflectionQuest,[switch]$AtieshLegacyQuest,[switch]$BloodPoolDestination,[switch]$WaywardAncestor,[switch]$GarroshArGrunts,[switch]$GraduationSpeech,[switch]$TasteForEggs,[switch]$TasteForEggsBaseline,[switch]$PandariaGathering,[switch]$PandariaGatheringBaseline,
      [switch]$KotaBlend,[switch]$KotaBlendBaseline,
      [switch]$KotaFairTrade,[switch]$KotaFairTradeBaseline,[switch]$SunsongRanchTutorial,[switch]$ScallionHarvest,[switch]$DailyScallions,[switch]$CloudSerpentEgg,[switch]$CloudSerpentPen,[switch]$CloudSerpentFeeding,[switch]$DraenorIntroVisuals,[switch]$UmbralHallsYrel,
      [switch]$EstablishFrostwallGarrison,[switch]$KelidanExit,[switch]$TanaanKhadgarBridge,[switch]$PortalPowerFreedomScene,[switch]$DurotanRide,[switch]$ArenaEscape,[switch]$CutEmOut,[switch]$TanaanTankEscort,[switch]$WorldbreakerGunnery,[switch]$BlazeOfGlory,[switch]$TanaanAriok,[switch]$VashjirScouting,[switch]$NethergardeFlags,[switch]$DreadmaulPots,[switch]$OrolakLapidary,[switch]$StarfallEye,[switch]$StarfallEyeBaseline,[switch]$ShroudingStonesBaseline,[switch]$OminousPortents,[switch]$OminousPortentsBaseline,[switch]$GulvarSoulShards,[switch]$GulvarSoulShardsBaseline,[switch]$GulvarForgeBaseline,[switch]$GulvarShadow,[switch]$GulvarShadowBaseline,[switch]$GulvarShadowPet,[switch]$MautiRevenge,[switch]$MautiRevengeBaseline,[switch]$MautiRevengeHorde,[switch]$MautiLair,[switch]$MautiLairBaseline,
      [switch]$CloudSerpentRings,[switch]$CloudSerpentRingsBaseline,[switch]$CloudSerpentSpeed,[switch]$CloudSerpentCheckpoints,[switch]$CloudSerpentCeremony,[switch]$CloudSerpentRace,[switch]$ArboretumTrainerDuels,[ValidateRange(0,4)][int]$ArboretumTrainerIndex=0,[ValidateSet(0,1,2)][int]$CloudSerpentRingsColor=0,
      [switch]$ArboretumDailyPool,[switch]$ArboretumDailyPoolBaseline,[switch]$ArboretumDailyPoolStale,[ValidateRange(0,5)][int]$ArboretumDailyPoolIndex=0,[string]$ArboretumDailyPoolFixturePath='',
      [switch]$VashjirTempleInfiltration,[switch]$VashjirTempleInfiltrationBaseline,
      [switch]$VashjirFirstVision,[switch]$VashjirFirstVisionHorde,
      [switch]$VashjirSecondVision,[switch]$VashjirSecondVisionHorde,
      [switch]$VashjirThirdVision,[switch]$VashjirThirdVisionHorde,[switch]$VashjirThirdVisionAlliedDefense,
      [switch]$NefersetPrison,[switch]$NefersetPrisonHorde,
      [switch]$ScoutOMeters,
      [switch]$EmpressGambit,
      [switch]$ProvingGroundsIntroduction,
      [switch]$WibsonMainframe,[switch]$WibsonMainframeHorde,
      [switch]$UldumFusionCore,[switch]$UldumFusionCoreHorde,
      [switch]$TwilightCitadelEscort,[switch]$TwilightCitadelEscortHorde,
      [switch]$QuestionTheSlaves,[switch]$QuestionTheSlavesHorde,
      [switch]$TwilightShores,[switch]$ElementiumDepthsGoldmine,[switch]$ElementiumDepthsGoldmineHorde,[switch]$ElementiumDepthsRunes,[switch]$ElementiumDepthsFirePortal,[switch]$ElementiumDepthsFirePortalHorde,[switch]$ElementiumDepthsFirePortalPet,[switch]$TwilightDemonChain,[switch]$UldumAfterTheFall,[switch]$UldumAfterTheFallHorde,[switch]$VashjirGunpowder,[switch]$VashjirGunpowderHorde,[switch]$FrostfireAgurakSpears,[switch]$FrostfireAgurakSpearsScout,[switch]$FrostfireAgurakHarpoon,[switch]$UlduarValanyr,[switch]$UlduarValanyrNoShards,[switch]$EyeHeartOfMagic,[switch]$EyeHeartOfMagic25,[switch]$WinterVeilTreats,[switch]$TanaanTelemetryBeacons,[switch]$TanaanHunterDailies,[switch]$TanaanPressingTheAttack,[switch]$WardensFelInfusion,[switch]$WardensBreakingOut,[switch]$OurLastHope,[switch]$TanithriaTailoring,[switch]$LyndrasTailoring,[switch]$HonoringSuccess,[switch]$HulnArrival,[switch]$VignetteTracking,[switch]$ArchdruidOfLore,[switch]$LegionProfessionWorkOrders,[switch]$LegionFishingWorldQuests,[switch]$LegionSkinningWorldQuests,[switch]$RiseIllidari,[switch]$MoongladeDreamway,[switch]$DreamgroveJourney,[switch]$DruidArtifactChoice,
      [switch]$OwynnGearingUp,[switch]$EmpatheticHerb,[switch]$UnearthedMagic,[switch]$EyeOfKilroggHolders,[switch]$EyeOfKilroggRitual,[switch]$CeremonialDrums,[switch]$MountainstriderRoundup,[switch]$TanaanPlanningMap,[switch]$SealingFate,[switch]$ArmorySeal,[switch]$EchoesOfDeathwing,[switch]$PlunderTheCove,[switch]$RetakeFaronaar,[switch]$ThoseBeyondRedemption,[switch]$TanaanSignalFlight,[switch]$TanaanTaladite,
      [switch]$Aquantion,[switch]$AquantionBaseline,[switch]$Anowyn,[switch]$AnowynBaseline,
      [switch]$DraenorDungeonDailies,
      [switch]$DraenorWarPlanning,
      [switch]$GarrisonResourceQuest,
      [switch]$FrostwallIntro,
      [switch]$FrostwallFieldwork,
      [switch]$BarracksBlueprint,[switch]$BarracksConstruction,[switch]$FrostwallOlin,[switch]$GarrisonTutorialMissions,[switch]$QianaRecruitment,[switch]$MigrantWorkers,[switch]$EmbaariArrival,[switch]$EmbaariYrel,[switch]$CircleTheWagon,[switch]$InvisibleRamparts,[switch]$Defenstrations,[switch]$UmbrafenSpore,[switch]$ExarchCouncilBranches,[switch]$ElodorTrustNoOne,[switch]$ElodorSpiritRitual,[switch]$ElodorTraitor,[switch]$ExarchFollowerChoice,[switch]$SupplyDrop,[switch]$ElodorFieldwork,[switch]$ElodorEngineering,[switch]$ElodorInscription,[switch]$ZangarShore,[switch]$NagrandRingOfTrials,[switch]$Meatgut,[switch]$NagrandCaravan,[switch]$Bazwix,[switch]$StonecragLessons,
      [switch]$LegionWorkOrderObjectives,
      [switch]$FelwortMastery,[ValidateSet('Fixed','OriginalData','OldLink')][string]$FelwortMode='Fixed',
      [switch]$LegionHerbClusters,
      [switch]$BilgefinFjarnskaggl,[switch]$CorruptedRooksguard,[switch]$CorruptedRooksguardOriginal,[switch]$CorruptedRooksguardHorde,
      [switch]$HighmountainSpearfishing,
      [switch]$QueenQueenfish,
      [switch]$WispStory,
      [switch]$TaladorObservicopter,[switch]$TaladorObservicopterOriginal,
      [switch]$FrostfireOutriders,[switch]$FrostfireOutridersOriginal,
      [switch]$WalkingInShadows,[switch]$WalkingInShadowsOriginal,
      [switch]$VendorQuestConditions,
      [switch]$GriftahLamp,[switch]$GriftahLampOriginal,
      [switch]$DarkMemento,[switch]$DarkMementoOriginal,
      [switch]$AlabasLamp,[switch]$AlabasLampOriginal,
      [switch]$AlabasUpgrades,[switch]$AlabasUpgradesOriginal,
      [switch]$GriftahExchanges,[switch]$GriftahExchangesOriginal,
      [switch]$CoinsOfAir,[switch]$QuestCurrencyChange,
      [switch]$LegionMiningWorldQuests,[switch]$BrightLeystoneDeposits,[switch]$HighmountainLeystoneOutcrops,[switch]$CrudeLeystoneSeams,[switch]$WarmLeystoneDeposits,[switch]$FieryLeystoneDeposits,[switch]$MassiveLeystoneDeposits,[switch]$AzsunaLeystoneDeposits,[switch]$ValsharahLeystoneDeposits,[switch]$StormheimLeystoneDeposits,[switch]$RegionalLeystoneOutcrops,[switch]$RegionalLeystoneSeams,[switch]$PrimalLeystoneOutcropping,[switch]$LeystoneBasilisks,[switch]$RegionalLeystoneBasilisks,[switch]$StormheimBasiliskBoundary,[switch]$LeywormsWorldQuest,[switch]$LeystoneRumblers,[switch]$RumblerCrystalShards,
      [string]$ExternalLibraryDirectory,
      [switch]$AlliedCity,[switch]$AlliedCityBaseline,[switch]$Duskwither,[switch]$DuskwitherBaseline,
      [switch]$RedSnapper,[switch]$RedSnapperBaseline,[switch]$SwiftDiscipline,[switch]$SwiftDisciplineBaseline,
      [switch]$ExtinguishingHope,[switch]$ExtinguishingHopeBaseline,
      [switch]$MulgoreCages,[switch]$MulgoreCagesBaseline,
      [switch]$AshenvaleFelWood,[switch]$AshenvaleFelWoodBaseline,
      [switch]$ElwynnQuests,[switch]$ElwynnQuestsBaseline,
      [switch]$SupplyChests,[switch]$SupplyChestsBaseline,
      [switch]$ForestHeart,[switch]$ForestHeartBaseline,[switch]$DarkmoonStrength,[switch]$Tortusk,[switch]$ClusterCluck,[switch]$PoolPony,[switch]$MinerTroubles,[switch]$DreadHead,[switch]$CaravanDelivery,[switch]$WebbedResearcher,[switch]$LiFeiDuel,[switch]$ShangXiEscort,[switch]$YurivPendant,[switch]$FelfireCanister,[switch]$LifebringerSapling,[switch]$LordamereCannon,[switch]$TitansTerminal,[switch]$StillpinePrimer,[switch]$StillpinePrimerBaseline,[switch]$MonkeyBusiness,[switch]$MonkeyBusinessBaseline,[switch]$MonkeyBusinessFlightBaseline,[switch]$HogtiedRazormane,[switch]$HogtiedRazormaneBaseline,[switch]$TongaGuide,[switch]$TongaGuideBaseline,[switch]$AirfieldFirefighting,[switch]$AirfieldFirefightingBaseline,[switch]$FelfireSeedlings,[switch]$FelfireSeedlingsBaseline,[switch]$BattleboarTroughs,[switch]$BattleboarTroughsBaseline,[switch]$BalboaBasalt,[switch]$BalboaBasaltBaseline,[switch]$VileFinLeash,[switch]$VileFinLeashBaseline,[switch]$Absorbent,[switch]$AbsorbentBaseline,[switch]$SfgMinefield,[switch]$SfgMinefieldBaseline,[switch]$Dozercism,[switch]$DozercismBaseline,[switch]$StagnantOasis,[switch]$StagnantOasisBaseline,[switch]$AmaniCatacombs,[switch]$AmaniCatacombsBaseline,[switch]$RavagerCage,[switch]$RavagerCageBaseline,[switch]$AkidaCages,[switch]$AkidaCagesBaseline,[switch]$PrincessStillpine,[switch]$PrincessStillpineBaseline,[switch]$BloodcupBraid,[switch]$BloodcupBraidBaseline,[switch]$SamophlangeManual,[switch]$SamophlangeManualBaseline,[switch]$GutsAndGore,[switch]$GutsAndGoreBaseline,[switch]$ThelgenSeismograph,[switch]$ThelgenSeismographBaseline,[switch]$LovelyCharmGifts,[switch]$LovelyCharmGiftsBaseline,[switch]$DarkmoonCrafting,[switch]$DarkmoonCraftingBaseline,[switch]$DarkmoonFairTargets,[switch]$DarkmoonFairTargetsBaseline,[switch]$DarkmoonBanner,[switch]$DarkmoonBannerBaseline,[switch]$IronforgeBait,[switch]$IronforgeBaitBaseline,[switch]$IronforgeRations,[switch]$IronforgeRationsBaseline,[switch]$LiberationDay,[switch]$LiberationDayBaseline,[switch]$IncendiciteOre,[switch]$IncendiciteOreBaseline,[switch]$KneeDeep,[switch]$KneeDeepBaseline,[switch]$PerfumedGuardAnalysis,[switch]$PerfumedGuardAnalysisBaseline,[switch]$SwiftclawRide,[switch]$SwiftclawRideBaseline,[switch]$KorothBanner,[switch]$KorothBannerBaseline,[string]$FixtureConfig='')
$ErrorActionPreference='Stop'
if($RumblerCrystalShards){$LeystoneRumblers=$true}
if($LegionWorkOrderObjectives){$LegionProfessionWorkOrders=$true}
if($BrightLeystoneDeposits -or $HighmountainLeystoneOutcrops -or $CrudeLeystoneSeams -or $WarmLeystoneDeposits -or $FieryLeystoneDeposits -or $MassiveLeystoneDeposits -or $AzsunaLeystoneDeposits -or $ValsharahLeystoneDeposits -or $StormheimLeystoneDeposits -or $RegionalLeystoneOutcrops -or $RegionalLeystoneSeams -or $PrimalLeystoneOutcropping){$LegionMiningWorldQuests=$true}
if($GilneasHunt){$GilneasBattleOpening=$true}
if($GilneasBattleOpening -or $GilneasBat){$GilneasRapier=$true}
if(($PassingWisdomBaseline -or $PassingWisdomOrphanBaseline -or $WanderingIsleBalloon -or $WanderingIsleMandori) -and !$ShangXiEscort){throw 'Wandering Isle continuation probes require ShangXiEscort'}
if($WanderingIsleBalloonBaseline -and !$WanderingIsleBalloon){throw 'WanderingIsleBalloonBaseline requires WanderingIsleBalloon'}
if($WanderingIsleMandoriBaseline -and !$WanderingIsleMandori){throw 'WanderingIsleMandoriBaseline requires WanderingIsleMandori'}
if(($WanderingIsleSouthBaseline -or $WanderingIsleMedicalBaseline) -and !$WanderingIsleSouth){throw 'Wandering Isle supply baselines require WanderingIsleSouth'}
if(($WanderingIsleRescue -or $WanderingIsleRescueBaseline) -and !$WanderingIsleSouth){throw 'Wandering Isle rescue probes require WanderingIsleSouth'}
if(($WanderingIsleThorn -or $WanderingIsleThornBaseline) -and !$WanderingIsleSouth){throw 'Wandering Isle thorn probes require WanderingIsleSouth'}
if(($WanderingIsleHealing -or $WanderingIsleHealingBaseline) -and !$WanderingIsleThorn){throw 'Wandering Isle healing probes require WanderingIsleThorn'}
if($WanderingIsleDeparture -and !$WanderingIsleHealing){throw 'Wandering Isle departure probe requires WanderingIsleHealing'}
if($WanderingIsleDepartureBaseline -and !$WanderingIsleDeparture){throw 'Wandering Isle departure baseline requires WanderingIsleDeparture'}
if($WestfallVisionObserve -and !$WestfallVision){throw 'The Westfall observation requires the WestfallVision probe'}
if($WestfallVisionScene -and (!$WestfallVision -or $WestfallVisionObserve)){throw 'The repaired Vision scene requires WestfallVision with the migrated world data'}
if($DeeprunRatObserve -and !$DeeprunRat){throw 'DeeprunRatObserve requires DeeprunRat and the pre-migration database'}
if($KeelHarborObserve -and !$KeelHarbor){throw 'KeelHarborObserve requires KeelHarbor and the pre-migration database'}
if($EndgameGunshipObserve -and !$EndgameGunship){throw 'EndgameGunshipObserve requires EndgameGunship and the pre-migration database'}
$repo=[IO.Path]::GetFullPath("$PSScriptRoot/../..")
$scopedProbes = @(@($TakingPrecautions,$Collector,$Scenes,$Kyle,$Seasoning,$SeasoningBaseline,$Aquantion,$AquantionBaseline,$Anowyn,$AnowynBaseline,$AlliedCity,$AlliedCityBaseline,$Duskwither,$DuskwitherBaseline,$RedSnapper,$RedSnapperBaseline,$SwiftDiscipline,$SwiftDisciplineBaseline,$ExtinguishingHope,$ExtinguishingHopeBaseline,$MulgoreCages,$MulgoreCagesBaseline,$AshenvaleFelWood,$AshenvaleFelWoodBaseline,$ElwynnQuests,$ElwynnQuestsBaseline,$SupplyChests,$SupplyChestsBaseline,$ForestHeart,$ForestHeartBaseline,$DarkmoonStrength,$Tortusk,$ClusterCluck,$PoolPony,$MinerTroubles,$DreadHead,$CaravanDelivery,$WebbedResearcher,$LiFeiDuel,$ShangXiEscort,$YurivPendant,$FelfireCanister,$LifebringerSapling,$LordamereCannon,$TitansTerminal,$StillpinePrimer,$StillpinePrimerBaseline,$MonkeyBusiness,$MonkeyBusinessBaseline,$MonkeyBusinessFlightBaseline,$HogtiedRazormane,$HogtiedRazormaneBaseline,$TongaGuide,$TongaGuideBaseline,$AirfieldFirefighting,$AirfieldFirefightingBaseline,$FelfireSeedlings,$FelfireSeedlingsBaseline,$BattleboarTroughs,$BattleboarTroughsBaseline,$BalboaBasalt,$BalboaBasaltBaseline,$VileFinLeash,$VileFinLeashBaseline,$Absorbent,$AbsorbentBaseline,$SfgMinefield,$SfgMinefieldBaseline,$Dozercism,$DozercismBaseline,$StagnantOasis,$StagnantOasisBaseline,$AmaniCatacombs,$AmaniCatacombsBaseline,$RavagerCage,$RavagerCageBaseline,$AkidaCages,$AkidaCagesBaseline,$PrincessStillpine,$PrincessStillpineBaseline,$BloodcupBraid,$BloodcupBraidBaseline,$SamophlangeManual,$SamophlangeManualBaseline,$GutsAndGore,$GutsAndGoreBaseline,$ThelgenSeismograph,$ThelgenSeismographBaseline,$LovelyCharmGifts,$LovelyCharmGiftsBaseline,$DarkmoonCrafting,$DarkmoonCraftingBaseline,$DarkmoonFairTargets,$DarkmoonFairTargetsBaseline,$DarkmoonBanner,$DarkmoonBannerBaseline,$IronforgeBait,$IronforgeBaitBaseline,$IronforgeRations,$IronforgeRationsBaseline,$LiberationDay,$LiberationDayBaseline,$IncendiciteOre,$IncendiciteOreBaseline,$KneeDeep,$KneeDeepBaseline,$PerfumedGuardAnalysis,$PerfumedGuardAnalysisBaseline,$SwiftclawRide,$SwiftclawRideBaseline,$KorothBanner,$KorothBannerBaseline,$WoodsEndCoffer,$WoodsEndCofferBaseline,$FromTheShadows,$FromTheShadowsBaseline,$Volcanoth,$VolcanothBaseline,$OldFriends,$ScorpidVenom,$ScorpidVenomBaseline,$PricelessTreasures,$PricelessTreasuresBaseline,$WestfallRise,$WestfallVision,$WestfallStew,$WestfallStewBaseline,$NoTanks,$NoTanksBaseline,$PaintItBlack,$PaintItBlackBaseline,$DownWithCrushcog,$DownWithCrushcogBaseline,$StaggeringEffort,$StaggeringEffortBaseline,$RedridgeSeaforium,$RedridgeSeaforiumBaseline,$BlackrockPrisoners,$BlackrockPrisonersBaseline,$IlgalarWard,$IlgalarWardBaseline,$ChallengerFires,$ChallengerFiresBaseline,$HuoOfferings,$HuoOfferingsBaseline,$ForestEttin,$ForestEttinBaseline,$KezanHotRod,$KezanHotRodBaseline) | Where-Object { $_ }).Count
if($DeeprunRat){++$scopedProbes}
if($AdericRepose){++$scopedProbes}
if($KeelHarbor){++$scopedProbes}
if($EndgameGunship){++$scopedProbes}
if($SkitteringSpiderling -or $SkitteringSpiderlingBaseline){++$scopedProbes}
if($SkitteringSpiderling -and $SkitteringSpiderlingBaseline){throw 'Select either the working pickup or its original fixture'}
if($Recruitment -or $RecruitmentBaseline){++$scopedProbes}
if($Recruitment -and $RecruitmentBaseline){throw 'Select either the working Recruitment pickup or its original fixture'}
if($RitualMaterials -or $RitualMaterialsBaseline){++$scopedProbes}
if($Greymist){++$scopedProbes}
if($Verog){++$scopedProbes}
if($Ataeric){++$scopedProbes}
if($AxisOfAwful){++$scopedProbes}
if($RunawayShredder){++$scopedProbes}
if($SurrenderOrElse){++$scopedProbes}
if($IceCold){++$scopedProbes}
if($WolfKodoFable){++$scopedProbes}
if($ProtectingTheShipment){++$scopedProbes}
if($CentaurDefense){++$scopedProbes}
if($ClubFoote){++$scopedProbes}
if($StoneCold){++$scopedProbes}
if($AzshariteRat){++$scopedProbes}
if($HackingConstruct){++$scopedProbes}
if($TrialOfFire){++$scopedProbes}
if($Mutiny){++$scopedProbes}
if($BlackenTheSkies){++$scopedProbes}
if($BuddingFlowers){++$scopedProbes}
if($Flightmare){++$scopedProbes}
if($MorganStern){++$scopedProbes}
if($DesolacePortals){++$scopedProbes}
if($WhrrrlHorn){++$scopedProbes}
if($ScholomanceTomes){++$scopedProbes}
if($ScholomanceFinale){++$scopedProbes}
if($RazorfenRitual){++$scopedProbes}
if($RazorfenLoomingThreatBaseline -and !$RazorfenRitual){throw 'RazorfenLoomingThreatBaseline requires RazorfenRitual'}
if($SearingGorgeTowers -or $SearingGorgeTowersBaseline){++$scopedProbes}
if($SearingGorgeTowers -and $SearingGorgeTowersBaseline){throw 'Select original or repaired Searing Gorge towers'}
if($BurningSteppesWorgs -or $BurningSteppesWorgsBaseline){++$scopedProbes}
if($BurningSteppesWorgs -and $BurningSteppesWorgsBaseline){throw 'Select original or repaired Burning Steppes worgs'}
if($SearingGorgeFlasks -or $SearingGorgeFlasksBaseline){++$scopedProbes}
if($SearingGorgeFlasks -and $SearingGorgeFlasksBaseline){throw 'Select original or repaired Furnace Flasks'}
if($WinterspringEarthTotems -or $WinterspringEarthTotemsBaseline){++$scopedProbes}
if($WinterspringEarthTotems -and $WinterspringEarthTotemsBaseline){throw 'Select original or repaired Winterfall totems'}
if($SearingGorgeSpherules){++$scopedProbes}
if($BlackrockFireguards -or $BlackrockFireguardsBaseline){++$scopedProbes}
if($BlackrockFireguards -and $BlackrockFireguardsBaseline){throw 'Select original or repaired Blackrock Fireguards'}
if($ShadowHoldBraziers -or $ShadowHoldBraziersBaseline){++$scopedProbes}
if($ShadowHoldBraziers -and $ShadowHoldBraziersBaseline){throw 'Select original or repaired Shadow Hold braziers'}
if($TwilightCreed -or $TwilightCreedBaseline){++$scopedProbes}
if($TwilightCreed -and $TwilightCreedBaseline){throw 'Select original or repaired Twilight Creed'}
if($BadlandsTheldurin -or $BadlandsTheldurinBaseline){++$scopedProbes}
if($BadlandsTheldurin -and $BadlandsTheldurinBaseline){throw 'Select original or repaired Theldurin story'}
if($BadlandsLucien -or $BadlandsLucienBaseline){++$scopedProbes}
if($BadlandsLucien -and $BadlandsLucienBaseline){throw 'Select original or repaired Lucien story'}
if($BadlandsMartek -or $BadlandsMartekBaseline){++$scopedProbes}
if($BadlandsMartek -and $BadlandsMartekBaseline){throw 'Select original or repaired Martek story'}
if($BadlandsCompanions -or $BadlandsCompanionsBaseline){++$scopedProbes}
if($BadlandsCompanions -and $BadlandsCompanionsBaseline){throw 'Select original or repaired Badlands companions'}
if($BadlandsRhea -or $BadlandsRheaBaseline){++$scopedProbes}
if($BadlandsRhea -and $BadlandsRheaBaseline){throw 'Select original or repaired Rheastrasza scene'}
if($DarkIronRations -or $DarkIronRationsBaseline){++$scopedProbes}
if($DarkIronRations -and $DarkIronRationsBaseline){throw 'Select original or repaired Dark Iron rations'}
if($BlackrockWeapons -or $BlackrockWeaponsBaseline){++$scopedProbes}
if($BlackrockWeapons -and $BlackrockWeaponsBaseline){throw 'Select original or repaired Blackrock weapons'}
if($DungeonSupplyQuests){++$scopedProbes}
if($DynamicQuestReceivers){++$scopedProbes}
if($BloodPoolDestination){++$scopedProbes}
if($WaywardAncestor){++$scopedProbes}
if($GarroshArGrunts){++$scopedProbes}
if($GraduationSpeech){++$scopedProbes}
if($TasteForEggs -or $TasteForEggsBaseline){++$scopedProbes}
if($PandariaGathering -or $PandariaGatheringBaseline){++$scopedProbes}
if($KotaBlend -or $KotaBlendBaseline){++$scopedProbes}
if($KotaFairTrade -or $KotaFairTradeBaseline){++$scopedProbes}
if($HallsOfReflectionQuest){++$scopedProbes}
if($AtieshLegacyQuest){++$scopedProbes}
if($PlaguewoodTarenar){++$scopedProbes}
if($TheramoreCourt){++$scopedProbes}
if($PlaguewoodRescue){++$scopedProbes}
if($PirateAccuracy){++$scopedProbes}
if($MarleyFlight){++$scopedProbes}
if($BaeldunRescue){++$scopedProbes}
if($Frazzlecraz){++$scopedProbes}
if($DustwallowEggs){++$scopedProbes}
if($SunsongRanchTutorial){++$scopedProbes}
if($ScallionHarvest){++$scopedProbes}
if($DailyScallions){++$scopedProbes}
$CloudSerpentEgg = $CloudSerpentEgg -or $CloudSerpentPen -or $CloudSerpentFeeding
if($CloudSerpentEgg){++$scopedProbes}
$ArboretumDailyPool = $ArboretumDailyPool -or $ArboretumDailyPoolBaseline -or $ArboretumDailyPoolStale
$CloudSerpentRings = $CloudSerpentRings -or $CloudSerpentSpeed -or $CloudSerpentCheckpoints -or $CloudSerpentCeremony -or $CloudSerpentRace -or $ArboretumTrainerDuels -or $ArboretumDailyPool
if($CloudSerpentRingsBaseline -and !$CloudSerpentRings){throw 'The flight baseline requires a cloud serpent flight lesson'}
if($CloudSerpentRings){++$scopedProbes}
if($DraenorIntroVisuals){++$scopedProbes}
if($UmbralHallsYrel){++$scopedProbes}
if($EstablishFrostwallGarrison){++$scopedProbes}
if($KelidanExit){++$scopedProbes}
if($TanaanKhadgarBridge){++$scopedProbes}
if($PortalPowerFreedomScene){++$scopedProbes}
if($DurotanRide){++$scopedProbes}
if($ArenaEscape){++$scopedProbes}
if($CutEmOut){++$scopedProbes}
if($TanaanTankEscort){++$scopedProbes}
if($WorldbreakerGunnery){++$scopedProbes}
if($BlazeOfGlory){++$scopedProbes}
if($TanaanAriok){++$scopedProbes}
$VashjirScouting = $VashjirScouting -or $VashjirTempleInfiltration -or $VashjirTempleInfiltrationBaseline
if($VashjirScouting){++$scopedProbes}
$VashjirFirstVision = $VashjirFirstVision -or $VashjirFirstVisionHorde
if($VashjirFirstVision){++$scopedProbes}
$VashjirSecondVision = $VashjirSecondVision -or $VashjirSecondVisionHorde
if($VashjirSecondVision){++$scopedProbes}
$VashjirThirdVision = $VashjirThirdVision -or $VashjirThirdVisionHorde -or $VashjirThirdVisionAlliedDefense
if($VashjirThirdVision){++$scopedProbes}
$NefersetPrison = $NefersetPrison -or $NefersetPrisonHorde
if($NefersetPrison){++$scopedProbes}
if($ScoutOMeters){++$scopedProbes}
if($EmpressGambit){++$scopedProbes}
if($ProvingGroundsIntroduction){++$scopedProbes}
$WibsonMainframe = $WibsonMainframe -or $WibsonMainframeHorde
if($WibsonMainframe){++$scopedProbes}
$UldumFusionCore = $UldumFusionCore -or $UldumFusionCoreHorde
if($UldumFusionCore){++$scopedProbes}
$TwilightCitadelEscort = $TwilightCitadelEscort -or $TwilightCitadelEscortHorde
if($TwilightCitadelEscort){++$scopedProbes}
$QuestionTheSlaves = $QuestionTheSlaves -or $QuestionTheSlavesHorde
if($QuestionTheSlaves){++$scopedProbes}
if($TwilightShores){++$scopedProbes}
$ElementiumDepthsGoldmine = $ElementiumDepthsGoldmine -or $ElementiumDepthsGoldmineHorde
if($ElementiumDepthsGoldmine){++$scopedProbes}
if($ElementiumDepthsRunes){++$scopedProbes}
$ElementiumDepthsFirePortal = $ElementiumDepthsFirePortal -or $ElementiumDepthsFirePortalHorde -or $ElementiumDepthsFirePortalPet
if($ElementiumDepthsFirePortal){++$scopedProbes}
if($TwilightDemonChain){++$scopedProbes}
$UldumAfterTheFall = $UldumAfterTheFall -or $UldumAfterTheFallHorde
if($UldumAfterTheFall){++$scopedProbes}
$VashjirGunpowder = $VashjirGunpowder -or $VashjirGunpowderHorde
if($VashjirGunpowder){++$scopedProbes}
$FrostfireAgurakSpears = $FrostfireAgurakSpears -or $FrostfireAgurakSpearsScout
if($FrostfireAgurakSpears){++$scopedProbes}
if($FrostfireAgurakHarpoon){++$scopedProbes}
$UlduarValanyr = $UlduarValanyr -or $UlduarValanyrNoShards
if($UlduarValanyr){++$scopedProbes}
$EyeHeartOfMagic = $EyeHeartOfMagic -or $EyeHeartOfMagic25
if($EyeHeartOfMagic){++$scopedProbes}
if($WinterVeilTreats){++$scopedProbes}
if($TanaanTelemetryBeacons){++$scopedProbes}
if($TanaanSignalFlight){++$scopedProbes}
if($TanaanTaladite){++$scopedProbes}
if($DraenorDungeonDailies){++$scopedProbes}
if($DraenorWarPlanning){++$scopedProbes}
if($GarrisonResourceQuest){++$scopedProbes}
if($FrostwallIntro){++$scopedProbes}
if($FrostwallFieldwork){++$scopedProbes}
if($BarracksBlueprint){++$scopedProbes}
if($BarracksConstruction){++$scopedProbes}
if($FrostwallOlin){++$scopedProbes}
if($GarrisonTutorialMissions){++$scopedProbes}
if($QianaRecruitment){++$scopedProbes}
if($MigrantWorkers){++$scopedProbes}
if($EmbaariArrival){++$scopedProbes}
if($EmbaariYrel){++$scopedProbes}
if($CircleTheWagon){++$scopedProbes}
if($InvisibleRamparts){++$scopedProbes}
if($Defenstrations){++$scopedProbes}
if($UmbrafenSpore){++$scopedProbes}
if($ExarchCouncilBranches){++$scopedProbes}
if($ElodorTrustNoOne){++$scopedProbes}
if($ElodorSpiritRitual){++$scopedProbes}
if($ElodorTraitor){++$scopedProbes}
if($ExarchFollowerChoice){++$scopedProbes}
if($SupplyDrop){++$scopedProbes}
if($ElodorFieldwork){++$scopedProbes}
if($ElodorEngineering){++$scopedProbes}
if($ElodorInscription){++$scopedProbes}
if($ZangarShore){++$scopedProbes}
if($NagrandRingOfTrials){++$scopedProbes}
if($Meatgut){++$scopedProbes}
if($NagrandCaravan){++$scopedProbes}
if($Bazwix){++$scopedProbes}
if($StonecragLessons){++$scopedProbes}
if($TanaanHunterDailies){++$scopedProbes}
if($TanaanPressingTheAttack){++$scopedProbes}
if($OwynnGearingUp){++$scopedProbes}
if($EyeOfKilroggHolders){++$scopedProbes}
if($EyeOfKilroggRitual){++$scopedProbes}
if($CeremonialDrums){++$scopedProbes}
if($MountainstriderRoundup){++$scopedProbes}
if($TanaanPlanningMap){++$scopedProbes}
if($SealingFate){++$scopedProbes}
if($ArmorySeal){++$scopedProbes}
if($EchoesOfDeathwing){++$scopedProbes}
if($PlunderTheCove){++$scopedProbes}
if($RetakeFaronaar){++$scopedProbes}
if($ThoseBeyondRedemption){++$scopedProbes}
if($EmpatheticHerb){++$scopedProbes}
if($UnearthedMagic){++$scopedProbes}
if($WardensFelInfusion){++$scopedProbes}
if($WardensBreakingOut){++$scopedProbes}
if($OurLastHope){++$scopedProbes}
if($TanithriaTailoring){++$scopedProbes}
if($LyndrasTailoring){++$scopedProbes}
if($HonoringSuccess){++$scopedProbes}
if($HulnArrival){++$scopedProbes}
if($VignetteTracking){++$scopedProbes}
if($ArchdruidOfLore){++$scopedProbes}
if($LegionProfessionWorkOrders){++$scopedProbes}
if($LegionFishingWorldQuests){++$scopedProbes}
if($FelwortMastery){++$scopedProbes}
if($LegionHerbClusters){++$scopedProbes}
if($BilgefinFjarnskaggl){++$scopedProbes}
if($CorruptedRooksguard -or $CorruptedRooksguardOriginal){++$scopedProbes}
if($CorruptedRooksguard -and $CorruptedRooksguardOriginal){throw 'Select either repaired or original Rooksguard data'}
if($HighmountainSpearfishing){++$scopedProbes}
if($QueenQueenfish){++$scopedProbes}
if($WispStory){++$scopedProbes}
if($TaladorObservicopter -or $TaladorObservicopterOriginal){++$scopedProbes}
if($TaladorObservicopter -and $TaladorObservicopterOriginal){throw 'Select either repaired or original Talador data'}
if($FrostfireOutriders -or $FrostfireOutridersOriginal){++$scopedProbes}
if($FrostfireOutriders -and $FrostfireOutridersOriginal){throw 'Select either repaired or original Frostfire Outriders data'}
if($WalkingInShadows -or $WalkingInShadowsOriginal){++$scopedProbes}
if($WalkingInShadows -and $WalkingInShadowsOriginal){throw 'Select either repaired or original Walking in Shadows data'}
if($VendorQuestConditions){++$scopedProbes}
if($GriftahLamp -or $GriftahLampOriginal){++$scopedProbes}
if($GriftahLamp -and $GriftahLampOriginal){throw 'Select either repaired or original Griftah lamp data'}
if($DarkMemento -or $DarkMementoOriginal){++$scopedProbes}
if($DarkMemento -and $DarkMementoOriginal){throw 'Select either repaired or original Dark Memento data'}
if($AlabasLamp -or $AlabasLampOriginal){++$scopedProbes}
if($AlabasLamp -and $AlabasLampOriginal){throw 'Select either repaired or original AlAbas data'}
if($AlabasUpgrades -or $AlabasUpgradesOriginal){++$scopedProbes}
if($AlabasUpgrades -and $AlabasUpgradesOriginal){throw 'Select either repaired or original AlAbas upgrade offers'}
if($GriftahExchanges -or $GriftahExchangesOriginal){++$scopedProbes}
if($GriftahExchanges -and $GriftahExchangesOriginal){throw 'Select either repaired or original Griftah exchange offers'}
if($CoinsOfAir){++$scopedProbes}
if($QuestCurrencyChange){++$scopedProbes}
if($LegionSkinningWorldQuests){++$scopedProbes}
if($LegionMiningWorldQuests){++$scopedProbes}
if($LeystoneBasilisks){++$scopedProbes}
if($LeystoneRumblers){++$scopedProbes}
if($RiseIllidari){++$scopedProbes}
if($MoongladeDreamway){++$scopedProbes}
if($DreamgroveJourney){++$scopedProbes}
if($DruidArtifactChoice){++$scopedProbes}
$NethergardeFlags = $NethergardeFlags -or $DreadmaulPots
if($NethergardeFlags){++$scopedProbes}
if($OrolakLapidary){++$scopedProbes}
if($MautiLairBaseline -and !$MautiLair){throw 'MautiLairBaseline requires MautiLair'}
if($MautiLair -and $MautiRevengeBaseline){throw 'MautiLair requires the restored revenge route'}
$MautiRevenge = $MautiRevenge -or $MautiLair
if(($MautiRevengeBaseline -or $MautiRevengeHorde) -and !$MautiRevenge){throw 'Mauti alternate mode requires MautiRevenge'}
if($MautiRevengeBaseline -and $MautiRevengeHorde){throw 'The Mauti baseline tests the disabled Alliance route'}
if($MautiRevenge){++$scopedProbes}
if($StarfallEyeBaseline -and !$StarfallEye){throw 'StarfallEyeBaseline requires StarfallEye'}
if($ShroudingStonesBaseline -and (!$StarfallEye -or $StarfallEyeBaseline)){throw 'ShroudingStonesBaseline requires the restored StarfallEye probe'}
if(($OminousPortents -or $OminousPortentsBaseline) -and (!$StarfallEye -or $StarfallEyeBaseline -or $ShroudingStonesBaseline)){throw 'Ominous Portents requires the restored Starfall and Shrouding Stones route'}
if($OminousPortents -and $OminousPortentsBaseline){throw 'Select either repaired or original Ominous Portents'}
if($StarfallEye){++$scopedProbes}
if(($GulvarShadowBaseline -or $GulvarShadowPet) -and !$GulvarShadow){throw 'Shadow baseline or pet mode requires GulvarShadow'}
if($GulvarShadow -and ($GulvarSoulShardsBaseline -or $GulvarForgeBaseline)){throw 'GulvarShadow requires the restored prior route'}
$GulvarSoulShards = $GulvarSoulShards -or $GulvarShadow
if($GulvarSoulShardsBaseline -and !$GulvarSoulShards){throw 'GulvarSoulShardsBaseline requires GulvarSoulShards'}
if($GulvarForgeBaseline -and (!$GulvarSoulShards -or $GulvarSoulShardsBaseline)){throw 'GulvarForgeBaseline requires GulvarSoulShards with the shard migration applied'}
if($GulvarSoulShards){++$scopedProbes}
if($ZorbinShrinker){++$scopedProbes}
if($LittlePayback){++$scopedProbes}
if($HoldfastTreasure){++$scopedProbes}
if($GadgetzanCooking){++$scopedProbes}
if($ScourgeEngineer){++$scopedProbes}
if($NorthpassCaravan){++$scopedProbes}
if($KodoRoundup){++$scopedProbes}
if($QuestArrival){++$scopedProbes}
if($EngineeringTurnIn){++$scopedProbes}
if($GurubashiChallenge){++$scopedProbes}
if($DefendTheTree){++$scopedProbes}
if($LashtailRituals){++$scopedProbes}
if($SharedQuestChests){++$scopedProbes}
if($OriginalSharedPlantLoot -and !$SharedQuestChests){throw 'OriginalSharedPlantLoot requires SharedQuestChests'}
if($MuddlecapBaseline -and (!$SharedQuestChests -or $OriginalSharedPlantLoot)){throw 'MuddlecapBaseline requires its own SharedQuestChests run'}
if($DeathforgePacks -or $DeathforgePacksBaseline){++$scopedProbes}
if($DeathforgePacks -and $DeathforgePacksBaseline){throw 'Select the original or repaired Deathforge packs'}
if($NetherstormTransforms -or $NetherstormTransformsBaseline){++$scopedProbes}
if($NetherstormTransforms -and $NetherstormTransformsBaseline){throw 'Select the original or repaired Netherstorm transformations'}
if($ManaforgeConsoles -or $ManaforgeConsolesBaseline){++$scopedProbes}
if($ManaforgeConsoles -and $ManaforgeConsolesBaseline){throw 'Select one Manaforge console route'}
if($NetherResidue -or $NetherResidueBaseline){++$scopedProbes}
if($NetherResidue -and $NetherResidueBaseline){throw 'Select the original or repaired Nether Residue data'}
if($ZulDrakProphet){++$scopedProbes}
if($RexxarsWhistle -or $RexxarsWhistleBaseline){++$scopedProbes}
if($RexxarsWhistle -and $RexxarsWhistleBaseline){throw 'Select the original or repaired Rexxar whistle'}
if($ShatteredSunOffers -or $ShatteredSunOffersBaseline){++$scopedProbes}
if($ShatteredSunOffers -and $ShatteredSunOffersBaseline){throw 'Select the original or repaired Shattered Sun offers'}
if($RazaaniOrbs -or $RazaaniOrbsBaseline){++$scopedProbes}
if($RazaaniOrbs -and $RazaaniOrbsBaseline){throw 'Select the original or repaired Razaani collectors'}
if($DunArgolWarGolem -or $DunArgolWarGolemBaseline){++$scopedProbes}
if($DunArgolWarGolem -and $DunArgolWarGolemBaseline){throw 'Select the original or repaired Dun Argol route'}
if($ArgentChampionOffers -or $ArgentChampionOffersBaseline){++$scopedProbes}
if($ArgentChampionOffers -and $ArgentChampionOffersBaseline){throw 'Select the original or repaired Argent Champion offers'}
if($ArgentChillmaw -or $ArgentChillmawBaseline){++$scopedProbes}
if($ArgentChillmaw -and $ArgentChillmawBaseline){throw 'Select one Chillmaw route'}
if($FrostfinBait -or $FrostfinBaitBaseline){++$scopedProbes}
if($QuetzlunRitual -or $QuetzlunRitualBaseline){++$scopedProbes}
if($ShadowVaultFlags -or $ShadowVaultFlagsBaseline){++$scopedProbes}
if($ShadowVaultFlags -and $ShadowVaultFlagsBaseline){throw 'Select original or repaired Shadow Vault flags'}
if($DarkmenderTincture -or $DarkmenderTinctureBaseline){++$scopedProbes}
if($DarkmenderTincture -and $DarkmenderTinctureBaseline){throw 'Select original or repaired Darkmender tincture'}
if($Scalps){++$scopedProbes}
if($IcecrownRiders -or $IcecrownRidersBaseline){++$scopedProbes}
if($IcecrownRiders -and $IcecrownRidersBaseline){throw 'Select original or repaired Icecrown Riders'}
if($IcecrownBloodbane -or $IcecrownBloodbaneBaseline){++$scopedProbes}
if($IcecrownBloodbane -and $IcecrownBloodbaneBaseline){throw 'Select original or repaired Icecrown Bloodbane'}
if($IcecrownBattlescar -or $IcecrownBattlescarBaseline -or $IcecrownBansheeBaseline -or $IcecrownBanshee){++$scopedProbes}
if($IcecrownBattlescar -and $IcecrownBattlescarBaseline){throw 'Select original or repaired Icecrown Battlescar'}
if($DragonblightThelzan -or $DragonblightThelzanBaseline){++$scopedProbes}
if($DragonblightThelzan -and $DragonblightThelzanBaseline){throw 'Select one Thelzan route'}
if($StormPeaksDrakkensryd -or $StormPeaksDrakkensrydBaseline){++$scopedProbes}
if($StormPeaksDrakkensryd -and $StormPeaksDrakkensrydBaseline){throw 'Select one Drakkensryd route'}
if($StormPeaksHodirHelm){++$scopedProbes}
if($StormPeaksHodirMaterials){++$scopedProbes}
if($StormPeaksHodirMaterialsBaseline){++$scopedProbes}
if($IcecrownOpportunity){++$scopedProbes}
if($IcecrownOpportunityBaseline){++$scopedProbes}
if($FjornsAnvil){++$scopedProbes}
if($FjornsAnvilBaseline){++$scopedProbes}
if($Krolmir -or $KrolmirBaseline -or $TerraceOfTheMakers){++$scopedProbes}
if($BrothersBronzebeard -or $BrothersBronzebeardBaseline){++$scopedProbes}
if($BrothersBronzebeard -and $BrothersBronzebeardBaseline){throw 'Select one Bronzebeard flight mode'}
if($FrenzyheartDailies){++$scopedProbes}
if($SarthisRitual){++$scopedProbes}
if($Rethhedron){++$scopedProbes}
if($KingOfTheMountain -or $KingOfTheMountainBaseline){++$scopedProbes}
if($KingOfTheMountain -and $KingOfTheMountainBaseline){throw 'Select one King of the Mountain route'}
if($LegionObelisks -or $LegionObelisksBaseline){++$scopedProbes}
if($LegionObelisks -and $LegionObelisksBaseline){throw 'Select one Legion Obelisk route'}
if((@($IcecrownBattlescar,$IcecrownBattlescarBaseline,$IcecrownBanshee,$IcecrownBansheeBaseline) | Where-Object { $_ }).Count -gt 1){throw 'Select a single Icecrown route'}
if($HellHathFury -or $HellHathFuryBaseline){++$scopedProbes}
if($HellHathFury -and $HellHathFuryBaseline){throw 'Select the original or repaired Quetzlun priest encounters'}
if($QuetzlunRitual -and $QuetzlunRitualBaseline){throw 'Select the original or repaired Quetzlun ritual'}
if($FrostfinBait -and $FrostfinBaitBaseline){throw 'Select the original or repaired Frostfin encounter'}
if($HotLava){++$scopedProbes}
if($ClassWeaponOffers){++$scopedProbes}
if($Siegebreaker){++$scopedProbes}
if($CrystalClarity){++$scopedProbes}
if($EasternQuestObjects){++$scopedProbes}
if($CozzlesPlan){++$scopedProbes}
if($SearchTheBole){++$scopedProbes}
if($DartolRod){++$scopedProbes}
if($TruePowerOfTheRod){++$scopedProbes}
if($FoulwealdDefense){++$scopedProbes}
if($DefiledRelics){++$scopedProbes}
if($WindshearHuntressCages){++$scopedProbes}
if($GnomereganTeam){++$scopedProbes}
if($StonetalonItemTargets){++$scopedProbes}
if($StonetalonTapBaseline -and !$StonetalonItemTargets){throw 'StonetalonTapBaseline requires StonetalonItemTargets'}
if($BarrierToEntry){++$scopedProbes}
if($GnomereganRings){++$scopedProbes}
if($BlackfathomBloodsail){++$scopedProbes}
if($SoothingSpirits){++$scopedProbes}
if($SoothingSeeds){++$scopedProbes}
if($HonoringDead){++$scopedProbes}
if($CryOfTheBanshee){++$scopedProbes}
if($Bramblestaff -or $BramblestaffBaseline){++$scopedProbes}
if($Bramblestaff -and $BramblestaffBaseline){throw 'Select either the original or repaired Bramblestaff route'}
if($Firestarter -or $FirestarterBaseline){++$scopedProbes}
if($Firestarter -and $FirestarterBaseline){throw 'Select either the original or repaired Firestarter route'}
if($HordeClassIntroductions){++$scopedProbes}
if($Slitherblade -or $SlitherbladeBaseline){++$scopedProbes}
if($Slitherblade -and $SlitherbladeBaseline){throw 'Select either the original or repaired Slitherblade route'}
if($DesolaceVortex -or $DesolaceVortexBaseline){++$scopedProbes}
if($DesolaceVortex -and $DesolaceVortexBaseline){throw 'Select either the original or repaired vortex flight'}
if($StratholmeWeaponPlans -or $StratholmeWeaponPlansBaseline){++$scopedProbes}
if($StratholmeWeaponPlans -and $StratholmeWeaponPlansBaseline){throw 'Select either the original or repaired Stratholme plans'}
if($RetiredQuestPrerequisites -or $RetiredQuestPrerequisitesBaseline){++$scopedProbes}
if($RetiredQuestPrerequisites -and $RetiredQuestPrerequisitesBaseline){throw 'Select original or repaired quest prerequisites'}
if($LevelFiftyOpenRoutes -or $LevelFiftyOpenRoutesBaseline){++$scopedProbes}
if($LevelFiftyOpenRoutes -and $LevelFiftyOpenRoutesBaseline){throw 'Select original or repaired level fifty routes'}
if($FeralfenMessenger -or $FeralfenMessengerBaseline){++$scopedProbes}
if($FeralfenMessenger -and $FeralfenMessengerBaseline){throw 'Select original or repaired Feralfen route'}
if($HellfireTransformQuests -or $HellfireTransformQuestsBaseline){++$scopedProbes}
if($HellfireTransformQuests -and $HellfireTransformQuestsBaseline){throw 'Select original or repaired Hellfire transforms'}
if($BoreanResearchQuests -or $BoreanResearchQuestsBaseline){++$scopedProbes}
if($BoreanResearchQuests -and $BoreanResearchQuestsBaseline){throw 'Select original or repaired Borean research quests'}
if($DetaCuller -or $DetaCullerBaseline){++$scopedProbes}
if($ZethGorCatalog){++$scopedProbes}
if($ZethGorBurn -or $ZethGorBurnBaseline){++$scopedProbes}
if($TakenInTheNight){++$scopedProbes}
if($BloodForBlood){++$scopedProbes}
if($NetherwingFeeding -or $NetherwingFeedingBaseline){++$scopedProbes}
if($NetherwingFeeding -and $NetherwingFeedingBaseline){throw 'Select one Netherwing feeding route'}
if($DragonmawMutton){++$scopedProbes}
if($TitaniumPowder){++$scopedProbes}
if($Zuluhed -or $ZuluhedBaseline){++$scopedProbes}
if($Zuluhed -and $ZuluhedBaseline){throw 'Select one Zuluhed route'}
if($HalaaDefense -or $HalaaDefenseBaseline){++$scopedProbes}
if($HalaaDefense -and $HalaaDefenseBaseline){throw 'Select one Halaa defense route'}
if($RiftLords){++$scopedProbes}
if($DurnholdeDiversion -or $DurnholdeDiversionBaseline -or $DurnholdeEscape -or $DurnholdeEscapeBaseline){++$scopedProbes}
if(@($DurnholdeDiversion,$DurnholdeDiversionBaseline,$DurnholdeEscape,$DurnholdeEscapeBaseline).Where({$_}).Count -gt 1){throw 'Select one Old Hillsbrad route'}
if($SvalaQuest){++$scopedProbes}
if($VioletHoldContainment -or $VioletHoldContainmentBaseline){++$scopedProbes}
if($VioletHoldContainment -and $VioletHoldContainmentBaseline){throw 'Select one Violet Hold route'}
if($ScryersScryer){++$scopedProbes}
if($PitSaronDeliverance -or $PitSaronDeliveranceBaseline){++$scopedProbes}
if($PitSaronDeliverance -and $PitSaronDeliveranceBaseline){throw 'Select one Pit of Saron route'}
if($ShatteredMercy -or $ShatteredMercyBaseline){++$scopedProbes}
if($ShatteredMercy -and $ShatteredMercyBaseline){throw 'Select one Shattered Halls route'}
if($QuenchingTheBlade){++$scopedProbes}
if($EmeraldAcorns){++$scopedProbes}
if($EmeraldAcornsBaseline){++$scopedProbes}
if($EmeraldAcornsPortalBaseline){++$scopedProbes}
if($ZethGorBurn -and $ZethGorBurnBaseline){throw 'Select the original or repaired Zeth Gor route'}
if($DetaCuller -and $DetaCullerBaseline){throw 'Select the original or repaired Culler route'}
if($ArathiAssaultQuests){++$scopedProbes}
if($UnGoroBadlandsCollections -or $UnGoroBadlandsCollectionsBaseline){++$scopedProbes}
if($UnGoroBadlandsCollections -and $UnGoroBadlandsCollectionsBaseline){throw 'Select original or repaired supply collections'}
if($TarasTarScraper -or $TarasTarScraperBaseline){++$scopedProbes}
if($TarasTarScraper -and $TarasTarScraperBaseline){throw 'Select original or repaired tara scraper'}
if($TributeCollectionQuests -or $TributeCollectionQuestsBaseline){++$scopedProbes}
if($TributeCollectionQuests -and $TributeCollectionQuestsBaseline){throw 'Select original or repaired tribute collections'}
if($OrgrimmarGatekeeper){++$scopedProbes}
if($HandMeDowns){++$scopedProbes}
if($WingsOfSteel){++$scopedProbes}
if($AzshariteCore){++$scopedProbes}
if($AllianceParatrooper){++$scopedProbes}
if($AgamandExtraction){++$scopedProbes}
if($BloodpetalSeed){++$scopedProbes}
if($TanarisSwarmer){++$scopedProbes}
if($EarlyQuestRepairs){++$scopedProbes}
if($RitualMaterials -and $RitualMaterialsBaseline){throw 'Select either the working Ritual Materials pickup or its original fixture'}
if($HighestQuestPOI -or $VisionQuestPOI -or $LegacyQuestPOI -or $OslowQuestPOI -or $MoonkinQuestPOI -or $CameraQuestPOI -or $CrystalClarityPOI){++$scopedProbes}
if($EtchedNote){++$scopedProbes}
if($ForemanOslow){++$scopedProbes}
if($CandyBuckets){++$scopedProbes}
if($ShadowmoonCandy){++$scopedProbes}
if($MoonkinMonitoring){++$scopedProbes}
if($BertsBots){++$scopedProbes}
if($LegionAnniversary){++$scopedProbes}
if($OnTheMend){++$scopedProbes}
if($DreadlordsPrizePortal -or $DreadlordsPrizePortalBaseline){++$scopedProbes}
if($DreadlordsPrizePortal -and $DreadlordsPrizePortalBaseline){throw 'Select either the working portal or its pre-migration fixture'}
if($SunGate -or $SunGateBaseline){++$scopedProbes}
if($SunGate -and $SunGateBaseline){throw 'Select either the working Sun Gate or its pre-migration fixture'}
if($AzsharaDetonator -or $AzsharaDetonatorBaseline){++$scopedProbes}
if($AzsharaDetonator -and $AzsharaDetonatorBaseline){throw 'Select either the working detonator or its pre-migration fixture'}
if($LowLevelWorldSpawns){++$scopedProbes}
if($GilneasFlank){++$scopedProbes}
if($GilneasRapier){++$scopedProbes}
if($DarkshoreWildlifeFlight){++$scopedProbes}
if($WanderingIsleSouth){++$scopedProbes}
if($BrazieBasicBotany){++$scopedProbes}
if($BrazieFlowerPower){++$scopedProbes}
if($BrazieGhouls){++$scopedProbes}
if($BraziePumpkin){++$scopedProbes}
if($BrazieWarden){++$scopedProbes}
if($BrazieGarden){++$scopedProbes}
if($WanderingFirstLesson){++$scopedProbes}
$singingPoolsProbe=$SingingPools -or $SingingPoolsBaseline -or $SingingPoolsWaterBaseline -or $SingingPoolsReedsBaseline -or $SingingPoolsRockBaseline -or $SingingPoolsPearlBaseline -or $SingingPoolsShuAdmissionBaseline -or $SingingPoolsReflectionBaseline -or $SingingPoolsCoaxBaseline -or $SingingPoolsSpoutBaseline -or $SingingPoolsCartBaseline -or $SingingPoolsFarmBaseline -or $SingingPoolsMalletBaseline -or $SingingPoolsGongBaseline -or $SingingPoolsWugouBaseline -or $SingingPoolsScrollBaseline -or $SingingPoolsBreezeSuppliesBaseline -or $SingingPoolsFeFengBaseline -or $SingingPoolsRuffianBaseline -or $SingingPoolsWindEscortBaseline -or $SingingPoolsZhaoBaseline
if($singingPoolsProbe){++$scopedProbes}
if($scopedProbes -and ($Baseline -or !$FixtureConfig -or $scopedProbes -gt 1)){throw 'Use one named probe and its private migrated fixture'}
if(!$OutputDirectory -and $BrazieBasicBotany){$OutputDirectory="$repo/build-extractors/runtime-test/quest-brazie-basic-botany"}
if(!$OutputDirectory -and $BrazieFlowerPower){$OutputDirectory="$repo/build-extractors/runtime-test/quest-brazie-flower-power"}
if(!$OutputDirectory -and $BloodPoolDestination){$OutputDirectory="$repo/build-extractors/runtime-test/quest-blood-pool"}
if(!$OutputDirectory -and $WaywardAncestor){$OutputDirectory="$repo/build-extractors/runtime-test/quest-wayward-ancestor"}
if(!$OutputDirectory -and $GarroshArGrunts){$OutputDirectory="$repo/build-extractors/runtime-test/quest-garrosh-ar-grunts"}
if(!$OutputDirectory -and $GraduationSpeech){$OutputDirectory="$repo/build-extractors/runtime-test/quest-graduation-speech"}
if(!$OutputDirectory -and $BrazieGhouls){$OutputDirectory="$repo/build-extractors/runtime-test/quest-brazie-ghouls"}
if(!$OutputDirectory -and $BraziePumpkin){$OutputDirectory="$repo/build-extractors/runtime-test/quest-brazie-pumpkin"}
if(!$OutputDirectory -and $BrazieWarden){$OutputDirectory="$repo/build-extractors/runtime-test/quest-brazie-warden"}
if(!$OutputDirectory -and $BrazieGarden){$OutputDirectory="$repo/build-extractors/runtime-test/quest-brazie-garden"}
if(!$OutputDirectory -and $DarkshoreWildlifeFlight){$OutputDirectory="$repo/build-extractors/runtime-test/quest-darkshore-wildlife-flight"}
if(!$OutputDirectory -and $DarkmoonStrength){$OutputDirectory="$repo/build-extractors/runtime-test/quest-object-loot-darkmoon-strength"}
if(!$OutputDirectory -and $Tortusk){$OutputDirectory="$repo/build-extractors/runtime-test/quest-tortusk"}
if(!$OutputDirectory -and $ClusterCluck){$OutputDirectory="$repo/build-extractors/runtime-test/quest-cluster-cluck"}
if(!$OutputDirectory -and $PoolPony){$OutputDirectory="$repo/build-extractors/runtime-test/quest-pool-pony"}
if(!$OutputDirectory -and $MinerTroubles){$OutputDirectory="$repo/build-extractors/runtime-test/quest-miner-troubles"}
if(!$OutputDirectory -and $DreadHead){$OutputDirectory="$repo/build-extractors/runtime-test/quest-dread-head"}
if(!$OutputDirectory -and $DraenorWarPlanning){$OutputDirectory="$repo/build-extractors/runtime-test/quest-draenor-war-planning"}
if(!$OutputDirectory -and $GarrisonResourceQuest){$OutputDirectory="$repo/build-extractors/runtime-test/quest-garrison-resources"}
if(!$OutputDirectory -and $FrostwallIntro){$OutputDirectory="$repo/build-extractors/runtime-test/quest-frostwall-intro"}
if(!$OutputDirectory -and $FrostwallFieldwork){$OutputDirectory="$repo/build-extractors/runtime-test/quest-frostwall-fieldwork"}
if(!$OutputDirectory -and $BarracksBlueprint){$OutputDirectory="$repo/build-extractors/runtime-test/quest-barracks-blueprint"}
if(!$OutputDirectory -and $BarracksConstruction){$OutputDirectory="$repo/build-extractors/runtime-test/quest-barracks-construction"}
if(!$OutputDirectory -and $FrostwallOlin){$OutputDirectory="$repo/build-extractors/runtime-test/quest-frostwall-olin"}
if(!$OutputDirectory -and $GarrisonTutorialMissions){$OutputDirectory="$repo/build-extractors/runtime-test/quest-garrison-tutorial-missions"}
if(!$OutputDirectory -and $QianaRecruitment){$OutputDirectory="$repo/build-extractors/runtime-test/quest-qiana-recruitment"}
if(!$OutputDirectory -and $MigrantWorkers){$OutputDirectory="$repo/build-extractors/runtime-test/quest-migrant-workers"}
if(!$OutputDirectory -and $EmbaariArrival){$OutputDirectory="$repo/build-extractors/runtime-test/quest-embaari-arrival"}
if(!$OutputDirectory -and $EmbaariYrel){$OutputDirectory="$repo/build-extractors/runtime-test/quest-embaari-yrel"}
if(!$OutputDirectory -and $CircleTheWagon){$OutputDirectory="$repo/build-extractors/runtime-test/quest-circle-the-wagon"}
if(!$OutputDirectory -and $InvisibleRamparts){$OutputDirectory="$repo/build-extractors/runtime-test/quest-invisible-ramparts"}
if(!$OutputDirectory -and $Defenstrations){$OutputDirectory="$repo/build-extractors/runtime-test/quest-defenstrations"}
if(!$OutputDirectory -and $UmbrafenSpore){$OutputDirectory="$repo/build-extractors/runtime-test/quest-umbrafen-spore"}
if(!$OutputDirectory -and $ExarchCouncilBranches){$OutputDirectory="$repo/build-extractors/runtime-test/quest-exarch-council-branches"}
if(!$OutputDirectory -and $ElodorTrustNoOne){$OutputDirectory="$repo/build-extractors/runtime-test/quest-elodor-trust-no-one"}
if(!$OutputDirectory -and $ElodorSpiritRitual){$OutputDirectory="$repo/build-extractors/runtime-test/quest-elodor-spirit-ritual"}
if(!$OutputDirectory -and $ElodorTraitor){$OutputDirectory="$repo/build-extractors/runtime-test/quest-elodor-traitor"}
if(!$OutputDirectory -and $ExarchFollowerChoice){$OutputDirectory="$repo/build-extractors/runtime-test/quest-exarch-follower-choice"}
if(!$OutputDirectory -and $SupplyDrop){$OutputDirectory="$repo/build-extractors/runtime-test/quest-supply-drop"}
if(!$OutputDirectory -and $ElodorFieldwork){$OutputDirectory="$repo/build-extractors/runtime-test/quest-elodor-fieldwork"}
if(!$OutputDirectory -and $ElodorEngineering){$OutputDirectory="$repo/build-extractors/runtime-test/quest-elodor-engineering"}
if(!$OutputDirectory -and $ElodorInscription){$OutputDirectory="$repo/build-extractors/runtime-test/quest-elodor-inscription"}
if(!$OutputDirectory -and $ZangarShore){$OutputDirectory="$repo/build-extractors/runtime-test/quest-zangar-shore"}
if(!$OutputDirectory -and $NagrandRingOfTrials){$OutputDirectory="$repo/build-extractors/runtime-test/quest-nagrand-ring-of-trials"}
if(!$OutputDirectory -and $Meatgut){$OutputDirectory="$repo/build-extractors/runtime-test/quest-meatgut"}
if(!$OutputDirectory -and $NagrandCaravan){$OutputDirectory="$repo/build-extractors/runtime-test/quest-nagrand-caravan"}
if(!$OutputDirectory -and $Bazwix){$OutputDirectory="$repo/build-extractors/runtime-test/quest-bazwix"}
if(!$OutputDirectory -and $StonecragLessons){$OutputDirectory="$repo/build-extractors/runtime-test/quest-stonecrag-lessons"}
if(!$OutputDirectory -and $CaravanDelivery){$OutputDirectory="$repo/build-extractors/runtime-test/quest-caravan-delivery"}
if(!$OutputDirectory -and $WebbedResearcher){$OutputDirectory="$repo/build-extractors/runtime-test/quest-webbed-researcher"}
if(!$OutputDirectory -and $LiFeiDuel){$OutputDirectory="$repo/build-extractors/runtime-test/quest-li-fei-duel"}
if(!$OutputDirectory -and $ShangXiEscort){$OutputDirectory="$repo/build-extractors/runtime-test/quest-shang-xi-escort"}
if(!$OutputDirectory -and $YurivPendant){$OutputDirectory="$repo/build-extractors/runtime-test/quest-yuriv-pendant"}
if(!$OutputDirectory -and $FelfireCanister){$OutputDirectory="$repo/build-extractors/runtime-test/quest-felfire-canister"}
if(!$OutputDirectory -and $LifebringerSapling){$OutputDirectory="$repo/build-extractors/runtime-test/quest-lifebringer-sapling"}
if(!$OutputDirectory -and $LordamereCannon){$OutputDirectory="$repo/build-extractors/runtime-test/quest-lordamere-cannon"}
if(!$OutputDirectory -and $TitansTerminal){$OutputDirectory="$repo/build-extractors/runtime-test/quest-titans-terminal"}
if(!$OutputDirectory -and ($NoTanks -or $NoTanksBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-no-tanks"}
if(!$OutputDirectory -and ($KezanHotRod -or $KezanHotRodBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-kezan-hot-rod"}
if(!$OutputDirectory -and ($ForestEttin -or $ForestEttinBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-forest-ettin"}
if(!$OutputDirectory -and ($HuoOfferings -or $HuoOfferingsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-huo-offerings"}
if(!$OutputDirectory -and $singingPoolsProbe){$OutputDirectory="$repo/build-extractors/runtime-test/quest-singing-pools"}
if(!$OutputDirectory -and ($ChallengerFires -or $ChallengerFiresBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-challenger-fires"}
if(!$OutputDirectory -and ($IlgalarWard -or $IlgalarWardBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-ilgalar-ward"}
if(!$OutputDirectory -and ($BlackrockPrisoners -or $BlackrockPrisonersBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-blackrock-prisoners"}
if(!$OutputDirectory -and ($RedridgeSeaforium -or $RedridgeSeaforiumBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-redridge-seaforium"}
if(!$OutputDirectory -and ($StaggeringEffort -or $StaggeringEffortBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-staggering-effort"}
if(!$OutputDirectory -and ($DownWithCrushcog -or $DownWithCrushcogBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-down-with-crushcog"}
if(!$OutputDirectory -and ($PaintItBlack -or $PaintItBlackBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-paint-it-black"}
if(!$OutputDirectory -and ($WestfallStew -or $WestfallStewBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-westfall-stew"}
if(!$OutputDirectory -and ($PricelessTreasures -or $PricelessTreasuresBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-priceless-treasures"}
if(!$OutputDirectory -and ($ScorpidVenom -or $ScorpidVenomBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-scorpid-venom"}
if(!$OutputDirectory -and ($Volcanoth -or $VolcanothBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-volcanoth"}
if(!$OutputDirectory -and ($FromTheShadows -or $FromTheShadowsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-from-the-shadows"}
if(!$OutputDirectory -and ($WoodsEndCoffer -or $WoodsEndCofferBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-woods-end-coffer"}
if(!$OutputDirectory -and ($KorothBanner -or $KorothBannerBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-koroth-banner"}
if(!$OutputDirectory -and ($SwiftclawRide -or $SwiftclawRideBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-swiftclaw-ride"}
if(!$OutputDirectory -and ($PerfumedGuardAnalysis -or $PerfumedGuardAnalysisBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-perfumed-guard-analysis"}
if(!$OutputDirectory -and ($KneeDeep -or $KneeDeepBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-knee-deep"}
if(!$OutputDirectory -and ($IncendiciteOre -or $IncendiciteOreBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-incendicite-ore"}
if(!$OutputDirectory -and ($LiberationDay -or $LiberationDayBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-liberation-day"}
if(!$OutputDirectory -and ($IronforgeRations -or $IronforgeRationsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-ironforge-rations"}
if(!$OutputDirectory -and ($IronforgeBait -or $IronforgeBaitBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-ironforge-bait"}
if(!$OutputDirectory -and ($DarkmoonBanner -or $DarkmoonBannerBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-darkmoon-banner"}
if(!$OutputDirectory -and ($DarkmoonFairTargets -or $DarkmoonFairTargetsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-darkmoon-fair-targets"}
if(!$OutputDirectory -and ($DarkmoonCrafting -or $DarkmoonCraftingBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-darkmoon-crafting"}
if(!$OutputDirectory -and ($LovelyCharmGifts -or $LovelyCharmGiftsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-lovely-charm-gifts"}
if(!$OutputDirectory -and ($ThelgenSeismograph -or $ThelgenSeismographBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-thelgen-seismograph"}
if(!$OutputDirectory -and ($GutsAndGore -or $GutsAndGoreBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-guts-and-gore"}
if(!$OutputDirectory -and ($SamophlangeManual -or $SamophlangeManualBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-samophlange-manual"}
if(!$OutputDirectory -and ($BloodcupBraid -or $BloodcupBraidBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-bloodcup-braid"}
if(!$OutputDirectory -and ($PrincessStillpine -or $PrincessStillpineBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-princess-stillpine"}
if(!$OutputDirectory -and ($AkidaCages -or $AkidaCagesBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-akida-cages"}
if(!$OutputDirectory -and ($RavagerCage -or $RavagerCageBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-ravager-cage"}
if(!$OutputDirectory -and ($AmaniCatacombs -or $AmaniCatacombsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-amani-catacombs"}
if(!$OutputDirectory -and ($StagnantOasis -or $StagnantOasisBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-stagnant-oasis"}
if(!$OutputDirectory -and ($Dozercism -or $DozercismBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-dozercism"}
if(!$OutputDirectory -and ($SfgMinefield -or $SfgMinefieldBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-sfg-minefield"}
if(!$OutputDirectory -and ($Absorbent -or $AbsorbentBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-absorbent"}
if(!$OutputDirectory -and ($VileFinLeash -or $VileFinLeashBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-vile-fin-leash"}
if(!$OutputDirectory -and ($BalboaBasalt -or $BalboaBasaltBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-balboa-basalt"}
if(!$OutputDirectory -and ($BattleboarTroughs -or $BattleboarTroughsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-battleboar-troughs"}
if(!$OutputDirectory -and ($FelfireSeedlings -or $FelfireSeedlingsBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-felfire-seedlings"}
if(!$OutputDirectory -and ($AirfieldFirefighting -or $AirfieldFirefightingBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-airfield-firefighting"}
if(!$OutputDirectory -and ($TongaGuide -or $TongaGuideBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-tonga-guide"}
if(!$OutputDirectory -and ($HogtiedRazormane -or $HogtiedRazormaneBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-hogtied-razormane"}
if(!$OutputDirectory -and ($MonkeyBusiness -or $MonkeyBusinessBaseline -or $MonkeyBusinessFlightBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-monkey-business"}
if(!$OutputDirectory -and ($StillpinePrimer -or $StillpinePrimerBaseline)){$OutputDirectory="$repo/build-extractors/runtime-test/quest-stillpine-primer"}
if(!$OutputDirectory -and ($ForestHeart -or $ForestHeartBaseline)){
 $OutputDirectory="$repo/build-extractors/runtime-test/quest-object-loot-forest-heart$(if($ForestHeartBaseline){'-counterfactual'})"
}
if(!$OutputDirectory -and ($SupplyChests -or $SupplyChestsBaseline)){
 $OutputDirectory="$repo/build-extractors/runtime-test/quest-object-loot-supply-chests$(if($SupplyChestsBaseline){'-counterfactual'})"
}
if(!$OutputDirectory -and ($ElwynnQuests -or $ElwynnQuestsBaseline)){
 $OutputDirectory="$repo/build-extractors/runtime-test/quest-object-loot-elwynn$(if($ElwynnQuestsBaseline){'-counterfactual'})"
}
if(!$OutputDirectory){$OutputDirectory="$repo/build-extractors/runtime-test/quest-object-loot$(if($Baseline){'-baseline'}elseif($TakingPrecautions){'-taking-precautions'}elseif($Collector){'-collector'}elseif($Scenes){'-scenes'}elseif($Kyle){'-kyle'}elseif($Seasoning){'-seasoning'}elseif($SeasoningBaseline){'-seasoning-counterfactual'}elseif($Aquantion){'-aquantion'}elseif($AquantionBaseline){'-aquantion-counterfactual'}elseif($Anowyn){'-anowyn'}elseif($AnowynBaseline){'-anowyn-counterfactual'}elseif($AlliedCity){'-allied-city'}elseif($AlliedCityBaseline){'-allied-city-counterfactual'}elseif($Duskwither){'-duskwither'}elseif($DuskwitherBaseline){'-duskwither-counterfactual'}elseif($RedSnapper){'-red-snapper'}elseif($RedSnapperBaseline){'-red-snapper-counterfactual'}elseif($SwiftDiscipline){'-swift-discipline'}elseif($SwiftDisciplineBaseline){'-swift-discipline-counterfactual'}elseif($ExtinguishingHope){'-extinguishing-hope'}elseif($ExtinguishingHopeBaseline){'-extinguishing-hope-counterfactual'}elseif($MulgoreCages){'-mulgore-cages'}elseif($MulgoreCagesBaseline){'-mulgore-cages-counterfactual'}elseif($AshenvaleFelWood){'-ashenvale-fel-wood'}elseif($AshenvaleFelWoodBaseline){'-ashenvale-fel-wood-counterfactual'})"}
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Force $out|Out-Null
[xml]$project=Get-Content "$repo/build-extractors/src/server/worldserver/worldserver.vcxproj"
$group=$project.Project.ItemDefinitionGroup|Where-Object Condition -like '*Release|x64*'|Select-Object -First 1
$includes=$group.ClCompile.AdditionalIncludeDirectories.Split(';')|Where-Object {$_ -and $_ -notlike '%*'}
$libs=$group.Link.AdditionalDependencies.Split(';')|Where-Object {$_ -and $_ -notlike '%*'}|ForEach-Object {if($_ -like '..*'){[IO.Path]::GetFullPath((Join-Path "$repo/build-extractors/src/server/worldserver" $_))}else{$_}}
if($ExternalLibraryDirectory){
 $externalLibraries=(Resolve-Path -LiteralPath $ExternalLibraryDirectory).Path
 $libs=foreach($library in $libs){
  if([IO.Path]::IsPathRooted($library) -and $library -notlike "$repo\build-extractors\*" -and !(Test-Path -LiteralPath $library)){
   $candidate=Join-Path $externalLibraries ([IO.Path]::GetFileName($library))
   if(Test-Path -LiteralPath $candidate){$candidate;continue}
  }
  $library
 }
}
$game=$libs|Where-Object {$_ -match 'game[\\/]Release[\\/]game.lib$'}|Select-Object -First 1
$scriptsLibrary=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
if(!$game -or !$scriptsLibrary){throw 'Missing actual final-link game or scripts library'}
if($Baseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/quest-loot-baseline-330996949"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '330996949' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned counterfactual library hash differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($MonkeyBusinessBaseline -or $MonkeyBusinessFlightBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/kezan-monkey-flight-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '2dc07336c' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned banana counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($KezanHotRodBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/kezan-hot-rod-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '9bd5ecdce' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Hot Rod counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($ForestEttinBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/forest-ettin-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'ebd9b39a7' -or (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Ettin counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($HuoOfferingsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/huo-offerings-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'fbf7ccc0a' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Huo counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($ChallengerFiresBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/shrine-of-inner-light-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '667b1a942' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned brazier counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($IlgalarWardBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/ilgalar-ward-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '1113b954f' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Ilgalar ward counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($BlackrockPrisonersBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/blackrock-prisoners-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'cc1dcdc5b' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Blackrock pen counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($DownWithCrushcogBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/down-with-crushcog-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '1146e5787' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Crushcog counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($PaintItBlackBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/paint-it-black-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '43a83e669' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Paint it Black counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($NoTanksBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/no-tanks-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '824c75357' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned No Tanks counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($WestfallStewBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/westfall-stew-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'b8fcdaf69' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Westfall Stew counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($PricelessTreasuresBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/priceless-treasures-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '7a4a057d8' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Frozen Artifact counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($ScorpidVenomBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/scorpid-venom-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '25e1da098' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Scorpid Venom counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($VolcanothBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/volcanoth-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '32d849522' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Volcanoth counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($FromTheShadowsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/from-the-shadows-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '773d0223a' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned From the Shadows counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($WoodsEndCofferBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/woods-end-coffer-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '0469e4254' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Woods End counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($KorothBannerBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/koroths-banner-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'ba5c4212c' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Koroth Banner counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($SwiftclawRideBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/young-and-vicious-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'cb354092d' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Swiftclaw counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($PerfumedGuardAnalysisBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/something-stinks-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '244f8ecdd' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Something Stinks counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($KneeDeepBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/knee-deep-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '74692393b' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Knee-Deep counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($IncendiciteOreBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/incendicite-ore-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'ed507d0b0' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Incendicite counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($LiberationDayBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/liberation-day-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '361abe91d' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Liberation Day counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($IronforgeRationsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/ironforge-rations-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '945208bf8' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Ironforge Rations counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($IronforgeBaitBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/ironforge-cooking-fishing-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '7013f8752' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Ironforge Bait counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($DarkmoonBannerBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/darkmoon-banner-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '58a9a30cb' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Darkmoon Banner counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($DarkmoonFairTargetsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/darkmoon-fair-targets-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '7169bef26' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Darkmoon actor counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($DarkmoonCraftingBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/darkmoon-professions-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'e7b264fd7' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Darkmoon crafting counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($LovelyCharmGiftsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/lovely-charms-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '4176f7331' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Lovely Charm counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($ThelgenSeismographBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/chest-quest-loot-markers-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'e8213533b' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Thelgen counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($SamophlangeManualBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/samophlange-manual-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'faf9ec251' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Samophlange counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($BloodcupBraidBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/quest-item-combine-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '66d415b15' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Bloodcup Braid counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($PrincessStillpineBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/princess-stillpine-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '977154cfb' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Princess Stillpine counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($AkidaCagesBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/akida-cages-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '0788b380c' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Akida cage counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($RavagerCageBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/ravager-cage-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '96b4a8e74' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game -or
    (Get-FileHash "$BaselineDirectory/scripts.lib").Hash -ne $manifest.scripts){throw 'Pinned Ravager Cage counterfactual libraries differ'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}elseif($_ -eq $scriptsLibrary){"$BaselineDirectory/scripts.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
 $scriptsLibrary="$BaselineDirectory/scripts.lib"
}elseif($AmaniCatacombsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/amani-catacombs-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'face8a49c' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Amani Catacombs counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($StagnantOasisBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/stagnant-oasis-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'cfce801ab' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Stagnant Oasis counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($DozercismBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/dozercism-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'ae0cd9135' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Dozercism counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($SfgMinefieldBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/in-the-face-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'c826f0dc2' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned SFG counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($AbsorbentBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/azshara-quest-kits-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '77c06293c' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Absorbent counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($VileFinLeashBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/ever-so-lonely-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '5ae0117d5' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Murloc Leash counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($BalboaBasaltBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/balboa-basalt-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '15bc6e838' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Balboa counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($BattleboarTroughsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/battleboar-troughs-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '98284209e' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Throw Torch counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($FelfireSeedlingsBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/felfire-seedlings-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne 'c523f0338' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned planting counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($TongaGuideBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/tonga-guide-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '8f17181c8' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned summit counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($HogtiedRazormaneBaseline){
 if(!$BaselineDirectory){$BaselineDirectory="$repo/.codex/razormane-hogtie-20261122/pre-fix"}
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '1d9557196' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned Grol''dom counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif($OnTheMend -and $BaselineDirectory){
 $manifest=Get-Content "$BaselineDirectory/manifest.json" -Raw|ConvertFrom-Json
 if($manifest.pin -ne '41e014f45' -or (Get-FileHash "$BaselineDirectory/game.lib").Hash -ne $manifest.game){throw 'Pinned regional healing counterfactual library differs'}
 $libs=$libs|ForEach-Object {if($_ -eq $game){"$BaselineDirectory/game.lib"}else{$_}}
 $game="$BaselineDirectory/game.lib"
}elseif(!$AlliedCityBaseline){
 foreach($file in @('Loot/LootMgr.cpp','Loot/LootMgr.h','Entities/Object/Object.h','Entities/Player/Player.cpp','Handlers/LootHandler.cpp')){
  if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
 }
}
$questSource=Get-Content "$repo/src/server/game/Globals/QuestData.cpp" -Raw
$query=[regex]::Match($questSource,'(?s)void QuestDataStoreMgr::LoadQuests\(\).*?WorldDatabase.Query\(("SELECT ".*?" FROM quest_template")\);').Groups[1].Value
if(!$query){throw 'Native quest loader SELECT missing'}
[IO.File]::WriteAllText("$out/NativeLostArmyQuest.inc",$query+' " WHERE ID IN(44923,45088)"')
$probeSource = "$PSScriptRoot/QuestObjectLootNative.cpp"
if($TakingPrecautions){
 $probeSource = "$PSScriptRoot/HallowsEndTakingPrecautionsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTakingPrecautionsQuest.inc",$query+' " WHERE ID IN(29402,29426)"')
}
if($CandyBuckets){
 $probeSource = "$PSScriptRoot/HallowsEndCandyBucketsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHallowsEndCandyBuckets.inc",$query+' " WHERE ID IN(12286,39657,43055)"')
}
if($ShadowmoonCandy){
 $probeSource = "$PSScriptRoot/ShadowmoonCandyNative.cpp"
 [IO.File]::WriteAllText("$out/NativeShadowmoonCandy.inc",$query+' " WHERE ID=12409"')
 [IO.File]::WriteAllText("$out/NativeHallowsEndCandyBuckets.inc",$query+' " WHERE ID IN(12286,39657,43055)"')
}
if($MoonkinMonitoring){
 $probeSource = "$PSScriptRoot/MoonkinMonitoringNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMoonkinMonitoring.inc",$query+' " WHERE ID=47430"')
}
if($BertsBots){
 $probeSource = "$PSScriptRoot/BertsBotsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBertsBots.inc",$query+' " WHERE ID=47895"')
}
if($LegionAnniversary){
 $probeSource = "$PSScriptRoot/LegionAnniversaryNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLegionAnniversary.inc",$query+' " WHERE ID IN(43323,43461,43471,43472,47251,47252)"')
}
if($OnTheMend){
 $probeSource = "$PSScriptRoot/OnTheMendNative.cpp"
 [IO.File]::WriteAllText("$out/NativeOnTheMend.inc",$query+' " WHERE ID IN(31308,31309,31548,31549,31551,31552,31553,31554,31556,31568,31571,31572,31573,31574,31576,31577,31579,31580,31582,31583,31585,31586,31587,31588,31589,31591,31592,31785,31821,31822,31823,31824,31825,31826,31827,31828,31830,31831,31832,37474)"')
}
if($DreadlordsPrizePortal -or $DreadlordsPrizePortalBaseline){
 $probeSource = "$PSScriptRoot/DreadlordsPrizePortalNative.cpp"
}
if($SunGate -or $SunGateBaseline){
 $probeSource = "$PSScriptRoot/SunGateNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSunGate.inc",$query+' " WHERE ID IN(9740,9746)"')
}
if($AzsharaDetonator -or $AzsharaDetonatorBaseline){
 $probeSource = "$PSScriptRoot/AzsharaDetonatorNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAzsharaDetonator.inc",$query+' " WHERE ID IN(14475,14476,14477)"')
}
if($LowLevelWorldSpawns){
 $probeSource = "$PSScriptRoot/LowLevelWorldSpawnsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLowLevelWorldSpawns.inc",$query+' " WHERE ID IN(2498,2499,29401,29412)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($GilneasFlank){
 $probeSource = "$PSScriptRoot/GilneasFlankNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGilneasFlank.inc",$query+' " WHERE ID IN(14386,24575,24592,24672,24674,24677)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($GilneasRapier){
 $probeSource = "$PSScriptRoot/GilneasRapierNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGilneasRapier.inc",$query+' " WHERE ID IN(14386,24575,24676,24678,24902,24903,24904,24920)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($Collector){
 $probeSource = "$PSScriptRoot/HallowsEndCollectorNative.cpp"
 [IO.File]::WriteAllText("$out/NativeCollectorQuest.inc",$query+' " WHERE ID IN(29403,29411,29413,29427,29428,29429)"')
}
if($Scenes){
 $probeSource = "$PSScriptRoot/HallowsEndScenesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHallowsEndScenesQuest.inc",$query+' " WHERE ID IN(29399,29411,29425,29428)"')
}
if($Kyle){
 $probeSource = "$PSScriptRoot/KyleLunchNative.cpp"
 [IO.File]::WriteAllText("$out/NativeKyleQuest.inc",$query+' " WHERE ID=11129"')
}
if($Seasoning -or $SeasoningBaseline){
 $probeSource = "$PSScriptRoot/SeasoningRacksNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSeasoningQuest.inc",$query+' " WHERE ID=9275"')
}
if($Aquantion -or $AquantionBaseline){
 $probeSource = "$PSScriptRoot/AquantionAltarNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAquantionQuest.inc",$query+' " WHERE ID=9174"')
}
if($Anowyn -or $AnowynBaseline){
 $probeSource = "$PSScriptRoot/AnowynCrystalNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAnowynQuest.inc",$query+' " WHERE ID=9169"')
}
if($AlliedCity -or $AlliedCityBaseline){
 $probeSource = "$PSScriptRoot/AlliedRaceCityBoardNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAlliedCityQuest.inc",$query+' " WHERE ID IN (49772,49773,49788,49933,50303,50305,50313,50319)"')
}
if($Duskwither -or $DuskwitherBaseline){
 $probeSource = "$PSScriptRoot/DuskwitherSpireNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDuskwitherQuest.inc",$query+' " WHERE ID=8889"')
}
if($RedSnapper -or $RedSnapperBaseline){
 $probeSource = "$PSScriptRoot/RedSnapperNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRedSnapperQuest.inc",$query+' " WHERE ID=9452"')
}
if($SkitteringSpiderling -or $SkitteringSpiderlingBaseline){
 $probeSource = "$PSScriptRoot/SkitteringSpiderlingNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSkitteringSpiderling.inc",$query+' " WHERE ID IN(26310,26523)"')
}
if($Recruitment -or $RecruitmentBaseline){
 $probeSource = "$PSScriptRoot/RecruitmentNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRecruitment.inc",$query+' " WHERE ID=26800"')
}
if($RitualMaterials -or $RitualMaterialsBaseline){
 $probeSource = "$PSScriptRoot/RitualMaterialsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRitualMaterials.inc",$query+' " WHERE ID=13566"')
}
if($Greymist){
 if(!$OutputDirectory){throw 'Provide a private Greymist output directory'}
 $probeSource = "$PSScriptRoot/GreymistNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGreymist.inc",$query+' " WHERE ID=13560"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418)"')
}
if($Verog){
 if(!$OutputDirectory){throw 'Provide a private Verog output directory'}
 $probeSource = "$PSScriptRoot/VerogNative.cpp"
 [IO.File]::WriteAllText("$out/NativeVerog.inc",$query+' " WHERE ID=851"')
}
if($Ataeric){
 if(!$OutputDirectory){throw 'Provide a private Ataeric output directory'}
 $probeSource = "$PSScriptRoot/AtaericNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAtaeric.inc",$query+' " WHERE ID=27518"')
}
if($AxisOfAwful){
 if(!$OutputDirectory){throw 'Provide a private Axis of Awful output directory'}
 $probeSource = "$PSScriptRoot/AxisOfAwfulNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAxisOfAwful.inc",$query+' " WHERE ID=26868"')
}
if($RunawayShredder){
 $probeSource = "$PSScriptRoot/RunawayShredderNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRunawayShredder.inc",$query+' " WHERE ID IN(14129,14134)"')
}
if($SurrenderOrElse){
 $probeSource = "$PSScriptRoot/SurrenderOrElseNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSurrenderOrElse.inc",$query+' " WHERE ID=24868"')
}
if($IceCold){
 $probeSource = "$PSScriptRoot/IceColdNative.cpp"
 [IO.File]::WriteAllText("$out/NativeIceCold.inc",$query+' " WHERE ID=14261"')
}
if($WolfKodoFable){
 $probeSource = "$PSScriptRoot/WolfKodoFableNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWolfKodoFable.inc",$query+' " WHERE ID=25205"')
}
if($ProtectingTheShipment){
 $probeSource = "$PSScriptRoot/ProtectingTheShipmentNative.cpp"
 [IO.File]::WriteAllText("$out/NativeProtectingTheShipment.inc",$query+' " WHERE ID IN(273,309,13639)"')
}
if($CentaurDefense){
 $probeSource = "$PSScriptRoot/CentaurDefenseNative.cpp"
 [IO.File]::WriteAllText("$out/NativeCentaurDefense.inc",$query+' " WHERE ID=13995"')
}
if($ClubFoote){
 $probeSource = "$PSScriptRoot/ClubFooteNative.cpp"
 [IO.File]::WriteAllText("$out/NativeClubFoote.inc",$query+' " WHERE ID IN(14034,40880)"')
}
if($StoneCold){
 $probeSource = "$PSScriptRoot/StoneColdNative.cpp"
 [IO.File]::WriteAllText("$out/NativeStoneCold.inc",$query+' " WHERE ID IN(14165,14194)"')
}
if($AzshariteRat){
 $probeSource = "$PSScriptRoot/AzshariteRatNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAzshariteRat.inc",$query+' " WHERE ID IN(14308,14310,14377,14385,14388)"')
}
if($HackingConstruct){
 $probeSource = "$PSScriptRoot/HackingConstructNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHackingConstruct.inc",$query+' " WHERE ID=14430"')
}
if($TrialOfFire){
 $probeSource = "$PSScriptRoot/TrialOfFireNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTrialOfFire.inc",$query+' " WHERE ID=14300"')
}
if($Mutiny){
 $probeSource = "$PSScriptRoot/MutinyNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMutiny.inc",$query+' " WHERE ID=14063"')
}
if($BlackenTheSkies){
 $probeSource = "$PSScriptRoot/BlackenTheSkiesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBlackenTheSkies.inc",$query+' " WHERE ID=24430"')
}
if($BuddingFlowers){
 $probeSource = "$PSScriptRoot/BuddingFlowersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBuddingFlowers.inc",$query+' " WHERE ID IN(24539,24542,25028) ORDER BY ID"')
}
if($KodoRoundup){
 $probeSource = "$PSScriptRoot/KodoRoundupNative.cpp"
 [IO.File]::WriteAllText("$out/NativeKodoRoundup.inc",$query+' " WHERE ID=5561"')
}
if($QuestArrival){
 $probeSource = "$PSScriptRoot/QuestArrivalNative.cpp"
 [IO.File]::WriteAllText("$out/NativeQuestArrival.inc",$query+' " WHERE ID IN(25621,25622,25925,25930,25931,27219,27220,27221,28635,28636) ORDER BY ID"')
}
if($Flightmare){
 $probeSource = "$PSScriptRoot/FlightmareNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFlightmare.inc",$query+' " WHERE ID IN(24631,24632) ORDER BY ID"')
}
if($MorganStern){
 $probeSource = "$PSScriptRoot/MorganSternNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMorganStern.inc",$query+' " WHERE ID IN(1204,1258) ORDER BY ID"')
}
if($DesolacePortals){
 $probeSource = "$PSScriptRoot/DesolacePortalsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDesolacePortals.inc",$query+' " WHERE ID IN(5581,14374) ORDER BY ID"')
}
if($WhrrrlHorn){
 $probeSource = "$PSScriptRoot/WhrrrlHornNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWhrrrlHorn.inc",$query+' " WHERE ID IN(25798,25799,25813,25814,25825,25826) ORDER BY ID"')
}
if($ScholomanceTomes -or $ScholomanceFinale -or $RazorfenRitual){
 $probeSource = "$PSScriptRoot/ScholomanceTomesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeScholomanceTomes.inc",$query+' " WHERE ID=31440"')
}
if($ScholomanceFinale){
 $probeSource = "$PSScriptRoot/ScholomanceFinaleNative.cpp"
 [IO.File]::WriteAllText("$out/NativeScholomanceFinale.inc",$query+' " WHERE ID=31447"')
}
if($RazorfenRitual){
 $probeSource = "$PSScriptRoot/RazorfenRitualNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRazorfenRitual.inc",$query+' " WHERE ID IN(27009,27062,27063,33513,33514) ORDER BY ID"')
}
if($SearingGorgeTowers -or $SearingGorgeTowersBaseline){
 $probeSource = "$PSScriptRoot/SearingGorgeTowersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSearingGorgeTowers.inc",$query+' " WHERE ID IN(28028,28029,28033) ORDER BY ID"')
}
if($BurningSteppesWorgs -or $BurningSteppesWorgsBaseline){
 $probeSource = "$PSScriptRoot/BurningSteppesWorgsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBurningSteppesWorgs.inc",$query+' " WHERE ID IN(28313,28445) ORDER BY ID"')
}
if($SearingGorgeFlasks -or $SearingGorgeFlasksBaseline){
 $probeSource = "$PSScriptRoot/SearingGorgeFlasksNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSearingGorgeFlasks.inc",$query+' " WHERE ID=27981"')
}
if($WinterspringEarthTotems -or $WinterspringEarthTotemsBaseline){
 $probeSource = "$PSScriptRoot/WinterspringEarthTotemsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWinterspringEarthTotems.inc",$query+' " WHERE ID=28615"')
}
if($SearingGorgeSpherules){
 $probeSource = "$PSScriptRoot/SearingGorgeSpherulesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSearingGorgeSpherules.inc",$query+' " WHERE ID IN(27979,27986) ORDER BY ID"')
}
if($BlackrockFireguards -or $BlackrockFireguardsBaseline){
 $probeSource = "$PSScriptRoot/BlackrockFireguardsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBlackrockFireguards.inc",$query+' " WHERE ID IN(28287,28301,28401,28465) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ShadowHoldBraziers -or $ShadowHoldBraziersBaseline){
 $probeSource = "$PSScriptRoot/ShadowHoldBraziersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeShadowHoldBraziers.inc",$query+' " WHERE ID IN(28126,29029) ORDER BY ID"')
}
if($TwilightCreed -or $TwilightCreedBaseline){
 $probeSource = "$PSScriptRoot/TwilightCreedNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTwilightCreed.inc",$query+' " WHERE ID IN(28285,28304,28307,28308,28309,28323,28328,28474,28475,28476,28477,28478) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($BadlandsTheldurin -or $BadlandsTheldurinBaseline -or $BadlandsLucien -or $BadlandsLucienBaseline -or $BadlandsMartek -or $BadlandsMartekBaseline){
 $probeSource = "$PSScriptRoot/BadlandsTheldurinNative.cpp"
 $quests = if($BadlandsMartek -or $BadlandsMartekBaseline){'27713,27714,27715,27927'}elseif($BadlandsLucien -or $BadlandsLucienBaseline){'27713,27714,27927'}else{'27713,27927'}
 [IO.File]::WriteAllText("$out/NativeBadlandsTheldurin.inc",$query+" "" WHERE ID IN($quests) ORDER BY ID""")
}
if($BadlandsCompanions -or $BadlandsCompanionsBaseline){
 $probeSource = "$PSScriptRoot/BadlandsCompanionsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBadlandsCompanions.inc",$query+' " WHERE ID IN(27826,27827,27828,27829,27834,27835,27889,27890,27891,27892,27893,27894) ORDER BY ID"')
}
if($BadlandsRhea -or $BadlandsRheaBaseline){
 $probeSource = "$PSScriptRoot/BadlandsRheaNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBadlandsRhea.inc",$query+' " WHERE ID IN(27829,27830,27831,27832,27858,27859,27894,27895,27896,27897,27898,27930) ORDER BY ID"')
}
if($DarkIronRations -or $DarkIronRationsBaseline){
 $probeSource = "$PSScriptRoot/DarkIronRationsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDarkIronRations.inc",$query+' " WHERE ID IN(28262,28298,28406,28463) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($BlackrockWeapons -or $BlackrockWeaponsBaseline){
 $probeSource = "$PSScriptRoot/BlackrockWeaponsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBlackrockWeapons.inc",$query+' " WHERE ID IN(28268,28302,28303,28405,28466,28473) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DynamicQuestReceivers -or $HallsOfReflectionQuest -or $AtieshLegacyQuest){
 $probeSource = if($HallsOfReflectionQuest){"$PSScriptRoot/HallsOfReflectionQuestNative.cpp"}
                elseif($AtieshLegacyQuest){"$PSScriptRoot/AtieshLegacyQuestNative.cpp"}
                else{"$PSScriptRoot/DynamicQuestReceiversNative.cpp"}
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($BloodPoolDestination){
 $probeSource = "$PSScriptRoot/BloodPoolDestinationNative.cpp"
}
if($WaywardAncestor -or $GarroshArGrunts){
 $probeSource = if($WaywardAncestor){"$PSScriptRoot/WaywardAncestorNative.cpp"}else{"$PSScriptRoot/GarroshArGruntsNative.cpp"}
 if($WaywardAncestor){[IO.File]::WriteAllText("$out/NativeWaywardQuest.inc",$query+' " WHERE ID=29752"')}
 if($GarroshArGrunts){[IO.File]::WriteAllText("$out/NativeGarroshQuest.inc",$query+' " WHERE ID=30069"')}
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($GraduationSpeech){
 $probeSource = "$PSScriptRoot/NativeGraduationSpeech.cpp"
 [IO.File]::WriteAllText("$out/NativeGraduationSpeech.inc",$query+' " WHERE ID IN(25315,25601)"')
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DungeonSupplyQuests){
 $probeSource = "$PSScriptRoot/DungeonSupplyQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDungeonSupplyQuests.inc",$query+' " WHERE ID IN(27352,28259,28299,28399,28459) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($PlaguewoodTarenar){
 $probeSource = "$PSScriptRoot/PlaguewoodTarenarNative.cpp"
 [IO.File]::WriteAllText("$out/NativePlaguewoodTarenar.inc",$query+' " WHERE ID IN(27522,27524,27525,27526,27551) ORDER BY ID"')
}
if($TheramoreCourt){
 $probeSource = "$PSScriptRoot/TheramoreCourtNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTheramoreCourt.inc",$query+' " WHERE ID IN(27240,27241,42978,42982,46268,46272,46282) ORDER BY ID"')
}
if($PlaguewoodRescue){
 $probeSource = "$PSScriptRoot/PlaguewoodRescueNative.cpp"
 [IO.File]::WriteAllText("$out/NativePlaguewoodRescue.inc",$query+' " WHERE ID IN(27525,27526,27527,27551,27561) ORDER BY ID"')
}
if($PirateAccuracy){
 $probeSource = "$PSScriptRoot/PirateAccuracyNative.cpp"
 [IO.File]::WriteAllText("$out/NativePirateAccuracy.inc",$query+' " WHERE ID IN(25515,25516,25532,25533,25542,25543,25561,25562,25585,25586) ORDER BY ID"')
}
$draenorProbes = $DraenorIntroVisuals -or $UmbralHallsYrel -or $EstablishFrostwallGarrison -or $KelidanExit -or $TanaanKhadgarBridge -or $PortalPowerFreedomScene -or $DurotanRide -or $ArenaEscape -or $CutEmOut -or $TanaanTankEscort -or $WorldbreakerGunnery -or $BlazeOfGlory -or $TanaanAriok -or $OrolakLapidary -or $StarfallEye -or $GulvarSoulShards -or $TanaanSignalFlight -or $TanaanTaladite
if($MarleyFlight -or $BaeldunRescue -or $Frazzlecraz -or $DustwallowEggs -or $ZorbinShrinker -or $LittlePayback -or $HoldfastTreasure -or $GadgetzanCooking -or $ScourgeEngineer -or $NorthpassCaravan -or $SunsongRanchTutorial -or $ScallionHarvest -or $DailyScallions -or $CloudSerpentEgg -or $CloudSerpentRings -or $VashjirScouting -or $VashjirFirstVision -or $VashjirSecondVision -or $VashjirThirdVision -or $NefersetPrison -or $ScoutOMeters -or $EmpressGambit -or $ProvingGroundsIntroduction -or $WibsonMainframe -or $UldumFusionCore -or $TwilightCitadelEscort -or $QuestionTheSlaves -or $TwilightShores -or $ElementiumDepthsGoldmine -or $ElementiumDepthsRunes -or $ElementiumDepthsFirePortal -or $TwilightDemonChain -or $UldumAfterTheFall -or $VashjirGunpowder -or $FrostfireAgurakSpears -or $FrostfireAgurakHarpoon -or $UlduarValanyr -or $EyeHeartOfMagic -or $WinterVeilTreats -or $TanaanTelemetryBeacons -or $TanaanHunterDailies -or $TanaanPressingTheAttack -or $WardensFelInfusion -or $WardensBreakingOut -or $OurLastHope -or $TanithriaTailoring -or $LyndrasTailoring -or $HonoringSuccess -or $HulnArrival -or $VignetteTracking -or $ArchdruidOfLore -or $LegionProfessionWorkOrders -or $LegionFishingWorldQuests -or $LegionSkinningWorldQuests -or $RiseIllidari -or $MoongladeDreamway -or $DreamgroveJourney -or $DruidArtifactChoice -or $NethergardeFlags -or $MautiRevenge -or $draenorProbes){
 $probeSource = "$PSScriptRoot/MarleyFlightNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMarleyFlight.inc",$query+' " WHERE ID IN(25106,25108,25120,25151,25175) ORDER BY ID"')
}
if($BaeldunRescue -or $Frazzlecraz -or $DustwallowEggs -or $ZorbinShrinker -or $LittlePayback -or $HoldfastTreasure -or $GadgetzanCooking -or $ScourgeEngineer -or $NorthpassCaravan -or $SunsongRanchTutorial -or $ScallionHarvest -or $DailyScallions -or $CloudSerpentEgg -or $CloudSerpentRings -or $VashjirScouting -or $VashjirFirstVision -or $VashjirSecondVision -or $VashjirThirdVision -or $NefersetPrison -or $ScoutOMeters -or $EmpressGambit -or $ProvingGroundsIntroduction -or $WibsonMainframe -or $UldumFusionCore -or $TwilightCitadelEscort -or $QuestionTheSlaves -or $TwilightShores -or $ElementiumDepthsGoldmine -or $ElementiumDepthsRunes -or $ElementiumDepthsFirePortal -or $TwilightDemonChain -or $UldumAfterTheFall -or $VashjirGunpowder -or $FrostfireAgurakSpears -or $FrostfireAgurakHarpoon -or $UlduarValanyr -or $EyeHeartOfMagic -or $WinterVeilTreats -or $TanaanTelemetryBeacons -or $TanaanHunterDailies -or $TanaanPressingTheAttack -or $WardensFelInfusion -or $WardensBreakingOut -or $OurLastHope -or $TanithriaTailoring -or $LyndrasTailoring -or $HonoringSuccess -or $HulnArrival -or $VignetteTracking -or $ArchdruidOfLore -or $LegionProfessionWorkOrders -or $LegionFishingWorldQuests -or $LegionSkinningWorldQuests -or $RiseIllidari -or $MoongladeDreamway -or $DreamgroveJourney -or $DruidArtifactChoice -or $NethergardeFlags -or $MautiRevenge -or $draenorProbes){
 $probeSource = "$PSScriptRoot/BaeldunRescueNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBaeldunRescue.inc",$query+' " WHERE ID IN(25120,25153,25163,25174,25182) ORDER BY ID"')
}
if($Frazzlecraz){
 $probeSource = "$PSScriptRoot/FrazzlecrazNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFrazzlecraz.inc",$query+' " WHERE ID IN(25174,25182,25183,25185,26687) ORDER BY ID"')
}
if($DustwallowEggs){
 $probeSource = "$PSScriptRoot/DustwallowEggsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDustwallowEggs.inc",$query+' " WHERE ID IN(25051,27415,27417) ORDER BY ID"')
}
if($SunsongRanchTutorial){
 $probeSource = "$PSScriptRoot/SunsongRanchTutorialNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSunsongRanch.inc",$query+' " WHERE ID IN(30535,30254,30255,30256,30257,31945) ORDER BY ID"')
}
if($ScallionHarvest -or $DailyScallions){
 $probeSource = if($DailyScallions){"$PSScriptRoot/NativeDailyScallions.cpp"}else{"$PSScriptRoot/NativeScallionHarvest.cpp"}
 [IO.File]::WriteAllText("$out/NativeScallionHarvest.inc",$query+' " WHERE ID IN(30257,31671,31945,32943) ORDER BY ID"')
}
if($CloudSerpentEgg){
 $probeSource = if($CloudSerpentFeeding){"$PSScriptRoot/NativeCloudSerpentFeeding.cpp"}else{"$PSScriptRoot/NativeCloudSerpentEgg.cpp"}
 [IO.File]::WriteAllText("$out/NativeCloudSerpentEgg.inc",$query+' " WHERE ID BETWEEN 30135 AND 30143 OR ID IN(30156,31704,31716) ORDER BY ID"')
}
if($ArboretumDailyPool){
 $probeSource = "$PSScriptRoot/NativeArboretumDailyPool.cpp"
 [IO.File]::WriteAllText("$out/NativeArboretumDailyPool.inc",$query+' " WHERE ID IN(30142,30152,30156,30187) OR ID BETWEEN 31717 AND 31721 ORDER BY ID"')
}
elseif($ArboretumTrainerDuels){
 $probeSource = "$PSScriptRoot/NativeArboretumTrainerDuels.cpp"
 [IO.File]::WriteAllText("$out/NativeArboretumTrainerDuels.inc",$query+' " WHERE ID=30142 OR ID BETWEEN 31717 AND 31721 ORDER BY ID"')
}
elseif($CloudSerpentCeremony){
 $probeSource = "$PSScriptRoot/NativeCloudSerpentCeremony.cpp"
 [IO.File]::WriteAllText("$out/NativeCloudSerpentCeremony.inc",$query+' " WHERE ID IN(30138,30139,30140,30141,30142,30188,31810,31811) ORDER BY ID"')
}
elseif($CloudSerpentRings){
 $probeSource = "$PSScriptRoot/NativeCloudSerpentRings.cpp"
 [IO.File]::WriteAllText("$out/NativeCloudSerpentRings.inc",$query+' " WHERE ID IN(30138,30139,30140,30141,30142,30143,30144,30145,30152,30187,30207,30208,30209,30210,30211,30212) ORDER BY ID"')
}
if($DraenorIntroVisuals){
 $probeSource = "$PSScriptRoot/DraenorIntroVisualSpellAreasNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDraenorIntroVisuals.inc",$query+' " WHERE ID IN(34420,34436,34741,34439,34987,34446,35884,34437,35005,35019) ORDER BY ID"')
}
if($UmbralHallsYrel){
 $probeSource = "$PSScriptRoot/UmbralHallsYrelNative.cpp"
 [IO.File]::WriteAllText("$out/NativeUmbralHallsYrel.inc",$query+' " WHERE ID IN(34429,34434,34740,34436,34741) ORDER BY ID"')
}
if($EstablishFrostwallGarrison){
 $probeSource = "$PSScriptRoot/EstablishFrostwallGarrisonNative.cpp"
 [IO.File]::WriteAllText("$out/NativeEstablishGarrison.inc",$query+' " WHERE ID IN(34364,34375,34376,34378,34586,34765,36793) OR ID IN(SELECT QuestID FROM mission_quest_link) ORDER BY ID"')
}
if($KelidanExit){
 $probeSource = "$PSScriptRoot/KelidanExitNative.cpp"
 [IO.File]::WriteAllText("$out/NativeKelidanExit.inc",$query+' " WHERE ID IN(34434,34436,34740,34741) ORDER BY ID"')
}
if($TanaanKhadgarBridge){
 $probeSource = "$PSScriptRoot/TanaanKhadgarBridgeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanKhadgarBridge.inc",$query+' " WHERE ID IN(34423,34425) ORDER BY ID"')
}
if($PortalPowerFreedomScene){
 $probeSource = "$PSScriptRoot/PortalPowerNative.cpp"
 [IO.File]::WriteAllText("$out/NativePortalPower.inc",$query+' " WHERE ID IN(34392,34393,34420) ORDER BY ID"')
}
if($DurotanRide){
 $probeSource = "$PSScriptRoot/DurotanRideNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDurotanRide.inc",$query+' " WHERE ID IN(33815,34364,34402) ORDER BY ID"')
}
if($ArenaEscape){
 $probeSource = "$PSScriptRoot/NativeArenaEscape.cpp"
 [IO.File]::WriteAllText("$out/NativeArenaEscape.inc",$query+' " WHERE ID IN(34427,34429,34431) ORDER BY ID"')
}
if($CutEmOut){
 $probeSource = "$PSScriptRoot/NativeCutEmOut.cpp"
 [IO.File]::WriteAllText("$out/NativeCutEmOut.inc",$query+' " WHERE ID IN(36505,36516) ORDER BY ID"')
}
if($TanaanTankEscort){
 $probeSource = "$PSScriptRoot/NativeTanaanTankEscort.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanTankEscort.inc",$query+' " WHERE ID IN(34437,35747,34445) ORDER BY ID"')
}
if($WorldbreakerGunnery){
 $probeSource = "$PSScriptRoot/NativeWorldbreakerGunnery.cpp"
 [IO.File]::WriteAllText("$out/NativeWorldbreakerGunnery.inc",$query+' " WHERE ID IN(35747,34445) ORDER BY ID"')
}
if($BlazeOfGlory){
 $probeSource = "$PSScriptRoot/NativeBlazeOfGlory.cpp"
 [IO.File]::WriteAllText("$out/NativeBlazeOfGlory.inc",$query+' " WHERE ID=34422"')
}
if($TanaanAriok){
 $probeSource = "$PSScriptRoot/NativeTanaanAriok.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanAriok.inc",$query+' " WHERE ID IN(34420,34422,34423,34425) ORDER BY ID"')
}
if($VashjirScouting){
 $probeSource = "$PSScriptRoot/NativeVashjirScouting.cpp"
 [IO.File]::WriteAllText("$out/NativeVashjirScouting.inc",$query+' " WHERE ID IN(25626,25752,25754,25963,25965,26135) ORDER BY ID"')
}
if($VashjirFirstVision){
 $probeSource = "$PSScriptRoot/NativeVashjirFirstVision.cpp"
 [IO.File]::WriteAllText("$out/NativeVashjirFirstVision.inc",$query+' " WHERE ID IN(25619,25620,25637,25658,25659,25747,25760,25957,25958) ORDER BY ID"')
}
if($VashjirSecondVision){
 $probeSource = "$PSScriptRoot/NativeVashjirSecondVision.cpp"
 [IO.File]::WriteAllText("$out/NativeVashjirSecondVision.inc",$query+' " WHERE ID IN(25755,25858,25859,25861,25862,25863,25892,25966,25967,26191) ORDER BY ID"')
}
if($VashjirThirdVision){
 $probeSource = "$PSScriptRoot/NativeVashjirThirdVision.cpp"
 [IO.File]::WriteAllText("$out/NativeVashjirThirdVision.inc",$query+' " WHERE ID IN(25626,25629,25860,25896,25951,26005,26006,26135) ORDER BY ID"')
}
if($NefersetPrison){
 $probeSource = "$PSScriptRoot/NativeNefersetPrison.cpp"
 [IO.File]::WriteAllText("$out/NativeNefersetPrison.inc",$query+' " WHERE ID IN(27632,27707,27738) ORDER BY ID"')
}
if($ScoutOMeters){
 $probeSource = "$PSScriptRoot/NativeScoutOMeters.cpp"
 [IO.File]::WriteAllText("$out/NativeScoutOMeters.inc",$query+' " WHERE ID=32143 ORDER BY ID"')
}
if($EmpressGambit){
 $probeSource = "$PSScriptRoot/NativeEmpressGambit.cpp"
 [IO.File]::WriteAllText("$out/NativeEmpressGambit.inc",$query+' " WHERE ID IN(31609,31959) ORDER BY ID"')
}
if($ProvingGroundsIntroduction){
 $probeSource = "$PSScriptRoot/NativeProvingGroundsIntroduction.cpp"
 [IO.File]::WriteAllText("$out/NativeProvingGroundsIntroduction.inc",$query+' " WHERE ID IN(33248,33249) ORDER BY ID"')
}
if($WibsonMainframe){
 $probeSource = "$PSScriptRoot/NativeWibsonMainframe.cpp"
 [IO.File]::WriteAllText("$out/NativeWibsonMainframe.inc",$query+' " WHERE ID IN(27761,27777,27778,27779) ORDER BY ID"')
}
if($UldumFusionCore){
 $probeSource = "$PSScriptRoot/NativeUldumFusionCore.cpp"
 [IO.File]::WriteAllText("$out/NativeUldumFusionCore.inc",$query+' " WHERE ID IN(27778,27779) ORDER BY ID"')
}
if($TwilightCitadelEscort){
 $probeSource = "$PSScriptRoot/NativeTwilightCitadelEscort.cpp"
 [IO.File]::WriteAllText("$out/NativeTwilightCitadelEscort.inc",$query+' " WHERE ID IN(27502,27503,27608,27609,27636,27638) ORDER BY ID"')
}
if($QuestionTheSlaves){
 $probeSource = "$PSScriptRoot/NativeQuestionTheSlaves.cpp"
 [IO.File]::WriteAllText("$out/NativeQuestionTheSlaves.inc",$query+' " WHERE ID IN(26256,26261,26260) ORDER BY ID"')
}
if($TwilightShores){
 $probeSource = "$PSScriptRoot/NativeTwilightShores.cpp"
 [IO.File]::WriteAllText("$out/NativeTwilightShores.inc",$query+' " WHERE ID IN(26960,26975,26977,26997,27038,27044,27060,27064,28807,27072,27092,27106,28716,28238,28832,28596) ORDER BY ID"')
}
if($ElementiumDepthsGoldmine){
 $probeSource = "$PSScriptRoot/NativeElementiumDepthsGoldmine.cpp"
 [IO.File]::WriteAllText("$out/NativeElementiumDepthsGoldmine.inc",$query+' " WHERE ID IN(27711,27712,27720,28885,27742,27743) ORDER BY ID"')
}
if($ElementiumDepthsRunes){
 $probeSource = "$PSScriptRoot/NativeElementiumDepthsRunes.cpp"
 [IO.File]::WriteAllText("$out/NativeElementiumDepthsRunes.inc",$query+' " WHERE ID IN(27720,28885,27744,27745) ORDER BY ID"')
}
if($ElementiumDepthsFirePortal){
 $probeSource = "$PSScriptRoot/NativeElementiumDepthsFirePortal.cpp"
 [IO.File]::WriteAllText("$out/NativeElementiumDepthsFirePortal.inc",$query+' " WHERE ID IN(27742,27743,27744,27745) ORDER BY ID"')
}
if($TwilightDemonChain){
 $probeSource = "$PSScriptRoot/NativeTwilightDemonChain.cpp"
 [IO.File]::WriteAllText("$out/NativeTwilightDemonChain.inc",$query+' " WHERE ID IN(28043,28123,28133) ORDER BY ID"')
}
if($UldumAfterTheFall){
 $probeSource = "$PSScriptRoot/NativeUldumAfterTheFall.cpp"
 [IO.File]::WriteAllText("$out/NativeUldumAfterTheFall.inc",$query+' " WHERE ID IN(27431,27624,27669) ORDER BY ID"')
}
if($FrostfireAgurakSpears){
 $probeSource = "$PSScriptRoot/NativeFrostfireAgurakSpears.cpp"
 [IO.File]::WriteAllText("$out/NativeFrostfireAgurakSpears.inc",$query+' " WHERE ID IN(34067,34069,34070,34093,34264) ORDER BY ID"')
}
if($FrostfireAgurakHarpoon){
 $probeSource = "$PSScriptRoot/NativeFrostfireAgurakHarpoon.cpp"
 [IO.File]::WriteAllText("$out/NativeFrostfireAgurakHarpoon.inc",$query+' " WHERE ID IN(34067,34069,34070,34072,34093,34264) ORDER BY ID"')
}
if($UlduarValanyr){
 $probeSource = "$PSScriptRoot/NativeUlduarValanyr.cpp"
 [IO.File]::WriteAllText("$out/NativeUlduarValanyr.inc",$query+' " WHERE ID IN(13622,13629) ORDER BY ID"')
}
if($EyeHeartOfMagic){
 $probeSource = "$PSScriptRoot/NativeEyeHeartOfMagic.cpp"
 [IO.File]::WriteAllText("$out/NativeEyeHeartOfMagic.inc",$query+' " WHERE ID IN(13384,13385) ORDER BY ID"')
}
if($WinterVeilTreats){
 $probeSource = "$PSScriptRoot/NativeWinterVeilTreats.cpp"
 [IO.File]::WriteAllText("$out/NativeWinterVeilTreats.inc",$query+' " WHERE ID IN(6983,7043) ORDER BY ID"')
}
if($TanaanTelemetryBeacons){
 $probeSource = "$PSScriptRoot/NativeTanaanTelemetryBeacons.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanTelemetryBeacons.inc",$query+' " WHERE ID IN(38599,38603) ORDER BY ID"')
}
if($TanaanSignalFlight){
 $probeSource = "$PSScriptRoot/NativeTanaanSignalFlight.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanSignalFlight.inc",$query+' " WHERE ID=38603 ORDER BY ID"')
}
if($TanaanTaladite){
 $probeSource = "$PSScriptRoot/NativeTanaanTaladite.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanTaladite.inc",$query+' " WHERE ID IN(39175,39176,39177,39195) ORDER BY ID"')
}
if($DraenorDungeonDailies){
 $probeSource = "$PSScriptRoot/NativeDraenorDungeonDailies.cpp"
}
if($DraenorWarPlanning -or $GarrisonResourceQuest -or $FrostwallIntro -or $FrostwallFieldwork -or $BarracksBlueprint -or $BarracksConstruction -or $FrostwallOlin -or $GarrisonTutorialMissions -or $QianaRecruitment -or $MigrantWorkers -or $EmbaariArrival -or $EmbaariYrel -or $CircleTheWagon -or $InvisibleRamparts -or $Defenstrations -or $UmbrafenSpore -or $ExarchCouncilBranches -or $ElodorTrustNoOne -or $ElodorSpiritRitual -or $ElodorTraitor -or $ExarchFollowerChoice -or $SupplyDrop -or $ElodorFieldwork -or $ElodorEngineering -or $ElodorInscription -or $ZangarShore -or $NagrandRingOfTrials -or $Meatgut -or $NagrandCaravan -or $Bazwix -or $StonecragLessons){
 $probeSource = if($DraenorWarPlanning){"$PSScriptRoot/NativeDraenorWarPlanning.cpp"}
 elseif($FrostwallIntro){"$PSScriptRoot/NativeWhatWeGot.cpp"}
 elseif($FrostwallFieldwork){"$PSScriptRoot/NativeFrostwallFieldwork.cpp"}
 elseif($BarracksBlueprint){"$PSScriptRoot/NativeBarracksBlueprint.cpp"}
 elseif($BarracksConstruction){"$PSScriptRoot/NativeBarracksConstruction.cpp"}
 elseif($FrostwallOlin){"$PSScriptRoot/NativeFrostwallOlin.cpp"}
 elseif($GarrisonTutorialMissions){"$PSScriptRoot/NativeGarrisonTutorialMissions.cpp"}
 elseif($QianaRecruitment){"$PSScriptRoot/NativeQianaRecruitment.cpp"}
 elseif($MigrantWorkers){"$PSScriptRoot/NativeMigrantWorkers.cpp"}
 elseif($EmbaariArrival){"$PSScriptRoot/NativeEmbaariArrival.cpp"}
 elseif($EmbaariYrel){"$PSScriptRoot/NativeEmbaariYrel.cpp"}
 elseif($CircleTheWagon){"$PSScriptRoot/NativeCircleTheWagon.cpp"}
 elseif($InvisibleRamparts){"$PSScriptRoot/NativeInvisibleRamparts.cpp"}
 elseif($Defenstrations){"$PSScriptRoot/NativeDefenstrations.cpp"}
 elseif($UmbrafenSpore){"$PSScriptRoot/NativeUmbrafenSpore.cpp"}
 elseif($ExarchCouncilBranches){"$PSScriptRoot/NativeExarchCouncilBranches.cpp"}
 elseif($ElodorTrustNoOne){"$PSScriptRoot/NativeElodorTrustNoOne.cpp"}
 elseif($ElodorSpiritRitual){"$PSScriptRoot/NativeElodorSpiritRitual.cpp"}
 elseif($ElodorTraitor){"$PSScriptRoot/NativeElodorTraitor.cpp"}
 elseif($ExarchFollowerChoice){"$PSScriptRoot/NativeExarchFollowerChoice.cpp"}
 elseif($SupplyDrop){"$PSScriptRoot/NativeSupplyDrop.cpp"}
 elseif($ElodorFieldwork){"$PSScriptRoot/NativeElodorFieldwork.cpp"}
 elseif($ElodorEngineering){"$PSScriptRoot/NativeElodorEngineering.cpp"}
 elseif($ElodorInscription){"$PSScriptRoot/NativeElodorInscription.cpp"}
 elseif($ZangarShore){"$PSScriptRoot/NativeZangarShore.cpp"}
 elseif($NagrandRingOfTrials){"$PSScriptRoot/NativeNagrandRingOfTrials.cpp"}
 elseif($Meatgut){"$PSScriptRoot/NativeMeatgut.cpp"}
 elseif($NagrandCaravan){"$PSScriptRoot/NativeNagrandCaravan.cpp"}
 elseif($Bazwix){"$PSScriptRoot/NativeBazwix.cpp"}
 elseif($StonecragLessons){"$PSScriptRoot/NativeStonecragLessons.cpp"}
 else{"$PSScriptRoot/NativeGarrisonResourceQuest.cpp"}
 [IO.File]::WriteAllText("$out/NativeMarleyFlight.inc",$query+' " WHERE ID IN(25106,25108,25120,25151,25175) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeBaeldunRescue.inc",$query+' " WHERE ID IN(25120,25153,25163,25174,25182) ORDER BY ID"')
}
if($TanaanHunterDailies){
 $probeSource = "$PSScriptRoot/NativeTanaanHunterDailies.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanHunterDailies.inc",$query+' " WHERE ID IN(39519,39529,39532,39581,39582,39586) ORDER BY ID"')
}
if($TanaanPressingTheAttack){
 $probeSource = "$PSScriptRoot/NativeTanaanPressingTheAttack.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanPressingTheAttack.inc",$query+' " WHERE ID IN(37891,37940,37966,38020,39449,39450,39453,39454,39526,39574) ORDER BY ID"')
}
if($OwynnGearingUp -or $EmpatheticHerb -or $UnearthedMagic -or $EyeOfKilroggHolders -or $EyeOfKilroggRitual -or $CeremonialDrums -or $MountainstriderRoundup -or $TanaanPlanningMap -or $SealingFate -or $ArmorySeal -or $EchoesOfDeathwing -or $PlunderTheCove -or $RetakeFaronaar -or $ThoseBeyondRedemption){
 [IO.File]::WriteAllText("$out/NativeMarleyFlight.inc",$query+' " WHERE ID IN(25106,25108,25120,25151,25175) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeBaeldunRescue.inc",$query+' " WHERE ID IN(25120,25153,25163,25174,25182) ORDER BY ID"')
}
if($OwynnGearingUp){
 $probeSource = "$PSScriptRoot/NativeOwynnGearingUp.cpp"
 [IO.File]::WriteAllText("$out/NativeOwynnGearingUp.inc",$query+' " WHERE ID IN(34281,34285) ORDER BY ID"')
}
if($EyeOfKilroggHolders){
 $probeSource = "$PSScriptRoot/NativeEyeOfKilroggHolders.cpp"
 [IO.File]::WriteAllText("$out/NativeEyeOfKilroggHolders.inc",$query+' " WHERE ID IN(38272,38274) ORDER BY ID"')
}
if($EyeOfKilroggRitual){
 $probeSource = "$PSScriptRoot/NativeEyeOfKilroggRitual.cpp"
 [IO.File]::WriteAllText("$out/NativeEyeOfKilroggRitual.inc",$query+' " WHERE ID IN(38272,38274) ORDER BY ID"')
}
if($CeremonialDrums){
 $probeSource = "$PSScriptRoot/NativeCeremonialDrums.cpp"
 [IO.File]::WriteAllText("$out/NativeCeremonialDrums.inc",$query+' " WHERE ID IN(38909,39992,42622) ORDER BY ID"')
}
if($MountainstriderRoundup){
 $probeSource = "$PSScriptRoot/NativeMountainstriderRoundup.cpp"
 [IO.File]::WriteAllText("$out/NativeMountainstriderRoundup.inc",$query+' " WHERE ID IN(38909,42596) ORDER BY ID"')
}
if($TanaanPlanningMap){
 $probeSource = "$PSScriptRoot/NativeTanaanPlanningMap.cpp"
 [IO.File]::WriteAllText("$out/NativeTanaanPlanningMap.inc",$query+' " WHERE ID IN(36666,37865,37866,37886,37887,37891,37892,37938,37939,37940,37946,37966,37967,37968,37970,38001,38009,38010,38020,38021,38038,38039,38040,38041,38042,38043,38044,38045,38046,38047,38051,38054,38250,38252,38437,38438,38439,38440,38441,38446,38449,38583,38584,38585,38586,38587,38588,38865,38866,38868,38869,38870,38871,38876,38877,39441,39442,39443,39444,39445,39446,39447,39448,39449,39450,39451,39452,39453,39454,39509,39510,39511,39512,39513,39514,39526,39567,39568,39569,39570,39571,39573,39574,37935,38022,38445,38989,38996,39601,39604,39532,39586) ORDER BY ID"')
}
if($SealingFate){
 $probeSource = "$PSScriptRoot/NativeSealingFate.cpp"
 [IO.File]::WriteAllText("$out/NativeSealingFate.inc",$query+' " WHERE ID IN(13410,36054,36055,36056,36057,36058,37452,37453,37454,37455,37456,37457,37458,37459,39020) ORDER BY ID"')
}
if($ArmorySeal){
 $probeSource = "$PSScriptRoot/NativeArmorySeal.cpp"
 [IO.File]::WriteAllText("$out/NativeArmorySeal.inc",$query+' " WHERE ID IN(36054,36055,36056,36058,37043,37092,38175,38188) OR ID IN (SELECT QuestID FROM mission_quest_link) ORDER BY ID"')
}
if($EchoesOfDeathwing){
 $probeSource = "$PSScriptRoot/NativeEchoesOfDeathwing.cpp"
 [IO.File]::WriteAllText("$out/NativeEchoesOfDeathwing.inc",$query+' " WHERE ID IN(39575,39576) ORDER BY ID"')
}
if($PlunderTheCove){
 $probeSource = "$PSScriptRoot/NativePlunderTheCove.cpp"
 [IO.File]::WriteAllText("$out/NativePlunderTheCove.inc",$query+' " WHERE ID IN(37495,37538) ORDER BY ID"')
}
if($RetakeFaronaar){
 $probeSource = "$PSScriptRoot/NativeRetakeFaronaar.cpp"
 [IO.File]::WriteAllText("$out/NativeRetakeFaronaar.inc",$query+' " WHERE ID IN(36811,36920,40815) ORDER BY ID"')
}
if($ThoseBeyondRedemption){
 $probeSource = "$PSScriptRoot/NativeThoseBeyondRedemption.cpp"
 [IO.File]::WriteAllText("$out/NativeThoseBeyondRedemption.inc",$query)
}
if($EmpatheticHerb){
 $probeSource = "$PSScriptRoot/NativeEmpatheticHerb.cpp"
 [IO.File]::WriteAllText("$out/NativeEmpatheticHerb.inc",$query+' " WHERE ID IN(40018,40019) ORDER BY ID"')
}
if($UnearthedMagic){
 $probeSource = "$PSScriptRoot/NativeUnearthedMagic.cpp"
 [IO.File]::WriteAllText("$out/NativeUnearthedMagic.inc",$query+' " WHERE ID IN(38241,38242) ORDER BY ID"')
}
if($WardensFelInfusion){
 $probeSource = "$PSScriptRoot/NativeWardensFelInfusion.cpp"
 [IO.File]::WriteAllText("$out/NativeWardensFelInfusion.inc",$query+' " WHERE ID IN(38672,38689) ORDER BY ID"')
}
if($TanithriaTailoring){
 $probeSource = "$PSScriptRoot/NativeTanithriaTailoring.cpp"
 [IO.File]::WriteAllText("$out/NativeTanithriaTailoring.inc",$query+' " WHERE ID IN(38944,38945,38946) ORDER BY ID"')
}
if($LyndrasTailoring){
 $probeSource = "$PSScriptRoot/NativeLyndrasTailoring.cpp"
 [IO.File]::WriteAllText("$out/NativeLyndrasTailoring.inc",$query+' " WHERE ID IN(38946,38947,38948,38949,38950) ORDER BY ID"')
}
if($HonoringSuccess){
 $probeSource = "$PSScriptRoot/NativeHonoringSuccess.cpp"
 [IO.File]::WriteAllText("$out/NativeHonoringSuccess.inc",$query+' " WHERE ID IN(40950,40995,42627) ORDER BY ID"')
}
if($HulnArrival){
 $probeSource = "$PSScriptRoot/NativeHulnArrival.cpp"
 [IO.File]::WriteAllText("$out/NativeHulnArrival.inc",$query+' " WHERE ID IN(38915,39387,39456,39580,39983,39992,40112,40167,40520,42590,42622,48079) ORDER BY ID"')
}
if($VignetteTracking){
 $probeSource = "$PSScriptRoot/NativeVignetteTracking.cpp"
 [IO.File]::WriteAllText("$out/NativeVignetteTracking.inc",$query+' " WHERE ID IN(38625,38627,38630,38712,38774,42221) ORDER BY ID"')
}
if($ArchdruidOfLore){
 $probeSource = "$PSScriptRoot/NativeArchdruidOfLore.cpp"
 [IO.File]::WriteAllText("$out/NativeArchdruidOfLore.inc",$query+' " WHERE ID IN(38225,38235,38381,38384,44106) ORDER BY ID"')
}
if($LegionProfessionWorkOrders){
 $probeSource = "$PSScriptRoot/LegionProfessionWorkOrdersNative.cpp"
 [IO.File]::WriteAllText("$out/LegionProfessionWorkOrders.inc",$query+' " WHERE ID IN(41206,41235,41237,41267,41272,41277,41287,41288,41292,41297,41298,41311,41312,41313,41316,41317,41338,41344,41633,41634,41635,41636,41639,41640,41642,41645,41646,41648,41651,41652,41654,41657,41658,41659,41660,41663,41664,41665,41666,41669,41670,41675,41676,41678) ORDER BY ID"')
}
if($LegionFishingWorldQuests){
 $probeSource = "$PSScriptRoot/LegionFishingWorldQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/LegionFishingWorldQuests.inc",$query+' " WHERE ID IN(40960,41166,41243,41265,41269,41270,41274,41275,41296,41299,41529,41596,41597,41598,41599,41602,41603,41609,41610,41611,41612,41613,41614,41615) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/LegionWhirlpoolQuest.inc",$query+' " WHERE ID IN(40960,41166,41271,41694) ORDER BY ID"')
}
if($LegionSkinningWorldQuests){
 $probeSource = "$PSScriptRoot/LegionSkinningWorldQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/LegionSkinningWorldQuests.inc",$query+' " WHERE ID IN(41233,41238,41322,41323,41324,41333,41334,41336,41337,41340,41342,41343) ORDER BY ID"')
}
if($FelwortMastery -or $LegionHerbClusters -or $BilgefinFjarnskaggl -or $HighmountainSpearfishing -or $QueenQueenfish -or $WispStory -or $TaladorObservicopter -or $TaladorObservicopterOriginal -or $FrostfireOutriders -or $FrostfireOutridersOriginal -or $WalkingInShadows -or $WalkingInShadowsOriginal -or $VendorQuestConditions -or $GriftahLamp -or $GriftahLampOriginal -or $DarkMemento -or $DarkMementoOriginal -or $AlabasLamp -or $AlabasLampOriginal -or $AlabasUpgrades -or $AlabasUpgradesOriginal -or $CoinsOfAir -or $QuestCurrencyChange -or $GriftahExchanges -or $GriftahExchangesOriginal){
 if($FelwortMastery){
  $probeSource = "$PSScriptRoot/FelwortMasteryNative.cpp"
  [IO.File]::WriteAllText("$out/FelwortMastery.inc",$query+' " WHERE ID=40042"')
 }elseif($LegionHerbClusters){
  $probeSource = "$PSScriptRoot/LegionHerbClustersNative.cpp"
  [IO.File]::WriteAllText("$out/LegionHerbClusters.inc",$query+' " WHERE ID IN(41228,41544,41545,41546,41694) ORDER BY ID"')
 }elseif($BilgefinFjarnskaggl){
  $probeSource = "$PSScriptRoot/BilgefinFjarnskagglNative.cpp"
  [IO.File]::WriteAllText("$out/BilgefinFjarnskaggl.inc",$query+' " WHERE ID IN(41296,41547,45727) ORDER BY ID"')
 }elseif($HighmountainSpearfishing){
  $probeSource = "$PSScriptRoot/HighmountainSpearfishingNative.cpp"
  [IO.File]::WriteAllText("$out/HighmountainSpearfishing.inc",$query+' " WHERE ID IN(41253,41694) ORDER BY ID"')
 }elseif($QueenQueenfish){
  $probeSource = "$PSScriptRoot/QueenQueenfishNative.cpp"
  [IO.File]::WriteAllText("$out/QueenQueenfish.inc",$query+' " WHERE ID IN(41268,41694) ORDER BY ID"')
 }elseif($WispStory){
  $probeSource = "$PSScriptRoot/WispStoryNative.cpp"
  [IO.File]::WriteAllText("$out/WispStory.inc",$query+' " WHERE ID IN(39354,44825) ORDER BY ID"')
 }elseif($TaladorObservicopter -or $TaladorObservicopterOriginal){
  $probeSource = "$PSScriptRoot/TaladorObservicopterNative.cpp"
  [IO.File]::WriteAllText("$out/TaladorObservicopter.inc",$query+' " WHERE ID IN(36801,34684,34087,34088,34089,34090,34094,34095,34096,34959,34711,34981,34875,35045) ORDER BY ID"')
 }elseif($WalkingInShadows -or $WalkingInShadowsOriginal){
  $probeSource = "$PSScriptRoot/WalkingInShadowsNative.cpp"
  [IO.File]::WriteAllText("$out/WalkingInShadows.inc",$query+' " WHERE ID=43687"')
 }elseif($VendorQuestConditions){
  $probeSource = "$PSScriptRoot/VendorQuestConditionsNative.cpp"
 }elseif($GriftahLamp -or $GriftahLampOriginal){
  $probeSource = "$PSScriptRoot/GriftahLampNative.cpp"
  [IO.File]::WriteAllText("$out/GriftahLamp.inc",$query+' " WHERE ID IN(47591,47592) ORDER BY ID"')
 }elseif($DarkMemento -or $DarkMementoOriginal){
  $probeSource = "$PSScriptRoot/DarkMementoNative.cpp"
  [IO.File]::WriteAllText("$out/DarkMemento.inc",$query+' " WHERE ID IN(45392,60093,60094,60095) ORDER BY ID"')
 }elseif($AlabasLamp -or $AlabasLampOriginal -or $AlabasUpgrades -or $AlabasUpgradesOriginal){
  $probeSource = "$PSScriptRoot/AlabasLampNative.cpp"
  [IO.File]::WriteAllText("$out/AlabasLamp.inc",$query+' " WHERE ID IN(47591,47592,47603,47604,47605) ORDER BY ID"')
  [IO.File]::WriteAllText("$out/AlabasUpgrades.inc",$query+' " WHERE ID IN(47591,47592,47603,47604,47605,47606,47607) ORDER BY ID"')
  [IO.File]::WriteAllText("$out/GriftahLamp.inc",$query+' " WHERE ID IN(47591,47592) ORDER BY ID"')
 }elseif($CoinsOfAir){
  $probeSource = "$PSScriptRoot/CoinsOfAirNative.cpp"
  [IO.File]::WriteAllText("$out/CoinsOfAir.inc",$query+' " WHERE ID IN(47605,47606,47607) ORDER BY ID"')
 }elseif($QuestCurrencyChange){
  $probeSource = "$PSScriptRoot/QuestCurrencyChangeNative.cpp"
  [IO.File]::WriteAllText("$out/QuestCurrencyChange.inc",$query+' " WHERE ID IN(33098,36614) ORDER BY ID"')
 }elseif($GriftahExchanges -or $GriftahExchangesOriginal){
  $probeSource = "$PSScriptRoot/GriftahExchangeNative.cpp"
  [IO.File]::WriteAllText("$out/GriftahExchanges.inc",$query+' " WHERE ID IN(47594,47595,47605) ORDER BY ID"')
  [IO.File]::WriteAllText("$out/GriftahLamp.inc",$query+' " WHERE ID IN(47591,47592) ORDER BY ID"')
 }else{
  $probeSource = "$PSScriptRoot/FrostfireOutridersNative.cpp"
  [IO.File]::WriteAllText("$out/FrostfireOutriders.inc",$query+' " WHERE ID IN(33125,33132,33148,33264,33943) ORDER BY ID"')
 }
 [IO.File]::WriteAllText("$out/NativeMarleyFlight.inc",$query+' " WHERE ID IN(25106,25108,25120,25151,25175) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeBaeldunRescue.inc",$query+' " WHERE ID IN(25153,25163,25174,25182,25185) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/LegionFishingWorldQuests.inc",$query+' " WHERE ID IN(40960,41166,41243,41265,41269,41270,41274,41275,41296,41299,41529,41596,41597,41598,41599,41602,41603,41609,41610,41611,41612,41614,41615) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/LegionMiningWorldQuests.inc",$query+' " WHERE ID IN(41204,41694) ORDER BY ID"')
}
if($LegionMiningWorldQuests -or $LeystoneBasilisks -or $RegionalLeystoneBasilisks -or $StormheimBasiliskBoundary -or $LeywormsWorldQuest -or $LeystoneRumblers -or $CorruptedRooksguard -or $CorruptedRooksguardOriginal){
 $probeSource = "$PSScriptRoot/LegionMiningWorldQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMarleyFlight.inc",$query+' " WHERE ID IN(25106,25108,25120,25151,25175) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeBaeldunRescue.inc",$query+' " WHERE ID IN(25120,25153,25163,25174,25182) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/LegionMiningWorldQuests.inc",$query+' " WHERE ID IN(41200,41201,41202,41203,41204,41205,41432,41433,41434,41435,41437,41438,41439,41440,41441,41442,41443,41444,41445,41454,41455,41457,41458,41459,41460,41495,41496,41497,41694,45727) ORDER BY ID"')
}
if($CorruptedRooksguard -or $CorruptedRooksguardOriginal){
 $probeSource = "$PSScriptRoot/NativeCorruptedRooksguard.cpp"
}
if($LeystoneBasilisks -or $LeywormsWorldQuest -or $LeystoneRumblers){
 $probeSource = "$PSScriptRoot/LegionMiningCreaturesNative.cpp"
 [IO.File]::WriteAllText("$out/LegionMiningCreatures.inc",$query+' " WHERE ID IN(41196,41198,41199,41498,41500,41502,41503,41504,41505,41506,41507,41694,45727) ORDER BY ID"')
}
if($OurLastHope){
 $probeSource = "$PSScriptRoot/NativeOurLastHope.cpp"
 [IO.File]::WriteAllText("$out/NativeOurLastHope.inc",$query+' " WHERE ID IN(38668,38669,38672,40422) ORDER BY ID"')
}
if($WardensBreakingOut){
 $probeSource = "$PSScriptRoot/NativeWardensBreakingOut.cpp"
 [IO.File]::WriteAllText("$out/NativeWardensBreakingOut.inc",$query+' " WHERE ID IN(38669,38672) ORDER BY ID"')
}
if($RiseIllidari){
 $probeSource = "$PSScriptRoot/NativeRiseIllidari.cpp"
 [IO.File]::WriteAllText("$out/NativeRiseIllidari.inc",$query+' " WHERE ID IN(38672,38690) ORDER BY ID"')
}
if($VashjirGunpowder){
 $probeSource = "$PSScriptRoot/NativeVashjirGunpowder.cpp"
 [IO.File]::WriteAllText("$out/NativeVashjirGunpowder.inc",$query+' " WHERE ID IN(25384,25602,25358,25459,25651) ORDER BY ID"')
}
if($MoongladeDreamway){
 $probeSource = "$PSScriptRoot/NativeMoongladeDreamway.cpp"
 [IO.File]::WriteAllText("$out/NativeMoongladeDreamway.inc",$query+' " WHERE ID IN(40644,40645) ORDER BY ID"')
}
if($DreamgroveJourney){
 $probeSource = "$PSScriptRoot/NativeDreamgroveJourney.cpp"
 [IO.File]::WriteAllText("$out/NativeMoongladeDreamway.inc",$query+' " WHERE ID IN(40644,40645,40646) ORDER BY ID"')
}
if($DruidArtifactChoice){
 $probeSource = "$PSScriptRoot/NativeDruidArtifactChoice.cpp"
 [IO.File]::WriteAllText("$out/NativeDruidArtifactChoice.inc",$query+' " WHERE ID IN(40645,40646,40701,40702,40703,40781,40783,42428,41468,40649,40838,42430,40647,41689) ORDER BY ID"')
}
if($NethergardeFlags){
 $probeSource = "$PSScriptRoot/NativeNethergardeFlags.cpp"
 [IO.File]::WriteAllText("$out/NativeNethergardeFlags.inc",$query+' " WHERE ID IN(35486,35492,35750,35751) ORDER BY ID"')
}
if($DreadmaulPots){
 $probeSource = "$PSScriptRoot/NativeDreadmaulPots.cpp"
 [IO.File]::WriteAllText("$out/NativeDreadmaulPots.inc",$query+' " WHERE ID IN(35496,35761,35764,36292) ORDER BY ID"')
}
if($OrolakLapidary){
 $probeSource = "$PSScriptRoot/NativeOrolakLapidary.cpp"
 [IO.File]::WriteAllText("$out/NativeOrolakLapidary.inc",$query+' " WHERE ID IN(36314,36352,36378,36380) ORDER BY ID"')
}
if($StarfallEye){
 $probeSource = "$PSScriptRoot/NativeStarfallEye.cpp"
 [IO.File]::WriteAllText("$out/NativeStarfallEye.inc",$query+' " WHERE ID IN(33062,33066,33112,33115,33359) ORDER BY ID"')
}
if($MautiRevenge){
 $probeSource = "$PSScriptRoot/NativeMautiRevenge.cpp"
 [IO.File]::WriteAllText("$out/NativeMautiRevenge.inc",$query+' " WHERE ID IN(29114,29115,29116,29118,29120,29213,29226,29227,29228,29229,29230,29231) ORDER BY ID"')
}
if($GulvarSoulShards){
 $probeSource = "$PSScriptRoot/NativeGulvarSoulShards.cpp"
 [IO.File]::WriteAllText("$out/NativeGulvarSoulShards.inc",$query+' " WHERE ID IN(33066,33112,33114,33116,33168) ORDER BY ID"')
}
if($ZorbinShrinker){
 $probeSource = "$PSScriptRoot/ZorbinShrinkerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeZorbinShrinker.inc",$query+' " WHERE ID=25465"')
}
if($LittlePayback){
 $probeSource = "$PSScriptRoot/LittlePaybackNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLittlePayback.inc",$query+' " WHERE ID IN(25588,25589) ORDER BY ID"')
}
if($HoldfastTreasure){
 $probeSource = "$PSScriptRoot/HoldfastTreasureNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHoldfastTreasure.inc",$query+' " WHERE ID IN(25590,25596,25609,25610,25627,25628) ORDER BY ID"')
}
if($GadgetzanCooking){
 $probeSource = "$PSScriptRoot/GadgetzanCookingNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGadgetzanCooking.inc",$query+' " WHERE ID IN(6611,6612,13825) ORDER BY ID"')
}
if($ScourgeEngineer){
 $probeSource = "$PSScriptRoot/ScourgeEngineerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeScourgeEngineer.inc",$query+' " WHERE ID IN(27489,27522,27524) ORDER BY ID"')
}
if($NorthpassCaravan){
 $probeSource = "$PSScriptRoot/NorthpassCaravanNative.cpp"
 [IO.File]::WriteAllText("$out/NativeNorthpassCaravan.inc",$query+' " WHERE ID IN(27373,27448,27465,27466,27487,27488,27489,27522) ORDER BY ID"')
}
if($EngineeringTurnIn){
 $probeSource = "$PSScriptRoot/EngineeringTurnInNative.cpp"
 [IO.File]::WriteAllText("$out/NativeEngineeringTurnIn.inc",$query+' " WHERE ID IN(29475,29477) ORDER BY ID"')
}
if($GurubashiChallenge){
 $probeSource = "$PSScriptRoot/GurubashiChallengeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGurubashiChallenge.inc",$query+' " WHERE ID IN(26451,26452) ORDER BY ID"')
}
if($DefendTheTree){
 $probeSource = "$PSScriptRoot/DefendTheTreeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDefendTheTree.inc",$query+' " WHERE ID IN(13928,13935,26456) ORDER BY ID"')
}
if($LashtailRituals){
 $probeSource = "$PSScriptRoot/LashtailRitualsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLashtailRituals.inc",$query+' " WHERE ID IN(26351,26359,26360,26362,26386,26772,26773,26774,26775,26776) ORDER BY ID"')
}
$sharedQuestChestIds = '9441,9442,9447,11208,11716,11717,12510,12514,13034,13426,24941,25291,25504,25505,25509,25515,25516,25532,25533,25767,26061,26062,26067,26934,26978,27188,27189,27190,27348,27413,28325,29756,30466'
if($SharedQuestChests){
 $probeSource = "$PSScriptRoot/SharedQuestChestNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSharedQuestChest.inc",$query+(' " WHERE ID IN({0}) ORDER BY ID"' -f $sharedQuestChestIds))
}
if($TasteForEggs -or $TasteForEggsBaseline){
 $probeSource = "$PSScriptRoot/SharedQuestChestNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSharedQuestChest.inc",$query+' " WHERE ID IN (29987,29988,29989) ORDER BY ID"')
}
if($PandariaGathering -or $PandariaGatheringBaseline){
 $probeSource = "$PSScriptRoot/SharedQuestChestNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSharedQuestChest.inc",$query+' " WHERE ID IN (29577,29581,30130,30351,30479,30790,30943,31086) ORDER BY ID"')
}
if($KotaBlend -or $KotaBlendBaseline -or $KotaFairTrade -or $KotaFairTradeBaseline){
 $probeSource = "$PSScriptRoot/SharedQuestChestNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSharedQuestChest.inc",$query+' " WHERE ID IN (30744,30746) ORDER BY ID"')
}
if($DeathforgePacks -or $DeathforgePacksBaseline){
 $probeSource = "$PSScriptRoot/DeathforgePacksNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($NetherstormTransforms -or $NetherstormTransformsBaseline -or $ManaforgeConsoles -or $ManaforgeConsolesBaseline){
 $probeSource = "$PSScriptRoot/NetherstormTransformsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($NetherResidue -or $NetherResidueBaseline){
 $probeSource = "$PSScriptRoot/NetherResidueNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ZulDrakProphet){
 $probeSource = "$PSScriptRoot/ZulDrakProphetNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($RexxarsWhistle -or $RexxarsWhistleBaseline){
 $probeSource = "$PSScriptRoot/RexxarsWhistleNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ShatteredSunOffers -or $ShatteredSunOffersBaseline){
 $probeSource = "$PSScriptRoot/ShatteredSunOffersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($RazaaniOrbs -or $RazaaniOrbsBaseline){
 $probeSource = "$PSScriptRoot/RazaaniOrbsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DunArgolWarGolem -or $DunArgolWarGolemBaseline){
 $probeSource = "$PSScriptRoot/DunArgolWarGolemNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ArgentChampionOffers -or $ArgentChampionOffersBaseline -or $ArgentChillmaw -or $ArgentChillmawBaseline){
 $probeSource = "$PSScriptRoot/ArgentChampionOffersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($FrostfinBait -or $FrostfinBaitBaseline){
 $probeSource = "$PSScriptRoot/FrostfinBaitNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($QuetzlunRitual -or $QuetzlunRitualBaseline){
 $probeSource = "$PSScriptRoot/QuetzlunRitualNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ShadowVaultFlags -or $ShadowVaultFlagsBaseline){
 $probeSource = "$PSScriptRoot/ShadowVaultFlagsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DarkmenderTincture -or $DarkmenderTinctureBaseline -or $Scalps){
 $probeSource = "$PSScriptRoot/DarkmenderTinctureNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($IcecrownRiders -or $IcecrownRidersBaseline){
 $probeSource = "$PSScriptRoot/IcecrownRidersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($IcecrownBloodbane -or $IcecrownBloodbaneBaseline){
 $probeSource = "$PSScriptRoot/IcecrownBloodbaneNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DragonblightThelzan -or $DragonblightThelzanBaseline){
 $probeSource = "$PSScriptRoot/DragonblightThelzanNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($StormPeaksDrakkensryd -or $StormPeaksDrakkensrydBaseline -or $StormPeaksHodirHelm -or $StormPeaksHodirMaterials -or $StormPeaksHodirMaterialsBaseline -or $IcecrownOpportunity -or $IcecrownOpportunityBaseline -or $FjornsAnvil -or $FjornsAnvilBaseline -or $Krolmir -or $KrolmirBaseline -or $TerraceOfTheMakers -or $BrothersBronzebeard -or $BrothersBronzebeardBaseline -or $FrenzyheartDailies -or $SarthisRitual -or $Rethhedron -or $KingOfTheMountain -or $KingOfTheMountainBaseline -or $LegionObelisks -or $LegionObelisksBaseline){
 $probeSource = if($LegionObelisks -or $LegionObelisksBaseline){"$PSScriptRoot/LegionObelisksNative.cpp"}else{"$PSScriptRoot/StormPeaksDrakkensrydNative.cpp"}
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($IcecrownBattlescar -or $IcecrownBattlescarBaseline -or $IcecrownBansheeBaseline -or $IcecrownBanshee){
 $probeSource = "$PSScriptRoot/IcecrownBattlescarNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($HellHathFury -or $HellHathFuryBaseline){
 $probeSource = "$PSScriptRoot/HellHathFuryNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($HotLava){
 $probeSource = "$PSScriptRoot/HotLavaNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHotLava.inc",$query+' " WHERE ID=13880"')
}
if($ClassWeaponOffers){
 $probeSource = "$PSScriptRoot/ClassWeaponOffersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($Siegebreaker){
 $probeSource = "$PSScriptRoot/SiegebreakerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSiegebreaker.inc",$query+' " WHERE ID IN(24569,24572) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($CrystalClarity){
 $probeSource = "$PSScriptRoot/CrystalClarityNative.cpp"
 [IO.File]::WriteAllText("$out/NativeCrystalClarity.inc",$query+' " WHERE ID IN(32468,32469,32470,32471) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($EasternQuestObjects){
 $probeSource = "$PSScriptRoot/EasternQuestObjectsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeEasternQuestObjects.inc",$query+' " WHERE ID IN(26304,26717,26719,26723,26724,26780) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($CozzlesPlan){
 $probeSource = "$PSScriptRoot/CozzlesPlanNative.cpp"
 [IO.File]::WriteAllText("$out/NativeCozzlesPlan.inc",$query+' " WHERE ID=26352"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($SearchTheBole){
 $probeSource = "$PSScriptRoot/SearchTheBoleNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSearchTheBole.inc",$query+' " WHERE ID IN(26476,26477,26478) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($DartolRod){
 $probeSource = "$PSScriptRoot/DartolRodNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDartolRod.inc",$query+' " WHERE ID IN(13989,26477,26478,26479,26480) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($TruePowerOfTheRod){
 $probeSource = "$PSScriptRoot/TruePowerOfTheRodNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTruePowerOfTheRod.inc",$query+' " WHERE ID IN(26481,26482) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($FoulwealdDefense){
 $probeSource = "$PSScriptRoot/FoulwealdDefenseNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFoulwealdDefense.inc",$query+' " WHERE ID IN(13989,26480,26481,26482) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($DefiledRelics){
 $probeSource = "$PSScriptRoot/DefiledRelicsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDefiledRelics.inc",$query+' " WHERE ID=14333"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($WindshearHuntressCages){
 $probeSource = "$PSScriptRoot/WindshearHuntressCagesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWindshearHuntressCages.inc",$query+' " WHERE ID IN(25662,25669) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($GnomereganTeam){
 $probeSource = "$PSScriptRoot/GnomereganTeamNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGnomereganTeam.inc",$query+' " WHERE ID IN(26939,26941,26942,26944) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($StonetalonItemTargets){
 $probeSource = "$PSScriptRoot/StonetalonItemTargetsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeStonetalonItemTargets.inc",$query+' " WHERE ID IN(25847,25848,26066,26067,26068) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($BarrierToEntry){
 $probeSource = "$PSScriptRoot/BarrierToEntryNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBarrierToEntry.inc",$query+' " WHERE ID IN(25945,25999,26001) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN(13909,28325,29360,29418) ORDER BY ID"')
}
if($GnomereganRings){
 $probeSource = "$PSScriptRoot/GnomereganRingsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGnomereganRings.inc",$query+' " WHERE ID IN(2945,2947,2948,2949,2950,2951,2952,2953,4601,4602,4603,4604,4605,4606) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($BlackfathomBloodsail){
 $probeSource = "$PSScriptRoot/BlackfathomBloodsailNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBlackfathomBloodsail.inc",$query+' " WHERE ID IN(9259,26897,26898,34672) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($SoothingSpirits){
 $probeSource = "$PSScriptRoot/SoothingSpiritsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSoothingSpirits.inc",$query+' " WHERE ID=26777"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($SoothingSeeds){
 $probeSource = "$PSScriptRoot/SoothingSeedsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSoothingSeeds.inc",$query+' " WHERE ID IN(24566,24570,24571) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($HonoringDead){
 $probeSource = "$PSScriptRoot/HonoringDeadNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHonoringDead.inc",$query+' " WHERE ID IN(24568,24573) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($CryOfTheBanshee){
 $probeSource = "$PSScriptRoot/CryOfTheBansheeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeCryOfTheBanshee.inc",$query+' " WHERE ID IN(28538,28566,28587) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($Bramblestaff -or $BramblestaffBaseline){
 $probeSource = "$PSScriptRoot/BramblestaffNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBramblestaff.inc",$query+' " WHERE ID=25027"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($Firestarter -or $FirestarterBaseline){
 $probeSource = "$PSScriptRoot/FirestarterNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFirestarter.inc",$query+' " WHERE ID IN(14195,14196,14198) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($HordeClassIntroductions){
 $probeSource = "$PSScriptRoot/HordeClassIntroductionsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHordeClassIntroductions.inc",$query+' " WHERE ID IN(27281,27298,27304,27365,27403,27434,28290,28299,28301,28302,28303,28457,28459,28465,28466,28473) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DesolaceVortex -or $DesolaceVortexBaseline){
 $probeSource = "$PSScriptRoot/DesolaceVortexNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDesolaceVortex.inc",$query+' " WHERE ID IN(14196,14198) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($StratholmeWeaponPlans -or $StratholmeWeaponPlansBaseline){
 $probeSource = "$PSScriptRoot/StratholmeWeaponPlansNative.cpp"
 [IO.File]::WriteAllText("$out/NativeStratholmeWeaponPlans.inc",$query+' " WHERE ID=27230"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($RetiredQuestPrerequisites -or $RetiredQuestPrerequisitesBaseline){
 $probeSource = "$PSScriptRoot/RetiredQuestPrerequisitesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRetiredQuestPrerequisites.inc",$query+' " WHERE ID IN(7722,7737,13662,24690,24739,24740,25021,25025,27081) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($LevelFiftyOpenRoutes -or $LevelFiftyOpenRoutesBaseline){
 $probeSource = "$PSScriptRoot/LevelFiftyOpenRoutesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLevelFiftyOpenRoutes.inc",$query+' " WHERE ID IN(7141,7142,7221,7222,8275,8280,8281,9344,9345,10213,28638,28745,28782) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeSharedQuestChest.inc",$query+(' " WHERE ID IN({0}) ORDER BY ID"' -f $sharedQuestChestIds))
}
if($FeralfenMessenger -or $FeralfenMessengerBaseline){
 $probeSource = "$PSScriptRoot/FeralfenMessengerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFeralfenMessenger.inc",$query+' " WHERE ID IN(9801,9803) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($HellfireTransformQuests -or $HellfireTransformQuestsBaseline){
 $probeSource = "$PSScriptRoot/HellfireTransformQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHellfireTransformQuests.inc",$query+' " WHERE ID IN(9372,10255,10368,10369) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($BoreanResearchQuests -or $BoreanResearchQuestsBaseline){
 $probeSource = "$PSScriptRoot/BoreanResearchQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DetaCuller -or $DetaCullerBaseline -or $ZethGorCatalog -or $ZethGorBurn -or $ZethGorBurnBaseline -or $TakenInTheNight -or $BloodForBlood -or $NetherwingFeeding -or $NetherwingFeedingBaseline -or $DragonmawMutton -or $TitaniumPowder -or $Zuluhed -or $ZuluhedBaseline){
 $probeSource = "$PSScriptRoot/LevelSixtyQuestRoutesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ArathiAssaultQuests){
 $probeSource = "$PSScriptRoot/ArathiAssaultQuestNative.cpp"
 [IO.File]::WriteAllText("$out/NativeArathiAssaultQuests.inc",$query+' " WHERE ID IN(8105,8120) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($HalaaDefense -or $HalaaDefenseBaseline){
 $probeSource = "$PSScriptRoot/HalaaDefenseNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($RiftLords){
 $probeSource = "$PSScriptRoot/RiftLordsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($DurnholdeDiversion -or $DurnholdeDiversionBaseline -or $DurnholdeEscape -or $DurnholdeEscapeBaseline){
 $probeSource = "$PSScriptRoot/DurnholdeDiversionNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($SvalaQuest){
 $probeSource = "$PSScriptRoot/SvalaQuestNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($VioletHoldContainment -or $VioletHoldContainmentBaseline){
 $probeSource = "$PSScriptRoot/VioletHoldContainmentNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ScryersScryer){
 $probeSource = "$PSScriptRoot/ScryersScryerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($PitSaronDeliverance -or $PitSaronDeliveranceBaseline){
 $probeSource = "$PSScriptRoot/PitSaronDeliveranceNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($ShatteredMercy -or $ShatteredMercyBaseline){
 $probeSource = "$PSScriptRoot/ShatteredMercyNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($QuenchingTheBlade){
 $probeSource = "$PSScriptRoot/QuenchingTheBladeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($EmeraldAcorns -or $EmeraldAcornsBaseline -or $EmeraldAcornsPortalBaseline){
 $probeSource = "$PSScriptRoot/EmeraldAcornsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBoreanResearchQuests.inc",$query+' " WHERE ID IN(11788,11798,11864,11865,11868,11899,11909) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($UnGoroBadlandsCollections -or $UnGoroBadlandsCollectionsBaseline){
 $probeSource = "$PSScriptRoot/UnGoroBadlandsCollectionsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeUnGoroBadlandsCollections.inc",$query+' " WHERE ID IN(24701,24865,27825,27879) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeSharedQuestChest.inc",$query+(' " WHERE ID IN({0}) ORDER BY ID"' -f $sharedQuestChestIds))
}
if($Slitherblade -or $SlitherbladeBaseline){
 $probeSource = "$PSScriptRoot/SlitherbladeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSlitherblade.inc",$query+' " WHERE ID IN(14256,14257,14260,14264,14268,14282) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeClassWeaponOffers.inc",$query+' " WHERE ID IN(27280,27282,27353,27355,27397,27402) ORDER BY ID"')
}
if($OrgrimmarGatekeeper){$probeSource = "$PSScriptRoot/OrgrimmarGatekeeperNative.cpp"}
if($HandMeDowns){
 $probeSource = "$PSScriptRoot/HandMeDownsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHandMeDowns.inc",$query+' " WHERE ID=14469"')
}
if($WingsOfSteel){$probeSource = "$PSScriptRoot/WingsOfSteelNative.cpp"}
if($AzshariteCore){
 $probeSource = "$PSScriptRoot/AzshariteCoreNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAzshariteCore.inc",$query+' " WHERE ID=14310"')
}
if($AllianceParatrooper){$probeSource = "$PSScriptRoot/AllianceParatrooperNative.cpp"}
if($AgamandExtraction){
 $probeSource = "$PSScriptRoot/AgamandExtractionNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAgamandQuest.inc",$query+' " WHERE ID=25006"')
}
if($TarasTarScraper -or $TarasTarScraperBaseline){
 $probeSource = "$PSScriptRoot/TarasTarScraperNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTarasTarScraper.inc",$query+' " WHERE ID IN(24699,24737) ORDER BY ID"')
}
if($TributeCollectionQuests -or $TributeCollectionQuestsBaseline){
 $probeSource = "$PSScriptRoot/TributeCollectionQuestsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTributeCollectionQuests.inc",$query+' " WHERE ID IN(4083,9268) ORDER BY ID"')
}
if($BloodpetalSeed){
 $probeSource = "$PSScriptRoot/BloodpetalSeedNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBloodpetalSeedQuest.inc",$query+' " WHERE ID=24686"')
}
if($TanarisSwarmer){
 $probeSource = "$PSScriptRoot/TanarisSwarmerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTanarisSwarmerQuest.inc",$query+' " WHERE ID=24953"')
}
if($EarlyQuestRepairs){
 $probeSource = "$PSScriptRoot/EarlyQuestRepairsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeEarlyQuestRepairs.inc",$query+' " WHERE ID IN(13545,11117,11431,1783,1786,14046,13646,13899,13645,1020,26474)"')
}
if($SwiftDiscipline -or $SwiftDisciplineBaseline){
 $probeSource = "$PSScriptRoot/SwiftDisciplineNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSwiftDisciplineQuest.inc",$query+' " WHERE ID=9066"')
}
if($ExtinguishingHope -or $ExtinguishingHopeBaseline){
 $probeSource = "$PSScriptRoot/ExtinguishingHopeNative.cpp"
 [IO.File]::WriteAllText("$out/NativeExtinguishingHopeQuest.inc",$query+' " WHERE ID IN (26391,28817,28818,28819,28820,28821,28822,28823,29083,31145)"')
}
if($MulgoreCages -or $MulgoreCagesBaseline){
 $probeSource = "$PSScriptRoot/MulgoreCagesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMulgoreCagesQuest.inc",$query+' " WHERE ID IN (14452,24852,14458)"')
}
if($AshenvaleFelWood -or $AshenvaleFelWoodBaseline){
 $probeSource = "$PSScriptRoot/AshenvaleFelWoodNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAshenvaleFelWoodQuest.inc",$query+' " WHERE ID IN (26453,26454)"')
}
if($ElwynnQuests -or $ElwynnQuestsBaseline){
 $probeSource = "$PSScriptRoot/ElwynnQuestRoutesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeElwynnQuests.inc",$query+' " WHERE ID IN (11,35,37,40,45,46,52,71,239,5545)"')
}
if($SupplyChests -or $SupplyChestsBaseline){
 $probeSource = "$PSScriptRoot/QuestSupplyChestsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($ForestHeart -or $ForestHeartBaseline){
 $probeSource = "$PSScriptRoot/ForestHeartNative.cpp"
 [IO.File]::WriteAllText("$out/NativeForestHeartQuest.inc",$query+' " WHERE ID=13796"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($DarkmoonStrength){
 $probeSource = "$PSScriptRoot/DarkmoonStrengthNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDarkmoonStrength.inc",$query+' " WHERE ID=29433"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 foreach($file in @('Entities/Player/KillRewarder.cpp','Entities/Unit/Unit.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp','World/World.cpp')){
  if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
 }
}
if($Tortusk){
 $probeSource = "$PSScriptRoot/TortuskNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTortusk.inc",$query+' " WHERE ID=13968"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($ClusterCluck){
 $probeSource = "$PSScriptRoot/ClusterCluckNative.cpp"
 [IO.File]::WriteAllText("$out/NativeClusterCluck.inc",$query+' " WHERE ID=24671"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Maelstrom/LostIsles/lost_isles.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the clucker change'}
}
if($PoolPony){
 $probeSource = "$PSScriptRoot/PoolPonyNative.cpp"
 [IO.File]::WriteAllText("$out/NativePoolPony.inc",$query+' " WHERE ID=24864"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Maelstrom/LostIsles/lost_isles.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the hatchling change'}
}
if($MinerTroubles){
 $probeSource = "$PSScriptRoot/MinerTroublesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMinerTroubles.inc",$query+' " WHERE ID=14021"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Maelstrom/LostIsles/lost_isles.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the miner change'}
 if((Get-Item "$repo/src/server/game/Maps/Map.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the scoped miner change'}
}
if($DreadHead){
 $probeSource = "$PSScriptRoot/DreadHeadNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDreadHead.inc",$query+' " WHERE ID=13842"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Kalimdor/zone_ashenvale.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the Durak change'}
}
if($CaravanDelivery){
 $probeSource = "$PSScriptRoot/CaravanDeliveryNative.cpp"
 [IO.File]::WriteAllText("$out/NativeCaravanDelivery.inc",$query+' " WHERE ID=13975"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Kalimdor/zone_the_barrens.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the delivery change'}
 foreach($file in @('Maps/Map.cpp','Entities/Player/Player.cpp')){
  if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates the delivery change in $file"}
 }
}
if($WebbedResearcher){
 $probeSource = "$PSScriptRoot/WebbedResearcherNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWebbedResearcher.inc",$query+' " WHERE ID=9670"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Kalimdor/zone_bloodmyst_isle.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the webbed-creature implementation'}
}
if($LiFeiDuel){
 $probeSource = "$PSScriptRoot/LiFeiDuelNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLiFeiDuel.inc",$query+' " WHERE ID=29421"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Pandaria/zone_the_wandering_isle.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the Li Fei change'}
}
if($WanderingFirstLesson){
 $probeSource = "$PSScriptRoot/WanderingFirstLessonNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWanderingLesson.inc",$query+' " WHERE ID BETWEEN 30033 AND 30045 OR ID IN (30027,29406,29408,29409,29410,29414,29417,29418,29419,29424,29522,29524)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($WanderingIsleSouth){
 $probeSource = "$PSScriptRoot/WanderingIsleSouthNative.cpp"
 $questIds = '29792,29793,29794,29795,29796,29797,30589,30590,30591'
 if($WanderingIsleThorn -or $WanderingIsleThornBaseline){$questIds+=',29665,29798,29799,30767'}
 if($WanderingIsleDeparture){$questIds+=',29800,31450'}
 [IO.File]::WriteAllText("$out/NativeWanderingIsleSouth.inc",$query+(' " WHERE ID IN ({0})"' -f $questIds))
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($ShangXiEscort){
 $probeSource = "$PSScriptRoot/ShangXiEscortNative.cpp"
 [IO.File]::WriteAllText("$out/NativeShangXiEscort.inc",$query+' " WHERE ID BETWEEN 29787 AND 29792"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Pandaria/zone_the_wandering_isle.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the Shang Xi change'}
 if((Get-Item "$repo/src/server/game/Maps/Map.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the scoped Shang Xi summon'}
}
if($YurivPendant){
 $probeSource = "$PSScriptRoot/YurivPendantNative.cpp"
 [IO.File]::WriteAllText("$out/NativeYurivPendant.inc",$query+' " WHERE ID=264"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if((Get-Item "$repo/src/server/game/Spells/SpellMgr.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the pendant lock correction'}
}
if($FelfireCanister){
 $probeSource = "$PSScriptRoot/FelfireCanisterNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFelfireCanister.inc",$query+' " WHERE ID=13730"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Kalimdor/zone_ashenvale.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the Felfire channel change'}
}
if($LifebringerSapling){
 $probeSource = "$PSScriptRoot/LifebringerSaplingNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLifebringerSapling.inc",$query+' " WHERE ID=13925"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if((Get-Item "$repo/src/server/game/AI/SmartScripts/SmartScript.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the sapling credit change'}
}
if($LordamereCannon){
 $probeSource = "$PSScriptRoot/LordamereCannonNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLordamereCannon.inc",$query+' " WHERE ID=27232"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/EasternKingdoms/zone_silverpine_forest.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the Lordamere cannon'}
 if((Get-Item "$repo/src/server/game/Maps/Map.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the accepted scope for the Lordamere waves'}
}
if($TitansTerminal){
 $probeSource = "$PSScriptRoot/TitansTerminalNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTitansTerminal.inc",$query+' " WHERE ID=13918"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 $scripts=$libs|Where-Object {$_ -match 'scripts[\\/]Release[\\/]scripts.lib$'}|Select-Object -First 1
 if(!$scripts -or (Get-Item "$repo/src/server/scripts/Kalimdor/zone_darkshore.cpp").LastWriteTimeUtc -gt (Get-Item $scripts).LastWriteTimeUtc){throw 'Actual scripts library predates the buried marker selection'}
 foreach($file in @('AI/SmartScripts/SmartScript.cpp','Entities/Object/Object.cpp')){
  if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
 }
}
if($BattleboarTroughs -or $BattleboarTroughsBaseline){
 $probeSource = "$PSScriptRoot/BattleboarTroughsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBattleboarTroughs.inc",$query+' " WHERE ID=14461"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($BattleboarTroughs -and (Get-Item "$repo/src/server/game/Spells/Spell.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the torch hit fix'}
}
if($FelfireSeedlings -or $FelfireSeedlingsBaseline){
 $probeSource = "$PSScriptRoot/FelfireSeedlingsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFelfireSeedlings.inc",$query+' " WHERE ID IN (9526,26446)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($FelfireSeedlings){
  foreach($file in @('Handlers/SpellHandler.cpp','Spells/Spell.cpp','Entities/GameObject/GameObject.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($AirfieldFirefighting -or $AirfieldFirefightingBaseline){
 $probeSource = "$PSScriptRoot/AirfieldFirefightingNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAirfieldFirefighting.inc",$query+' " WHERE ID=26078"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($NoTanks -or $NoTanksBaseline){
 $probeSource="$PSScriptRoot/NoTanksNative.cpp"
 [IO.File]::WriteAllText("$out/NativeNoTanks.inc",$query+' " WHERE ID IN(26329,26333)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($NoTanks){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($KezanHotRod -or $KezanHotRodBaseline){
 $probeSource="$PSScriptRoot/KezanHotRodNative.cpp"
 [IO.File]::WriteAllText("$out/NativeKezanHotRod.inc",$query+' " WHERE ID IN(28349,14071)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($ForestEttin -or $ForestEttinBaseline){
 $probeSource="$PSScriptRoot/ForestEttinNative.cpp"
 [IO.File]::WriteAllText("$out/NativeForestEttin.inc",$query+' " WHERE ID IN(27082,27088)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($HuoOfferings -or $HuoOfferingsBaseline){
 $probeSource="$PSScriptRoot/HuoOfferingsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHuoOfferings.inc",$query+' " WHERE ID IN(29421,29422,29423,29521)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($singingPoolsProbe){
 $probeSource="$PSScriptRoot/SingingPoolsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSingingPools.inc",$query+' " WHERE ID IN (29423,29521,29661,29662,29663,29665,29666,29676,29677,29678,29679,29680,29768,29769,29770,29771,29772,29774,29775,29776,29777,29778,29779,29780,29781,29782,29783,29784,29785,29786,29787)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($ChallengerFires -or $ChallengerFiresBaseline){
 $probeSource="$PSScriptRoot/ChallengerFiresNative.cpp"
 [IO.File]::WriteAllText("$out/NativeChallengerFires.inc",$query+' " WHERE ID IN(29420,29422,29664)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($IlgalarWard -or $IlgalarWardBaseline){
 $probeSource="$PSScriptRoot/IlgalarWardNative.cpp"
 [IO.File]::WriteAllText("$out/NativeIlgalarWard.inc",$query+' " WHERE ID IN(26693,26694)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($BlackrockPrisoners -or $BlackrockPrisonersBaseline){
 $probeSource="$PSScriptRoot/BlackrockPrisonersNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBlackrockPrisoners.inc",$query+' " WHERE ID IN(26640,26646)"')
 if($BlackrockPrisoners -and (Get-Item "$repo/src/server/game/Entities/GameObject/GameObject.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'The actual game library predates the Blackrock pen'}
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($RedridgeSeaforium -or $RedridgeSeaforiumBaseline){
 $probeSource="$PSScriptRoot/RedridgeSeaforiumNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRedridgeSeaforium.inc",$query+' " WHERE ID IN(26646,26651)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($StaggeringEffort -or $StaggeringEffortBaseline){
 $probeSource="$PSScriptRoot/StaggeringEffortNative.cpp"
 [IO.File]::WriteAllText("$out/NativeStaggeringEffort.inc",$query+' " WHERE ID=26557"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($DownWithCrushcog -or $DownWithCrushcogBaseline){
 $probeSource="$PSScriptRoot/DownWithCrushcogNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDownWithCrushcog.inc",$query+' " WHERE ID IN(26342,26364)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($DownWithCrushcog){
  if((Get-Item "$repo/src/server/game/Maps/Map.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates orbital marker scope'}
  if((Get-Item "$repo/src/server/scripts/EasternKingdoms/zone_dun_morogh.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){throw 'Actual scripts library predates the assault'}
 }
}
if($PaintItBlack -or $PaintItBlackBaseline){
 $probeSource="$PSScriptRoot/PaintItBlackNative.cpp"
 [IO.File]::WriteAllText("$out/NativePaintItBlack.inc",$query+' " WHERE ID IN(26339,26342)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($PaintItBlack){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Entities/GameObject/QuestItemObjectUse.h','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($WestfallRise){
 $probeSource="$PSScriptRoot/WestfallRiseNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWestfallRise.inc",$query+' " WHERE ID IN (123,26266,26286,26297,26319,26320,26322,26370,26378,26761,28562,39691,40519,42740,42978,42982,44663,46272,46282)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($DeeprunRat){
 $probeSource="$PSScriptRoot/DeeprunRatNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDeeprunRat.inc",$query+' " WHERE ID IN (6661,26322)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($HighestQuestPOI -or $VisionQuestPOI -or $LegacyQuestPOI -or $OslowQuestPOI -or $MoonkinQuestPOI -or $CameraQuestPOI -or $CrystalClarityPOI){$probeSource="$PSScriptRoot/QuestMapMarkersNative.cpp"}
if($EtchedNote){
 $probeSource="$PSScriptRoot/EtchedNoteNative.cpp"
 [IO.File]::WriteAllText("$out/NativeEtchedNote.inc",$query+' " WHERE ID IN (24852,3092,27021)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($ForemanOslow){
 $probeSource="$PSScriptRoot/ForemanOslowNative.cpp"
 [IO.File]::WriteAllText("$out/NativeForemanOslow.inc",$query+' " WHERE ID IN (26519,26520)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($WestfallVision){
 $probeSource="$PSScriptRoot/WestfallVisionNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWestfallVision.inc",$query+' " WHERE ID IN (26319,26320,26322)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($WestfallStew -or $WestfallStewBaseline){
 $probeSource="$PSScriptRoot/WestfallStewNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWestfallStew.inc",$query+' " WHERE ID IN(26266,26271,26289,26322)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($PricelessTreasures -or $PricelessTreasuresBaseline){
 $probeSource="$PSScriptRoot/PricelessTreasuresNative.cpp"
 [IO.File]::WriteAllText("$out/NativePricelessTreasures.inc",$query+' " WHERE ID IN(25937)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($PricelessTreasures){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($ScorpidVenom -or $ScorpidVenomBaseline){
 $probeSource="$PSScriptRoot/ScorpidVenomNative.cpp"
 [IO.File]::WriteAllText("$out/NativeScorpidVenom.inc",$query+' " WHERE ID IN(25165,25170)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($BrazieBasicBotany -or $BrazieFlowerPower -or $BrazieGhouls -or $BraziePumpkin -or $BrazieWarden -or $BrazieGarden){
 $probeSource="$PSScriptRoot/BrazieBasicBotanyNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBrazieBasicBotany.inc",$query+' " WHERE ID IN (28733,28617,28744,28747,28748,28751)"')
 $brazieStage = if($BrazieGarden){6}elseif($BrazieWarden){5}elseif($BraziePumpkin){4}elseif($BrazieGhouls){3}elseif($BrazieFlowerPower){2}else{1}
 [IO.File]::WriteAllText("$out/NativeBrazieStage.inc","constexpr unsigned BrazieStage = $brazieStage;")
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 foreach($file in @('Entities/Object/Object.cpp','Entities/Unit/Unit.cpp','Maps/Map.cpp')){
  if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
 }
 if((Get-Item "$repo/src/server/scripts/EasternKingdoms/hillsbrad_basic_botany.h").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){throw 'Actual scripts library predates Brazie'}
}
if($DarkshoreWildlifeFlight){
 $probeSource="$PSScriptRoot/DarkshoreWildlifeFlightNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDarkshoreWildlifeFlight.inc",$query+' " WHERE ID=13885"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if((Get-Item "$repo/src/server/game/Maps/Map.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the Darkshore mount scope'}
 if((Get-Item "$repo/src/server/scripts/Kalimdor/zone_darkshore.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){throw 'Actual scripts library predates the Darkshore ride'}
}
if($OldFriends){
 $probeSource="$PSScriptRoot/OldFriendsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeOldFriends.inc",$query+' " WHERE ID IN(24958,25023,25024,25184)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 foreach($file in @('Entities/Vehicle/OldFriendsFlight.h','Entities/Unit/Unit.cpp','Maps/Map.cpp')){
  if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
 }
 if((Get-Item "$repo/src/server/scripts/Maelstrom/LostIsles/lost_isles.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){throw 'Actual scripts library predates Lost Isles'}
}
if($Volcanoth -or $VolcanothBaseline){
 $probeSource="$PSScriptRoot/VolcanothNative.cpp"
 [IO.File]::WriteAllText("$out/NativeVolcanoth.inc",$query+' " WHERE ID IN(24929,24954,24958,25023,25184)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($Volcanoth){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($FromTheShadows -or $FromTheShadowsBaseline){
 $probeSource="$PSScriptRoot/FromTheShadowsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeFromTheShadows.inc",$query+' " WHERE ID IN(14159,14204,14214)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($FromTheShadows){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/Creature/TemporarySummon.cpp','Maps/Map.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
  if((Get-Item "$repo/src/server/scripts/EasternKingdoms/Gilneas/gilneas.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){throw 'Actual scripts library predates Gilneas'}
 }
}
if($WoodsEndCoffer -or $WoodsEndCofferBaseline){
 $probeSource="$PSScriptRoot/WoodsEndCofferNative.cpp"
 [IO.File]::WriteAllText("$out/NativeWoodsEndCoffer.inc",$query+' " WHERE ID IN(14386,24593,24646)"')
 [IO.File]::WriteAllText("$out/NativeKorothBanner.inc",$query+' " WHERE ID IN(14386,24468,24472,24483)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($WoodsEndCoffer){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Maps/Map.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($KorothBanner -or $KorothBannerBaseline){
 $probeSource="$PSScriptRoot/KorothBannerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeKorothBanner.inc",$query+' " WHERE ID IN(14386,24468,24472,24483)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($KorothBanner){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($SwiftclawRide -or $SwiftclawRideBaseline){
 $probeSource="$PSScriptRoot/SwiftclawRideNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSwiftclawRide.inc",$query+' " WHERE ID IN(24623,24626)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($SwiftclawRide){
  if((Get-Item "$repo/src/server/scripts/Kalimdor/zone_durotar.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){
   throw 'Actual scripts library predates zone_durotar.cpp'
  }
  if((Get-Item "$repo/src/server/game/Maps/Map.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates Map.cpp'}
 }
}
if($PerfumedGuardAnalysis -or $PerfumedGuardAnalysisBaseline){
 $probeSource="$PSScriptRoot/PerfumedGuardAnalysisNative.cpp"
 [IO.File]::WriteAllText("$out/NativePerfumedGuardAnalysis.inc",$query+' " WHERE ID IN(24536,24655,24804,24805)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($PerfumedGuardAnalysis){
  foreach($file in @('Spells/Spell.cpp','Spells/SpellEffects.cpp','Spells/PerfumedGuardAnalysis.h')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
  if((Get-Item "$repo/src/server/scripts/World/guards.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){throw 'Actual scripts library predates guards.cpp'}
 }
}
if($AdericRepose -or $KeelHarbor -or $EndgameGunship){
 $probeSource=if($EndgameGunship){"$PSScriptRoot/EndgameGunshipNative.cpp"}elseif($KeelHarbor){"$PSScriptRoot/KeelHarborNative.cpp"}else{"$PSScriptRoot/AdericReposeNative.cpp"}
 [IO.File]::WriteAllText("$out/NativeAdericRepose.inc",$query+' " WHERE ID IN(14386,14466,24678,24602,24679,24680,24681,24903)"')
 if($KeelHarbor -or $EndgameGunship){
  [IO.File]::WriteAllText("$out/NativeKeelHarbor.inc",$query+' " WHERE ID IN(14386,14466,24678,24679,24680,24681,24903,26706)"')
 }
 if($EndgameGunship){
  foreach($file in @('Entities/Transport/Transport.cpp','Maps/Map.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if((Get-Item "$repo/src/server/game/Entities/GameObject/GameObject.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){
  throw 'Actual game library predates GameObject.cpp'
 }
}
if($KneeDeep -or $KneeDeepBaseline){
 $probeSource="$PSScriptRoot/KneeDeepNative.cpp"
 [IO.File]::WriteAllText("$out/NativeKneeDeep.inc",$query+' " WHERE ID IN(24678,24920,24903,24602)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($KneeDeep){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($IncendiciteOre -or $IncendiciteOreBaseline){
 $probeSource="$PSScriptRoot/IncendiciteOreNative.cpp"
 [IO.File]::WriteAllText("$out/NativeIncendiciteOre.inc",$query+' " WHERE ID IN(25725,25735)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($IncendiciteOre){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp','Handlers/SpellHandler.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($LiberationDay -or $LiberationDayBaseline){
 $probeSource="$PSScriptRoot/LiberationDayNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLiberationDay.inc",$query+' " WHERE ID IN(24575,24677)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($LiberationDay){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Spells/Spell.cpp','Spells/SpellEffects.cpp','Handlers/SpellHandler.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($IronforgeRations -or $IronforgeRationsBaseline){
 $probeSource="$PSScriptRoot/IronforgeRationsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeIronforgeRations.inc",$query+' " WHERE ID=29351"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($IronforgeRations){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($IronforgeBait -or $IronforgeBaitBaseline){
 $probeSource="$PSScriptRoot/IronforgeBaitNative.cpp"
 [IO.File]::WriteAllText("$out/NativeIronforgeBait.inc",$query+' " WHERE ID=29350"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($IronforgeBait){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($DarkmoonBanner -or $DarkmoonBannerBaseline){
 $probeSource="$PSScriptRoot/DarkmoonBannerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDarkmoonBanner.inc",$query+' " WHERE ID=29520"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($DarkmoonBanner){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Spells/Spell.cpp','Spells/Spell.h','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($DarkmoonFairTargets -or $DarkmoonFairTargetsBaseline){
 $probeSource="$PSScriptRoot/DarkmoonFairTargetsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDarkmoonFairTargets.inc",$query+' " WHERE ID IN (29509,29511) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($DarkmoonFairTargets){
  foreach($file in @('Entities/Player/Player.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($DarkmoonCrafting -or $DarkmoonCraftingBaseline){
 $probeSource="$PSScriptRoot/DarkmoonCraftingNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDarkmoonCrafting.inc",$query+' " WHERE ID IN (29506,29510,29515,29516,29517) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($DarkmoonCrafting){
  foreach($file in @('Entities/GameObject/GameObject.cpp','Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($LovelyCharmGifts -or $LovelyCharmGiftsBaseline){
 $probeSource = "$PSScriptRoot/LovelyCharmGiftsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeLovelyCharmGifts.inc",$query+' " WHERE ID IN (24597,24609,24610,24611,24612,24613,24614,24615) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($LovelyCharmGifts -and (Get-Item "$repo/src/server/game/Entities/Player/Player.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the gift cleanup and season checks'}
}
if($ThelgenSeismograph -or $ThelgenSeismographBaseline){
 $probeSource = "$PSScriptRoot/ThelgenSeismographNative.cpp"
 [IO.File]::WriteAllText("$out/NativeThelgenSeismograph.inc",$query+' " WHERE ID IN (25726,25734) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($ThelgenSeismograph){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Entities/Player/Player.cpp','Globals/QuestData.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($GutsAndGore -or $GutsAndGoreBaseline){
 $probeSource = "$PSScriptRoot/GutsAndGoreNative.cpp"
 [IO.File]::WriteAllText("$out/NativeGutsAndGore.inc",$query+' " WHERE ID=26995"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
}
if($SamophlangeManual -or $SamophlangeManualBaseline){
 $probeSource = "$PSScriptRoot/SamophlangeManualNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSamophlangeManual.inc",$query+' " WHERE ID IN (3924,14004,14006) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($SamophlangeManual){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/Player/Player.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($BloodcupBraid -or $BloodcupBraidBaseline){
 $probeSource = "$PSScriptRoot/BloodcupBraidNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBloodcupBraid.inc",$query+' " WHERE ID IN (13873,13875) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($BloodcupBraid){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Entities/Player/Player.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($PrincessStillpine -or $PrincessStillpineBaseline){
 $probeSource = "$PSScriptRoot/PrincessStillpineNative.cpp"
 [IO.File]::WriteAllText("$out/NativePrincessStillpine.inc",$query+' " WHERE ID IN (9538,9667) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($PrincessStillpine){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Handlers/SpellHandler.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
  if((Get-Item "$repo/src/server/scripts/Kalimdor/zone_bloodmyst_isle.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){
   throw 'Actual scripts library predates the Bloodmyst princess scripts'
  }
 }
}
if($AkidaCages -or $AkidaCagesBaseline){
 $probeSource = "$PSScriptRoot/AkidaCagesNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAkidaCages.inc",$query+' " WHERE ID=9544"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($AkidaCages){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Handlers/SpellHandler.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
  if((Get-Item "$repo/src/server/scripts/Kalimdor/zone_azuremyst_isle.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){
   throw 'Actual scripts library predates the Bristlelimb cage scripts'
  }
 }
}
if($RavagerCage -or $RavagerCageBaseline){
 $probeSource = "$PSScriptRoot/RavagerCageNative.cpp"
 [IO.File]::WriteAllText("$out/NativeRavagerCage.inc",$query+' " WHERE ID=9582"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($RavagerCage){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Handlers/SpellHandler.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
  if((Get-Item "$repo/src/server/scripts/Kalimdor/zone_azuremyst_isle.cpp").LastWriteTimeUtc -gt (Get-Item $scriptsLibrary).LastWriteTimeUtc){
   throw 'Actual scripts library predates the Azuremyst cage scripts'
  }
 }
}
if($AmaniCatacombs -or $AmaniCatacombsBaseline){
 $probeSource = "$PSScriptRoot/AmaniCatacombsNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAmaniCatacombs.inc",$query+' " WHERE ID=9193"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($AmaniCatacombs){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Entities/Player/Player.cpp','Handlers/MiscHandler.cpp','Handlers/SpellHandler.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($StagnantOasis -or $StagnantOasisBaseline){
 $probeSource = "$PSScriptRoot/StagnantOasisNative.cpp"
 [IO.File]::WriteAllText("$out/NativeStagnantOasis.inc",$query+' " WHERE ID=877"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($StagnantOasis){
  foreach($file in @('Entities/GameObject/QuestItemObjectUse.h','Entities/GameObject/GameObject.cpp','Entities/GameObject/GameObject.h','Handlers/SpellHandler.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($Dozercism -or $DozercismBaseline){
 $probeSource = "$PSScriptRoot/DozercismNative.cpp"
 [IO.File]::WriteAllText("$out/NativeDozercism.inc",$query+' " WHERE ID IN (14209,14423) ORDER BY ID"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($Dozercism){
  foreach($file in @('AI/SmartScripts/Dozercism.h','AI/SmartScripts/SmartAI.cpp','AI/SmartScripts/SmartScript.cpp','Entities/Creature/Creature.cpp','Entities/Creature/TemporarySummon.cpp','Entities/Player/KillRewarder.cpp','Entities/Player/Player.cpp','Maps/Map.cpp','Scripting/MapScripts.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($SfgMinefield -or $SfgMinefieldBaseline){
 $probeSource = "$PSScriptRoot/SfgMinefieldNative.cpp"
 [IO.File]::WriteAllText("$out/NativeSfgMinefield.inc",$query+' " WHERE ID=14472"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($SfgMinefield){
  foreach($file in @('Entities/Player/Player.cpp','Entities/Player/Player.h','Entities/Player/KillRewarder.cpp','Entities/Player/KillRewarder.h','Entities/Unit/Unit.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($Absorbent -or $AbsorbentBaseline){
 $probeSource = "$PSScriptRoot/AbsorbentNative.cpp"
 [IO.File]::WriteAllText("$out/NativeAbsorbent.inc",$query+' " WHERE ID=14323"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($Absorbent){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($VileFinLeash -or $VileFinLeashBaseline){
 $probeSource = "$PSScriptRoot/VileFinLeashNative.cpp"
 [IO.File]::WriteAllText("$out/NativeVileFinLeash.inc",$query+' " WHERE ID=24974"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($VileFinLeash){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Maps/Map.cpp','Spells/Spell.cpp','Entities/Creature/TemporarySummon.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($BalboaBasalt -or $BalboaBasaltBaseline){
 $probeSource = "$PSScriptRoot/BalboaBasaltNative.cpp"
 [IO.File]::WriteAllText("$out/NativeBalboaBasalt.inc",$query+' " WHERE ID=14250"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($BalboaBasalt){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Maps/Map.cpp','Spells/Spell.cpp','Entities/Object/Object.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($TongaGuide -or $TongaGuideBaseline){
 $probeSource = "$PSScriptRoot/TongaGuideNative.cpp"
 [IO.File]::WriteAllText("$out/NativeTongaGuide.inc",$query+' " WHERE ID=13988"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($TongaGuide){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Maps/Map.cpp','Spells/Spell.cpp','Spells/SpellEffects.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($HogtiedRazormane -or $HogtiedRazormaneBaseline){
 $probeSource = "$PSScriptRoot/HogtiedRazormaneNative.cpp"
 [IO.File]::WriteAllText("$out/NativeHogtiedRazormane.inc",$query+' " WHERE ID=13961"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($HogtiedRazormane){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Maps/Map.cpp','Entities/Creature/TemporarySummon.cpp','Spells/Spell.cpp','Spells/Spell.h')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($MonkeyBusiness -or $MonkeyBusinessBaseline -or $MonkeyBusinessFlightBaseline){
 $probeSource = "$PSScriptRoot/MonkeyBusinessNative.cpp"
 [IO.File]::WriteAllText("$out/NativeMonkeyBusiness.inc",$query+' " WHERE ID=14019"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($MonkeyBusiness){
  foreach($file in @('AI/SmartScripts/SmartScript.cpp','Spells/Spell.cpp')){
   if((Get-Item "$repo/src/server/game/$file").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw "Actual game library predates $file"}
  }
 }
}
if($StillpinePrimer -or $StillpinePrimerBaseline){
 $probeSource = "$PSScriptRoot/StillpinePrimerNative.cpp"
 [IO.File]::WriteAllText("$out/NativeStillpinePrimer.inc",$query+' " WHERE ID IN(9538,9539)"')
 [IO.File]::WriteAllText("$out/NativeQuestSupplyChests.inc",$query+' " WHERE ID IN (13909,28325,29360,29418)"')
 if($StillpinePrimer -and (Get-Item "$repo/src/server/game/Spells/SpellEffects.cpp").LastWriteTimeUtc -gt (Get-Item $game).LastWriteTimeUtc){throw 'Actual game library predates the native study event fix'}
}
$extra=@('src/server/scripts/Legion','src/common/Collision/Management','src/common/Collision','dep/g3dlite/include','dep/recastnavigation/Detour/Include')|ForEach-Object {Join-Path $repo $_}
if($DraenorWarPlanning){$extra+=Join-Path $repo 'src/server/scripts/OutdoorPvP/Ashran'}
$compilerSetup = ''
if (!(Get-Command cl.exe -ErrorAction SilentlyContinue) -or !$env:INCLUDE -or !$env:LIB) {
 $vs = & "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
 $compilerSetup = "call `"$vs/VC/Auxiliary/Build/vcvars64.bat`" >nul`n"
}
$language=switch($group.ClCompile.LanguageStandard){'stdcpp14'{'/std:c++14'}'stdcpp17'{'/std:c++17'}'stdcpp20'{'/std:c++20'}'stdcpplatest'{'/std:c++latest'}default{throw 'Unsupported native language'}}
if($group.ClCompile.RuntimeLibrary -ne 'MultiThreadedDLL'){throw 'Expected actual Release /MD ABI'}
$compilerArgs=@('/nologo','/EHsc',$language,'/MD','/DNDEBUG','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/D_WIN32_WINNT=0x0601','/DBOOST_ALL_NO_LIB')
if($Baseline){$compilerArgs+='/DQUEST_OBJECT_LOOT_BASELINE'}
if($SeasoningBaseline){$compilerArgs+='/DSEASONING_UNGUARDED_BASELINE'}
if($AquantionBaseline){$compilerArgs+='/DAQUANTION_UNGUARDED_BASELINE'}
if($AnowynBaseline){$compilerArgs+='/DANOWYN_UNGUARDED_BASELINE'}
if($AlliedCityBaseline){$compilerArgs+='/DALLIED_CITY_BASELINE'}
if($DuskwitherBaseline){$compilerArgs+='/DDUSKWITHER_BASELINE'}
if($RedSnapperBaseline){$compilerArgs+='/DRED_SNAPPER_BASELINE'}
if($SkitteringSpiderlingBaseline){$compilerArgs+='/DSKITTERING_SPIDERLING_BASELINE'}
if($RecruitmentBaseline){$compilerArgs+='/DRECRUITMENT_BASELINE'}
if($RitualMaterialsBaseline){$compilerArgs+='/DRITUAL_MATERIALS_BASELINE'}
if($SwiftDisciplineBaseline){$compilerArgs+='/DSWIFT_DISCIPLINE_BASELINE'}
if($ExtinguishingHopeBaseline){$compilerArgs+='/DEXTINGUISHING_HOPE_BASELINE'}
if($MulgoreCagesBaseline){$compilerArgs+='/DMULGORE_CAGES_BASELINE'}
if($AshenvaleFelWoodBaseline){$compilerArgs+='/DASHENVALE_FEL_WOOD_BASELINE'}
if($ElwynnQuestsBaseline){$compilerArgs+='/DELWYNN_QUESTS_BASELINE'}
if($SupplyChestsBaseline){$compilerArgs+='/DSUPPLY_CHESTS_BASELINE'}
if($StillpinePrimerBaseline){$compilerArgs+='/DSTILLPINE_PRIMER_BASELINE'}
if($MonkeyBusinessBaseline){$compilerArgs+='/DMONKEY_BUSINESS_BASELINE'}
if($MonkeyBusinessFlightBaseline){$compilerArgs+='/DMONKEY_BUSINESS_FLIGHT_BASELINE'}
if($HogtiedRazormaneBaseline){$compilerArgs+='/DHOGTIED_RAZORMANE_BASELINE'}
if($TongaGuideBaseline){$compilerArgs+='/DTONGA_GUIDE_BASELINE'}
if($AirfieldFirefightingBaseline){$compilerArgs+='/DAIRFIELD_FIREFIGHTING_BASELINE'}
if($FelfireSeedlingsBaseline){$compilerArgs+='/DFELFIRE_SEEDLINGS_BASELINE'}
if($BattleboarTroughsBaseline){$compilerArgs+='/DBATTLEBOAR_TROUGHS_BASELINE'}
if($RavagerCageBaseline){$compilerArgs+='/DRAVAGER_CAGE_BASELINE'}
if($AkidaCagesBaseline){$compilerArgs+='/DAKIDA_CAGES_BASELINE'}
if($PrincessStillpineBaseline){$compilerArgs+='/DPRINCESS_STILLPINE_BASELINE'}
if($BloodcupBraidBaseline){$compilerArgs+='/DBLOODCUP_BRAID_BASELINE'}
if($SamophlangeManualBaseline){$compilerArgs+='/DSAMOPHLANGE_MANUAL_BASELINE'}
if($GutsAndGoreBaseline){$compilerArgs+='/DGUTS_AND_GORE_BASELINE'}
if($IncendiciteOreBaseline){$compilerArgs+='/DINCENDICITE_ORE_BASELINE'}
if($KneeDeepBaseline){$compilerArgs+='/DKNEE_DEEP_BASELINE'}
if($PerfumedGuardAnalysisBaseline){$compilerArgs+='/DPERFUMED_GUARD_ANALYSIS_BASELINE'}
if($SwiftclawRideBaseline){$compilerArgs+='/DSWIFTCLAW_RIDE_BASELINE'}
if($KezanHotRodBaseline){$compilerArgs+='/DKEZAN_HOT_ROD_BASELINE'}
if($ForestEttinBaseline){$compilerArgs+='/DFOREST_ETTIN_BASELINE'}
if($HuoOfferingsBaseline){$compilerArgs+='/DHUO_OFFERINGS_BASELINE'}
if($SingingPoolsBaseline){$compilerArgs+='/DSINGING_POOLS_BASELINE'}
if($SingingPoolsWaterBaseline){$compilerArgs+='/DSINGING_POOLS_WATER_BASELINE'}
if($SingingPoolsReedsBaseline){$compilerArgs+='/DSINGING_POOLS_REEDS_BASELINE'}
if($SingingPoolsRockBaseline){$compilerArgs+='/DSINGING_POOLS_ROCK_BASELINE'}
if($SingingPoolsPearlBaseline){$compilerArgs+='/DSINGING_POOLS_PEARL_BASELINE'}
if($SingingPoolsShuAdmissionBaseline){$compilerArgs+='/DSINGING_POOLS_SHU_ADMISSION_BASELINE'}
if($SingingPoolsReflectionBaseline){$compilerArgs+='/DSINGING_POOLS_REFLECTION_BASELINE'}
if($SingingPoolsCoaxBaseline){$compilerArgs+='/DSINGING_POOLS_COAX_BASELINE'}
if($SingingPoolsSpoutBaseline){$compilerArgs+='/DSINGING_POOLS_SPOUT_BASELINE'}
if($SingingPoolsCartBaseline){$compilerArgs+='/DSINGING_POOLS_CART_BASELINE'}
if($SingingPoolsFarmBaseline){$compilerArgs+='/DSINGING_POOLS_FARM_BASELINE'}
if($SingingPoolsMalletBaseline){$compilerArgs+='/DSINGING_POOLS_MALLET_BASELINE'}
if($SingingPoolsGongBaseline){$compilerArgs+='/DSINGING_POOLS_GONG_BASELINE'}
if($SingingPoolsWugouBaseline){$compilerArgs+='/DSINGING_POOLS_WUGOU_BASELINE'}
if($SingingPoolsScrollBaseline){$compilerArgs+='/DSINGING_POOLS_SCROLL_BASELINE'}
if($SingingPoolsBreezeSuppliesBaseline){$compilerArgs+='/DSINGING_POOLS_BREEZE_SUPPLIES_BASELINE'}
if($SingingPoolsFeFengBaseline){$compilerArgs+='/DSINGING_POOLS_FE_FENG_BASELINE'}
if($SingingPoolsRuffianBaseline){$compilerArgs+='/DSINGING_POOLS_RUFFIAN_BASELINE'}
if($SingingPoolsWindEscortBaseline){$compilerArgs+='/DSINGING_POOLS_WIND_ESCORT_BASELINE'}
if($SingingPoolsZhaoBaseline){$compilerArgs+='/DSINGING_POOLS_ZHAO_BASELINE'}
if($PassingWisdomBaseline){$compilerArgs+='/DPASSING_WISDOM_BASELINE'}
if($PassingWisdomOrphanBaseline){$compilerArgs+='/DPASSING_WISDOM_ORPHAN_BASELINE'}
if($WanderingIsleBalloon){$compilerArgs+='/DWANDERING_ISLE_BALLOON'}
if($WanderingIsleBalloonBaseline){$compilerArgs+='/DWANDERING_ISLE_BALLOON_BASELINE'}
if($WanderingIsleMandori){$compilerArgs+='/DWANDERING_ISLE_MANDORI'}
if($WanderingIsleMandoriBaseline){$compilerArgs+='/DWANDERING_ISLE_MANDORI_BASELINE'}
if($WanderingIsleSouthBaseline){$compilerArgs+='/DWANDERING_ISLE_SOUTH_BASELINE'}
if($WanderingIsleMedicalBaseline){$compilerArgs+='/DWANDERING_ISLE_MEDICAL_BASELINE'}
if($WanderingIsleRescue -or $WanderingIsleRescueBaseline){$compilerArgs+='/DWANDERING_ISLE_RESCUE'}
if($WanderingIsleRescueBaseline){$compilerArgs+='/DWANDERING_ISLE_RESCUE_BASELINE'}
if($WanderingIsleThorn -or $WanderingIsleThornBaseline){$compilerArgs+='/DWANDERING_ISLE_THORN'}
if($WanderingIsleThornBaseline){$compilerArgs+='/DWANDERING_ISLE_THORN_BASELINE'}
if($WanderingIsleHealing -or $WanderingIsleHealingBaseline){$compilerArgs+='/DWANDERING_ISLE_HEALING'}
if($WanderingIsleHealingBaseline){$compilerArgs+='/DWANDERING_ISLE_HEALING_BASELINE'}
if($WanderingIsleDeparture){$compilerArgs+='/DWANDERING_ISLE_DEPARTURE'}
if($WanderingIsleDepartureBaseline){$compilerArgs+='/DWANDERING_ISLE_DEPARTURE_BASELINE'}
if($ChallengerFiresBaseline){$compilerArgs+='/DCHALLENGER_FIRES_BASELINE'}
if($IlgalarWardBaseline){$compilerArgs+='/DILGALAR_WARD_BASELINE'}
if($BlackrockPrisonersBaseline){$compilerArgs+='/DBLACKROCK_PRISONERS_BASELINE'}
if($RedridgeSeaforiumBaseline){$compilerArgs+='/DREDRIDGE_SEAFORIUM_BASELINE'}
if($StaggeringEffortBaseline){$compilerArgs+='/DSTAGGERING_EFFORT_BASELINE'}
if($DownWithCrushcogBaseline){$compilerArgs+='/DDOWN_WITH_CRUSHCOG_BASELINE'}
if($PaintItBlackBaseline){$compilerArgs+='/DPAINT_IT_BLACK_BASELINE'}
if($NoTanksBaseline){$compilerArgs+='/DNO_TANKS_BASELINE'}
if($WestfallVisionObserve){$compilerArgs+='/DWESTFALL_VISION_OBSERVE'}
if($WestfallVisionScene){$compilerArgs+='/DWESTFALL_VISION_SCENE'}
if($DeeprunRatObserve){$compilerArgs+='/DDEEPRUN_RAT_OBSERVE'}
if($HighestQuestPOI){$compilerArgs+='/DCHECK_HIGHEST_QUEST_POI'}
if($OslowQuestPOI){$compilerArgs+='/DCHECK_OSLOW_QUEST_POI'}
if($MoonkinQuestPOI){$compilerArgs+='/DCHECK_MOONKIN_QUEST_POI'}
if($CameraQuestPOI){$compilerArgs+='/DCHECK_CAMERA_QUEST_POI'}
if($CrystalClarityPOI){$compilerArgs+='/DCHECK_CRYSTAL_CLARITY_POI'}
if($VisionQuestPOI){$compilerArgs+='/DCHECK_VISION_QUEST_POI'}
if($LegacyQuestPOI){$compilerArgs+='/DCHECK_LEGACY_QUEST_POI'}
if($WestfallStewBaseline){$compilerArgs+='/DWESTFALL_STEW_BASELINE'}
if($PricelessTreasuresBaseline){$compilerArgs+='/DPRICELESS_TREASURES_BASELINE'}
if($ScorpidVenomBaseline){$compilerArgs+='/DSCORPID_VENOM_BASELINE'}
if($VolcanothBaseline){$compilerArgs+='/DVOLCANOTH_BASELINE'}
if($FromTheShadowsBaseline){$compilerArgs+='/DFROM_THE_SHADOWS_BASELINE'}
if($WoodsEndCofferBaseline){$compilerArgs+='/DWOODS_END_COFFER_BASELINE'}
if($KorothBannerBaseline){$compilerArgs+='/DKOROTH_BANNER_BASELINE'}
if($LiberationDayBaseline){$compilerArgs+='/DLIBERATION_DAY_BASELINE'}
if($IronforgeRationsBaseline){$compilerArgs+='/DIRONFORGE_RATIONS_BASELINE'}
if($IronforgeBaitBaseline){$compilerArgs+='/DIRONFORGE_BAIT_BASELINE'}
if($DarkmoonBannerBaseline){$compilerArgs+='/DDARKMOON_BANNER_BASELINE'}
if($DarkmoonFairTargetsBaseline){$compilerArgs+='/DDARKMOON_FAIR_TARGETS_BASELINE'}
if($DarkmoonCraftingBaseline){$compilerArgs+='/DDARKMOON_CRAFTING_BASELINE'}
if($LovelyCharmGiftsBaseline){$compilerArgs+='/DLOVELY_CHARM_GIFTS_BASELINE'}
if($ThelgenSeismographBaseline){$compilerArgs+='/DTHELGEN_SEISMOGRAPH_BASELINE'}
if($AmaniCatacombsBaseline){$compilerArgs+='/DAMANI_CATACOMBS_BASELINE'}
if($StagnantOasisBaseline){$compilerArgs+='/DSTAGNANT_OASIS_BASELINE'}
if($DozercismBaseline){$compilerArgs+='/DDOZERCISM_BASELINE'}
if($SfgMinefieldBaseline){$compilerArgs+='/DSFG_MINEFIELD_BASELINE'}
if($AbsorbentBaseline){$compilerArgs+='/DABSORBENT_BASELINE'}
if($VileFinLeashBaseline){$compilerArgs+='/DVILE_FIN_LEASH_BASELINE'}
if($BalboaBasaltBaseline){$compilerArgs+='/DBALBOA_BASALT_BASELINE'}
if($ForestHeartBaseline){$compilerArgs+='/DFOREST_HEART_BASELINE'}
if($ZuluhedBaseline){
 $original=git -C $repo show '2497b8ba7052306c13ac7c1421b728edff08a89c:src/server/scripts/Outland/zone_shadowmoon_valley.cpp'
 if($LASTEXITCODE -or !$original){throw 'Pinned Zuluhed source could not be read'}
 [IO.File]::WriteAllLines("$out/ZuluhedOriginal.cpp",[string[]]$original)
 $compilerArgs+='/DNATIVE_ZULUHED_BASELINE'
}
if($NetherwingFeedingBaseline){
 $original=git -C $repo show 'a5da5ba71:src/server/scripts/Outland/zone_shadowmoon_valley.cpp'
 if($LASTEXITCODE -or !$original){throw 'Pinned Netherwing feeding source could not be read'}
 [IO.File]::WriteAllLines("$out/OriginalNetherwingFeeding.cpp",[string[]]$original)
 $compilerArgs+='/DNATIVE_NETHERWING_FEEDING_BASELINE'
}
if($HalaaDefenseBaseline){
 $original=git -C $repo show 'c57ba2d1297df0efca55fb1bfc72e5b860358ca3:src/server/scripts/OutdoorPvP/OutdoorPvPNA.cpp'
 if($LASTEXITCODE -or !$original){throw 'Pinned Halaa source could not be read'}
 [IO.File]::WriteAllLines("$out/HalaaOriginal.cpp",[string[]]$original)
 $compilerArgs+='/DNATIVE_HALAA_BASELINE'
 $extra+=("$repo/src/server/scripts/OutdoorPvP")
}
if($DurnholdeDiversionBaseline){
 foreach($sourceFile in 'boss_leutenant_drake','instance_old_hillsbrad','old_hillsbrad'){
  $original=git -C $repo show "1615f5d1d:src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/$sourceFile.cpp"
  if($LASTEXITCODE -or !$original){throw "Pinned Old Hillsbrad source could not be read: $sourceFile"}
  [IO.File]::WriteAllLines("$out/Original_$sourceFile.cpp",[string[]]$original)
 }
 $compilerArgs+='/DNATIVE_OLD_HILLSBRAD_BASELINE'
 $extra+=("$repo/src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep")
}
if($DurnholdeEscapeBaseline){
 foreach($sourceFile in 'old_hillsbrad','instance_old_hillsbrad','boss_captain_skarloc','boss_epoch_hunter'){
  $original=git -C $repo show "b54902cf9:src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/$sourceFile.cpp"
  if($LASTEXITCODE -or !$original){throw "Pinned Thrall escort source could not be read: $sourceFile"}
  [IO.File]::WriteAllLines("$out/Original_$sourceFile.cpp",[string[]]$original)
 }
 $compilerArgs+='/DNATIVE_THRALL_ESCAPE_BASELINE'
 $extra+=("$repo/src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep")
}
if($VioletHoldContainmentBaseline){
 $original=git -C $repo show 'a6fcade87:src/server/scripts/Northrend/VioletHold/violet_hold.cpp'
 if($LASTEXITCODE -or !$original){throw 'Pinned Violet Hold source could not be read'}
 [IO.File]::WriteAllLines("$out/OriginalVioletHold.cpp",[string[]]$original)
 $compilerArgs+='/DNATIVE_VIOLET_HOLD_BASELINE'
 $extra+=("$repo/src/server/scripts/Northrend/VioletHold")
}
if($PitSaronDeliveranceBaseline){
 $original=git -C $repo show 'a5da5ba71:src/server/scripts/Northrend/FrozenHalls/PitOfSaron/boss_scourgelord_tyrannus.cpp'
 if($LASTEXITCODE -or !$original){throw 'Pinned Tyrannus source could not be read'}
 [IO.File]::WriteAllLines("$out/OriginalPitTyrannus.cpp",[string[]]$original)
 $compilerArgs+='/DNATIVE_PIT_SARON_DELIVERANCE_BASELINE'
 $extra+=("$repo/src/server/scripts/Northrend/FrozenHalls/PitOfSaron")
}
$compilerArgs+=($includes+$extra+@('C:/local/boost_1_85_0','C:/wamp64/bin/mysql/mysql5.7.44/include','C:/Program Files/OpenSSL-Win64/include',$out)|ForEach-Object {'/I"'+$_+'"'})
$compilerArgs+='"'+$probeSource+'"'
$compilerArgs+=@('/Fe"'+$out+'/probe.exe"','/Fo"'+$out+'/probe.obj"','/link','/DEBUG','/MAP:"'+$out+'/probe.map"','/PDB:"'+$out+'/probe.pdb"')
$compilerArgs+=($libs|ForEach-Object {'"'+$_+'"'})
[IO.File]::WriteAllText("$out/build.cmd","@echo off`n${compilerSetup}cl "+($compilerArgs -join ' ')+"`nexit /b %errorlevel%`n")
& "$out/build.cmd";if($LASTEXITCODE){throw 'Native quest-object loot build failed'}
$runtime="$repo/build-extractors/bin/Release"
$run="$out/run-$(Get-Date -Format yyyyMMdd-HHmmss)";New-Item -ItemType Directory -Force $run|Out-Null
$config=Get-Content -LiteralPath $(if($FixtureConfig){$FixtureConfig}else{"$runtime/worldserver.conf"}) -Raw
if($LegionHerbClusters){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_14_legion_herb_cluster_rotations.sql").Path.Replace('\','/')
 $config+="`r`nLegionHerbClusters.Migration = `"$migration`""
}
if($BilgefinFjarnskaggl){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_15_bilgefin_fjarnskaggl_cluster.sql").Path.Replace('\','/')
 $inland=(Resolve-Path "$repo/sql/updates/world/2026_12_06_10_fjarnskaggl_cluster_rotation.sql").Path.Replace('\','/')
 $config+="`r`nBilgefinFjarnskaggl.Migration = `"$migration`"`r`nBilgefinFjarnskaggl.InlandMigration = `"$inland`""
}
if($CorruptedRooksguard -or $CorruptedRooksguardOriginal){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_16_23_rooksguard_release.sql").Path.Replace('\','/')
 $config+="`r`nCorruptedRooksguard.Migration = `"$migration`""
 if($CorruptedRooksguardOriginal){$config+="`r`nCorruptedRooksguard.Original = 1"}
 if($CorruptedRooksguardHorde){$config+="`r`nCorruptedRooksguard.Horde = 1"}
}
if($HighmountainSpearfishing){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_16_highmountain_spearfishing.sql").Path.Replace('\','/')
 $config+="`r`nHighmountainSpearfishing.Migration = `"$migration`""
}
if($WispStory){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_17_wisp_in_the_willows.sql").Path.Replace('\','/')
 $config+="`r`nWispStory.Migration = `"$migration`""
}
if($TaladorObservicopter){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_18_talador_observicopters.sql").Path.Replace('\','/')
 $config+="`r`nTaladorObservicopter.Migration = `"$migration`""
}
if($FrostfireOutriders){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_19_frostfire_outriders.sql").Path.Replace('\','/')
 $config+="`r`nFrostfireOutriders.Migration = `"$migration`""
}
if($WalkingInShadows){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_20_walking_in_shadows.sql").Path.Replace('\','/')
 $config+="`r`nWalkingInShadows.Migration = `"$migration`""
}
if($GriftahLamp){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_21_griftah_lamp_intro.sql").Path.Replace('\','/')
 $config+="`r`nGriftahLamp.Migration = `"$migration`""
}
if($DarkMemento){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_22_dark_memento.sql").Path.Replace('\','/')
 $config+="`r`nDarkMemento.Migration = `"$migration`""
}
if($AlabasLamp -or $AlabasLampOriginal -or $AlabasUpgrades -or $AlabasUpgradesOriginal){
 $griftah=(Resolve-Path "$repo/sql/updates/world/2026_12_08_21_griftah_lamp_intro.sql").Path.Replace('\','/')
 $config+="`r`nAlabasLamp.Griftah = `"$griftah`""
}
if($AlabasLamp -or $AlabasUpgrades -or $AlabasUpgradesOriginal){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_23_alabas_lamp_introduction.sql").Path.Replace('\','/')
 $config+="`r`nAlabasLamp.Migration = `"$migration`""
}
if($AlabasUpgrades -or $AlabasUpgradesOriginal){$config+="`r`nAlabasLamp.TestUpgrades = 1"}
if($AlabasUpgrades){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_24_alabas_lamp_upgrades.sql").Path.Replace('\','/')
 $config+="`r`nAlabasLamp.Upgrades = `"$migration`""
}
if($GriftahExchanges){
 $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_25_griftah_coin_exchanges.sql").Path.Replace('\','/')
 $config+="`r`nGriftahExchanges.Migration = `"$migration`""
}
if($FelwortMastery){
 if($FelwortMode -eq 'OriginalData'){$config+="`r`nFelwortMastery.OriginalData = 1"}
 else{
  $migration=(Resolve-Path "$repo/sql/updates/world/2026_12_08_13_cenarius_felwort_mastery.sql").Path.Replace('\','/')
  $config+="`r`nFelwortMastery.Migration = `"$migration`""
  if($FelwortMode -eq 'OldLink'){$config+="`r`nFelwortMastery.OldLink = 1"}
 }
}
if($StarfallEyeBaseline){$config+="`r`nNativeStarfallEye.Baseline = 1"}
if($ShroudingStonesBaseline){$config+="`r`nNativeStarfallEye.StonesBaseline = 1"}
if($OminousPortents){$config+="`r`nNativeStarfallEye.Portents = 1"}
if($OminousPortentsBaseline){$config+="`r`nNativeStarfallEye.PortentsBaseline = 1"}
if($GulvarSoulShardsBaseline){$config+="`r`nNativeGulvarSoulShards.Baseline = 1"}
if($GulvarForgeBaseline){$config+="`r`nNativeGulvarSoulShards.ForgeBaseline = 1"}
if($GulvarShadow){$config+="`r`nNativeGulvarSoulShards.Shadow = 1"}
if($GulvarShadowBaseline){$config+="`r`nNativeGulvarSoulShards.ShadowBaseline = 1"}
if($GulvarShadowPet){$config+="`r`nNativeGulvarSoulShards.ShadowPet = 1"}
if($MautiRevengeBaseline){$config+="`r`nNativeMautiRevenge.Baseline = 1"}
if($MautiRevengeHorde){$config+="`r`nNativeMautiRevenge.Horde = 1"}
if($MautiLair){$config+="`r`nNativeMautiRevenge.Lair = 1"}
if($MautiLairBaseline){$config+="`r`nNativeMautiRevenge.LairBaseline = 1"}
if($CloudSerpentRings){$config+="`r`nNativeCloudSerpentRings.Color = $CloudSerpentRingsColor"}
if($CloudSerpentRingsBaseline){$config+="`r`nNativeCloudSerpentRings.Baseline = 1"}
if($CloudSerpentSpeed){$config+="`r`nNativeCloudSerpentRings.SpeedTraining = 1"}
if($CloudSerpentCheckpoints){$config+="`r`nNativeCloudSerpentRings.CheckpointTraining = 1"}
if($CloudSerpentRace){$config+="`r`nNativeCloudSerpentRings.SkyRace = 1"}
if($ArboretumTrainerDuels){$config+="`r`nNativeArboretumTrainerDuels.Index = $ArboretumTrainerIndex"}
if($ArboretumTrainerDuels -and $CloudSerpentRingsBaseline){$config+="`r`nNativeArboretumTrainerDuels.Baseline = 1"}
if($ArboretumDailyPool){
 $poolData=(Resolve-Path -LiteralPath $ArboretumDailyPoolFixturePath).Path.Replace('\','/')
 $config+="`r`nNativeArboretumDailyPool.Index = $ArboretumDailyPoolIndex`r`nNativeArboretumDailyPool.CharacterFixturePath = `"$poolData`""
}
if($ArboretumDailyPoolBaseline){$config+="`r`nNativeArboretumDailyPool.Baseline = 1"}
if($ArboretumDailyPoolStale){$config+="`r`nNativeArboretumDailyPool.Stale = 1"}
if($VashjirTempleInfiltration -or $VashjirTempleInfiltrationBaseline){$config+="`r`nNativeVashjirScouting.Temple = 1"}
if($VashjirTempleInfiltrationBaseline){$config+="`r`nNativeVashjirScouting.Baseline = 1"}
if($VashjirFirstVisionHorde){$config+="`r`nNativeVashjirFirstVision.Horde = 1"}
if($VashjirSecondVisionHorde){$config+="`r`nNativeVashjirSecondVision.Horde = 1"}
if($VashjirThirdVisionHorde){$config+="`r`nNativeVashjirThirdVision.Horde = 1"}
if($VashjirThirdVisionAlliedDefense){$config+="`r`nNativeVashjirThirdVision.AlliedDefense = 1"}
if($NefersetPrisonHorde){$config+="`r`nNativeNefersetPrison.Horde = 1"}
if($WibsonMainframeHorde){$config+="`r`nNativeWibsonMainframe.Horde = 1"}
if($UldumFusionCoreHorde){$config+="`r`nNativeUldumFusionCore.Horde = 1"}
if($TwilightCitadelEscortHorde){$config+="`r`nNativeTwilightCitadelEscort.Horde = 1"}
if($QuestionTheSlavesHorde){$config+="`r`nNativeQuestionTheSlaves.Horde = 1"}
if($ElementiumDepthsGoldmineHorde){$config+="`r`nNativeElementiumDepthsGoldmine.Horde = 1"}
if($ElementiumDepthsFirePortalHorde){$config+="`r`nNativeElementiumDepthsFirePortal.Horde = 1"}
if($ElementiumDepthsFirePortalPet){$config+="`r`nNativeElementiumDepthsFirePortal.Pet = 1"}
if($UldumAfterTheFallHorde){$config+="`r`nNativeUldumAfterTheFall.Horde = 1"}
if($VashjirGunpowderHorde){$config+="`r`nNativeVashjirGunpowder.Horde = 1"}
if($FrostfireAgurakSpearsScout){$config+="`r`nNativeFrostfireAgurakSpears.Scout = 1"}
if($UlduarValanyrNoShards){$config+="`r`nNativeUlduarValanyr.SkipThrow = 1"}
if($EyeHeartOfMagic25){$config+="`r`nNativeEyeHeartOfMagic.Heroic = 1"}
if($CloudSerpentCeremony){$config+="`r`nNativeCloudSerpentCeremony.Color = $CloudSerpentRingsColor"}
if($CloudSerpentCeremony -and $CloudSerpentRingsBaseline){$config+="`r`nNativeCloudSerpentCeremony.Baseline = 1"}
if($CloudSerpentPen){$config+="`r`nNativeCloudSerpentEgg.Pen = 1`r`nNativeCloudSerpentEgg.GrowthScene = 1"}
if($StonetalonTapBaseline){$config+="`r`nNativeStonetalonItemTargets.TapBaseline = 1"}
if($OriginalSharedPlantLoot){$config+="`r`nNativeSharedQuestChest.OriginalPlantLoot = 1"}
if($MuddlecapBaseline){$config+="`r`nNativeSharedQuestChest.MuddlecapBaseline = 1"}
if($TasteForEggs -or $TasteForEggsBaseline){$config+="`r`nNativeSharedQuestChest.TasteForEggs = 1"}
if($TasteForEggsBaseline){$config+="`r`nNativeSharedQuestChest.TasteForEggsBaseline = 1"}
if($PandariaGathering -or $PandariaGatheringBaseline){$config+="`r`nNativeSharedQuestChest.PandariaGathering = 1"}
if($PandariaGatheringBaseline){$config+="`r`nNativeSharedQuestChest.PandariaGatheringBaseline = 1"}
if($KotaBlend -or $KotaBlendBaseline -or $KotaFairTrade -or $KotaFairTradeBaseline){$config+="`r`nNativeSharedQuestChest.KotaBlend = 1"}
if($KotaBlendBaseline){$config+="`r`nNativeSharedQuestChest.KotaBlendBaseline = 1"}
if($KotaFairTradeBaseline){$config+="`r`nNativeSharedQuestChest.KotaFairTrade = 1"}
if($KotaFairTrade){$config+="`r`nNativeSharedQuestChest.KotaFairTrade = 2"}
if($DeathforgePacksBaseline){$config+="`r`nNativeDeathforgePacks.Original = 1"}
if($NetherstormTransformsBaseline){$config+="`r`nNativeNetherstormTransforms.Original = 1"}
if($ManaforgeConsoles -or $ManaforgeConsolesBaseline){$config+="`r`nNativeManaforges.Test = 1"}
if($ManaforgeConsolesBaseline){$config+="`r`nNativeManaforges.Original = 1"}
if($NetherResidueBaseline){$config+="`r`nNativeNetherResidue.Original = 1"}
if($RexxarsWhistleBaseline){$config+="`r`nNativeRexxarsWhistle.Original = 1"}
if($ShatteredSunOffersBaseline){$config+="`r`nNativeShatteredSunOffers.Original = 1"}
if($RazaaniOrbsBaseline){$config+="`r`nNativeRazaaniOrbs.Original = 1"}
if($DunArgolWarGolemBaseline){$config+="`r`nNativeDunArgolWarGolem.Original = 1"}
if($ArgentChampionOffersBaseline){$config+="`r`nNativeArgentChampionOffers.Original = 1"}
if($ArgentChillmaw -or $ArgentChillmawBaseline){$config+="`r`nNativeArgentChillmaw.Test = 1"}
if($ArgentChillmawBaseline){$config+="`r`nNativeArgentChillmaw.Original = 1"}
if($DurnholdeDiversionBaseline){$config+="`r`nNativeDurnholdeDiversion.Original = 1"}
if($DurnholdeEscape -or $DurnholdeEscapeBaseline){$config+="`r`nNativeDurnholdeDiversion.Escort = 1"}
if($DurnholdeEscapeBaseline){$config+="`r`nNativeDurnholdeDiversion.OriginalEscort = 1"}
if($VioletHoldContainmentBaseline){$config+="`r`nNativeVioletHoldContainment.Original = 1"}
if($PitSaronDeliveranceBaseline){$config+="`r`nNativePitSaronDeliverance.Original = 1"}
if($ShatteredMercyBaseline){$config+="`r`nNativeShatteredMercy.Baseline = 1"}
if($IcecrownBanshee){$config+="`r`nNativeIcecrownBanshee.Repaired = 1"}
if($IcecrownBansheeBaseline){$config+="`r`nNativeIcecrownBanshee.Original = 1"}
if($IcecrownBattlescarBaseline){$config+="`r`nNativeIcecrownBattlescar.Original = 1"}
if($StormPeaksDrakkensrydBaseline){$config+="`r`nNativeStormPeaksDrakkensryd.Original = 1"}
if($StormPeaksHodirHelm){$config+="`r`nNativeStormPeaksHodir.Helm = 1"}
if($StormPeaksHodirMaterials -or $StormPeaksHodirMaterialsBaseline){$config+="`r`nNativeStormPeaksHodir.Materials = 1"}
if($StormPeaksHodirMaterialsBaseline){$config+="`r`nNativeStormPeaksHodir.MaterialsBaseline = 1"}
if($IcecrownOpportunity -or $IcecrownOpportunityBaseline){$config+="`r`nNativeIcecrownOpportunity.Test = 1"}
if($IcecrownOpportunityBaseline){$config+="`r`nNativeIcecrownOpportunity.Baseline = 1"}
if($FjornsAnvil -or $FjornsAnvilBaseline){$config+="`r`nNativeFjornsAnvil.Test = 1"}
if($FjornsAnvilBaseline){$config+="`r`nNativeFjornsAnvil.Baseline = 1"}
if($Krolmir){$config+="`r`nNativeKrolmir.Enabled = 1"}
if($KrolmirBaseline){$config+="`r`nNativeKrolmir.Baseline = 1"}
if($TerraceOfTheMakers){$config+="`r`nNativeKrolmir.Terrace = 1"}
if($BrothersBronzebeard){$config+="`r`nNativeBrothersBronzebeard.Enabled = 1"}
if($BrothersBronzebeardBaseline){$config+="`r`nNativeBrothersBronzebeard.Baseline = 1"}
if($FrenzyheartDailies){$config+="`r`nNativeFrenzyheartDailies.Enabled = 1"}
if($SarthisRitual){$config+="`r`nNativeSarthisRitual.Enabled = 1"}
if($Rethhedron){$config+="`r`nNativeRethhedron.Enabled = 1"}
if($EmeraldAcornsBaseline){$config+="`r`nNativeEmeraldAcorn.Baseline = 1"}
if($EmeraldAcornsPortalBaseline){$config+="`r`nNativeEmeraldAcorn.PortalBaseline = 1"}
if($KingOfTheMountain -or $KingOfTheMountainBaseline){$config+="`r`nNativeKingOfMountain.Test = 1"}
if($KingOfTheMountainBaseline){$config+="`r`nNativeKingOfMountain.Original = 1"}
if($LegionObelisksBaseline){$config+="`r`nNativeLegionObelisks.Original = 1"}
if($DragonblightThelzanBaseline){$config+="`r`nNativeDragonblightThelzan.Original = 1"}
if($IcecrownBloodbaneBaseline){$config+="`r`nNativeIcecrownBloodbane.Original = 1"}
if($IcecrownRidersBaseline){$config+="`r`nNativeIcecrownRiders.Original = 1"}
if($DarkmenderTinctureBaseline){$config+="`r`nNativeDarkmenderTincture.Original = 1"}
if($Scalps){$config+="`r`nNativeScalps.Test = 1"}
if($ShadowVaultFlagsBaseline){$config+="`r`nNativeShadowVaultFlags.Original = 1"}
if($QuetzlunRitualBaseline){$config+="`r`nNativeQuetzlunRitual.Original = 1"}
if($HellHathFuryBaseline){$config+="`r`nNativeHellHathFury.Original = 1"}
if($HellHathFury){
 $config=$config -replace '(?m)^Appender\.Console=.*$','Appender.Console=1,2,0'
 $config+="`r`nLogger.scripts.ai=2,Console"
}
if($FrostfinBaitBaseline){$config+="`r`nNativeFrostfinBait.Original = 1"}
if($OurLastHope){$config+="`r`nNativeOurLastHope.Presentation = 1"}
if($BramblestaffBaseline){$config+="`r`nNativeBramblestaff.Baseline = 1"}
if($FirestarterBaseline){$config+="`r`nNativeFirestarter.Baseline = 1"}
if($SlitherbladeBaseline){$config+="`r`nNativeSlitherblade.Baseline = 1"}
if($DesolaceVortexBaseline){$config+="`r`nNativeDesolaceVortex.Baseline = 1"}
if($StratholmeWeaponPlansBaseline){$config+="`r`nNativeStratholmeWeaponPlans.Baseline = 1"}
if($RetiredQuestPrerequisitesBaseline){$config+="`r`nNativeRetiredQuestPrerequisites.Baseline = 1"}
if($LevelFiftyOpenRoutesBaseline){$config+="`r`nNativeLevelFiftyOpenRoutes.OriginalPrerequisites = 1"}
if($FeralfenMessengerBaseline){$config+="`r`nNativeFeralfenMessenger.Original = 1"}
if($HellfireTransformQuestsBaseline){$config+="`r`nNativeHellfireTransformQuests.Original = 1"}
if($BoreanResearchQuestsBaseline){$config+="`r`nNativeBoreanResearchQuests.Original = 1"}
if($ZethGorCatalog){$config+="`r`nNativeLevelSixtyRoutes.ZethGorCatalog = 1"}
if($DetaCullerBaseline){$config+="`r`nNativeLevelSixtyRoutes.CullerBaseline = 1"}
if($ZethGorBurn -or $ZethGorBurnBaseline){$config+="`r`nNativeLevelSixtyRoutes.ZethGorBurn = 1"}
if($TakenInTheNight){$config+="`r`nNativeLevelSixtyRoutes.Taken = 1"}
if($BloodForBlood){$config+="`r`nNativeLevelSixtyRoutes.Blood = 1"}
if($NetherwingFeeding -or $NetherwingFeedingBaseline){$config+="`r`nNativeLevelSixtyRoutes.Feeding = 1"}
if($NetherwingFeedingBaseline){$config+="`r`nNativeLevelSixtyRoutes.FeedingBaseline = 1"}
if($DragonmawMutton){$config+="`r`nNativeLevelSixtyRoutes.Mutton = 1"}
if($TitaniumPowder){$config+="`r`nNativeLevelSixtyRoutes.Powder = 1"}
if($Zuluhed -or $ZuluhedBaseline){$config+="`r`nNativeLevelSixtyRoutes.Zuluhed = 1"}
if($ZuluhedBaseline){$config+="`r`nNativeLevelSixtyRoutes.ZuluhedOriginal = 1"}
if($HalaaDefenseBaseline){$config+="`r`nNativeHalaaDefense.Original = 1"}
if($ZethGorBurnBaseline){$config+="`r`nNativeLevelSixtyRoutes.ZethGorBaseline = 1"}
if($UnGoroBadlandsCollectionsBaseline){$config+="`r`nNativeUnGoroBadlandsCollections.Baseline = 1"}
if($TarasTarScraperBaseline){$config+="`r`nNativeTarasTarScraper.Baseline = 1"}
if($TributeCollectionQuestsBaseline){$config+="`r`nNativeTributeCollectionQuests.Baseline = 1"}
if($RazorfenLoomingThreatBaseline){$config+="`r`nNativeRazorfenLoomingThreat.Baseline = 1"}
if($SearingGorgeTowersBaseline){$config+="`r`nNativeSearingGorgeTowers.Baseline = 1"}
if($BurningSteppesWorgsBaseline){$config+="`r`nNativeBurningSteppesWorgs.Baseline = 1"}
if($SearingGorgeFlasksBaseline){$config+="`r`nNativeSearingGorgeFlasks.Baseline = 1"}
if($WinterspringEarthTotemsBaseline){$config+="`r`nNativeWinterspringEarthTotems.Baseline = 1"}
if($BlackrockFireguardsBaseline){$config+="`r`nNativeBlackrockFireguards.Baseline = 1"}
if($ShadowHoldBraziersBaseline){$config+="`r`nNativeShadowHoldBraziers.Baseline = 1"}
if($TwilightCreedBaseline){$config+="`r`nNativeTwilightCreed.Baseline = 1"}
if($BadlandsTheldurinBaseline){$config+="`r`nNativeBadlandsTheldurin.Baseline = 1"}
if($BadlandsLucien -or $BadlandsLucienBaseline){$config+="`r`nNativeBadlandsLucien.Enabled = 1"}
if($BadlandsLucienBaseline){$config+="`r`nNativeBadlandsLucien.Baseline = 1"}
if($BadlandsMartek -or $BadlandsMartekBaseline){$config+="`r`nNativeBadlandsMartek.Enabled = 1"}
if($BadlandsMartekBaseline){$config+="`r`nNativeBadlandsMartek.Baseline = 1"}
if($BadlandsCompanionsBaseline){$config+="`r`nNativeBadlandsCompanions.Baseline = 1"}
if($BadlandsRheaBaseline){$config+="`r`nNativeBadlandsRhea.Baseline = 1"}
if($DarkIronRationsBaseline){$config+="`r`nNativeDarkIronRations.Baseline = 1"}
if($BlackrockWeaponsBaseline){$config+="`r`nNativeBlackrockWeapons.Baseline = 1"}
$config=[regex]::Replace($config,'(?m)^LogsDir\s*=.*$',('LogsDir = "'+$run.Replace('\','/')+'"'))
if($GilneasBattleOpening){$config+="`r`nNativeGilneasRapier.Opening = 1"}
if($GilneasHunt){$config+="`r`nNativeGilneasRapier.Hunt = 1"}
if($GilneasBat){$config+="`r`nNativeGilneasRapier.Bat = 1"}
if($KeelHarborObserve){$config+="`r`nNativeKeelHarbor.Observe = 1"}
if($EndgameGunshipObserve){$config+="`r`nNativeEndgameGunship.Observe = 1"}
if($DreadlordsPrizePortalBaseline){$config+="`r`nNativeDreadlordsPrize.ExpectOldAction = 1"}
if($SunGateBaseline){$config+="`r`nNativeSunGate.ExpectBroken = 1"}
if($AzsharaDetonatorBaseline){$config+="`r`nNativeAzsharaDetonator.ExpectBroken = 1"}
if($StormheimBasiliskBoundary){$config+="`r`nLegionMining.StormheimCoast = 1"}
if($RegionalLeystoneBasilisks){$config+="`r`nLegionMining.RegionalBasilisks = 1"}
if($LeywormsWorldQuest){$config+="`r`nLegionMining.Leyworms = 1"}
if($LeystoneRumblers){$config+="`r`nLegionMining.Rumblers = 1"}
if($RumblerCrystalShards){$config+="`r`nLegionMining.Shards = 1"}
if($LegionWorkOrderObjectives){$config+="`r`nLegionProfessionWorkOrders.Objectives = 1"}
if($BrightLeystoneDeposits){$config+="`r`nLegionMining.BrightDeposits = 1"}
if($HighmountainLeystoneOutcrops){$config+="`r`nLegionMining.Outcrops = 1"}
if($CrudeLeystoneSeams){$config+="`r`nLegionMining.CrudeSeams = 1"}
if($WarmLeystoneDeposits){$config+="`r`nLegionMining.DepositQuest = 41205"}
if($FieryLeystoneDeposits){$config+="`r`nLegionMining.DepositQuest = 41432"}
if($MassiveLeystoneDeposits){$config+="`r`nLegionMining.DepositQuest = 41433"}
if($AzsunaLeystoneDeposits){$config+="`r`nLegionMining.AzsunaDeposits = 1"}
if($ValsharahLeystoneDeposits){$config+="`r`nLegionMining.ValsharahDeposits = 1"}
if($StormheimLeystoneDeposits){$config+="`r`nLegionMining.StormheimDeposits = 1"}
if($RegionalLeystoneOutcrops){$config+="`r`nLegionMining.RegionalOutcrops = 1"}
if($RegionalLeystoneSeams){$config+="`r`nLegionMining.RegionalSeams = 1"}
if($PrimalLeystoneOutcropping){$config+="`r`nLegionMining.DepositQuest = 41460"}
[IO.File]::WriteAllText("$run/worldserver.conf",$config)
$prior=$env:PATH
$priorDialogueConfig=$env:LEGION_DIALOGUE_CONFIG
$probeArguments=@("$run/worldserver.conf", "$runtime/")
if($DraenorDungeonDailies){
 $env:LEGION_DIALOGUE_CONFIG="$run/worldserver.conf"
 $probeArguments=@("$runtime/dbc/enUS/")
}
try{
 $env:PATH="$runtime;$prior";Push-Location $runtime
 try{& "$out/probe.exe" @probeArguments > "$run/stdout.log" 2> "$run/stderr.log";$exit=$LASTEXITCODE}finally{Pop-Location}
}finally{$env:PATH=$prior;$env:LEGION_DIALOGUE_CONFIG=$priorDialogueConfig}
Get-Content "$run/stdout.log"|Where-Object {$_ -match '^(PASS|EXPECTED_BROKEN|EXPECTED COUNTERFACTUAL|CASE)'}
$expectedAmaniDiagnostic = $AmaniCatacombsBaseline -and
    [IO.File]::ReadAllText("$run/stderr.log").Trim() -ceq 'ERROR [entities.player] Deprecated function AreaExploredOrEventHappens called for quest 9193'
$dbErrorFile = Get-Item -LiteralPath "$run/DBErrors.log" -ErrorAction SilentlyContinue
$dbErrors = if($dbErrorFile){[IO.File]::ReadAllText($dbErrorFile.FullName).Trim()}else{''}
$portalDiagnostic = 'ERROR [sql.sql] SmartScript: Action target Creature(entry: 0) is not using SmartAI, action skipped to prevent crash.'
$expectedPortalDiagnostic = $DreadlordsPrizePortalBaseline -and
    ($dbErrors -creplace '^\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d ', '') -ceq $portalDiagnostic
$spiderlingDiagnostic = 'ERROR [sql.sql] SmartScript::ProcessAction: Entry 42689 SourceType 0, Event 0, Link Event 1 not found or invalid, skipped.'
$expectedSpiderlingDiagnostic = $SkitteringSpiderlingBaseline -and
    ($dbErrors -creplace '^\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d ', '') -ceq $spiderlingDiagnostic
$rooksguardDiagnostic = 'ERROR [sql.sql] SmartScript::ProcessAction: Entry 120156 SourceType 0, Event 0, Link Event 3 not found or invalid, skipped.'
$expectedRooksguardDiagnostic = $CorruptedRooksguardOriginal -and [IO.File]::ReadAllText("$run/stderr.log").Trim() -ceq $rooksguardDiagnostic
$ritualDiagnostic = 'ERROR [sql.sql] SmartScript::ProcessAction: Entry {0} SourceType 0, Event 0, Link Event 1 not found or invalid, skipped.'
$ritualErrors = ((33127,33313,33978 | ForEach-Object {$ritualDiagnostic -f $_}) -join "`n")
$expectedRitualErrors = $RitualMaterialsBaseline -and
    ($dbErrors -creplace '(?m)^\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d ', '' -replace '\r\n', "`n") -ceq $ritualErrors
$muddlecapDiagnostic = "ERROR [sql.sql] Table 'gameobject_loot_template' loot id #24301 used but it doesn't have records."
$muddlecapErrors = @(($dbErrors -creplace '(?m)^\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d ', '') -split '\r?\n')
$expectedMuddlecapErrors = $MuddlecapBaseline -and $muddlecapErrors.Count -ge 1 -and
    @($muddlecapErrors | Where-Object {$_ -cne $muddlecapDiagnostic}).Count -eq 0 -and
    [IO.File]::ReadAllText("$run/stderr.log").Trim().Replace("`r`n", "`n") -ceq ($muddlecapErrors -join "`n")
if($exit -or ((Get-Item "$run/stderr.log").Length -and !$expectedAmaniDiagnostic -and !$expectedRooksguardDiagnostic -and
    !$expectedMuddlecapErrors -and
    !($expectedPortalDiagnostic -and [IO.File]::ReadAllText("$run/stderr.log").Trim() -ceq $portalDiagnostic) -and
    !($expectedSpiderlingDiagnostic -and [IO.File]::ReadAllText("$run/stderr.log").Trim() -ceq $spiderlingDiagnostic) -and
    !($expectedRitualErrors -and [IO.File]::ReadAllText("$run/stderr.log").Trim().Replace("`r`n", "`n") -ceq $ritualErrors))){
 Get-Content "$run/stderr.log" -Tail 12;throw "Native quest-object loot exit=$exit or stderr"
}
if($expectedAmaniDiagnostic){Get-Content "$run/stderr.log"}
if($CorruptedRooksguardOriginal -and !$expectedRooksguardDiagnostic){throw 'The original Rooksguard did not reproduce exactly one expected LINK error'}
if($DreadlordsPrizePortalBaseline -and !$expectedPortalDiagnostic){throw 'The pre-migration portal did not reproduce exactly one expected DB error'}
if($SkitteringSpiderlingBaseline -and !$expectedSpiderlingDiagnostic){throw 'The original spiderling did not reproduce exactly one expected DB error'}
if($RitualMaterialsBaseline -and !$expectedRitualErrors){throw 'The original fixture did not reproduce the three expected ritual LINK errors'}
if($MuddlecapBaseline -and !$expectedMuddlecapErrors){throw 'The original Muddlecap source did not reproduce the expected missing loot diagnostics'}
if($expectedPortalDiagnostic -or $expectedSpiderlingDiagnostic -or $expectedRitualErrors -or $expectedMuddlecapErrors){Write-Output "EXPECTED_BROKEN $dbErrors"}
elseif($dbErrorFile -and $dbErrorFile.Length){throw 'Native loot emitted DBErrors; inspect preserved evidence'}
@{baseline=[bool]($CloudSerpentRingsBaseline -or $MautiLairBaseline -or $MautiRevengeBaseline -or $GulvarShadowBaseline -or $GulvarForgeBaseline -or $GulvarSoulShardsBaseline -or $OminousPortentsBaseline -or $ShroudingStonesBaseline -or $StarfallEyeBaseline -or $ManaforgeConsolesBaseline -or $LegionObelisksBaseline -or $StormPeaksDrakkensrydBaseline -or $DragonblightThelzanBaseline -or $IcecrownBansheeBaseline -or $IcecrownBattlescarBaseline -or $IcecrownBloodbaneBaseline -or $IcecrownRidersBaseline -or $DarkmenderTinctureBaseline -or $ShadowVaultFlagsBaseline -or $HellHathFuryBaseline -or $QuetzlunRitualBaseline -or $FrostfinBaitBaseline -or $ArgentChampionOffersBaseline -or $DunArgolWarGolemBaseline -or $RazaaniOrbsBaseline -or $ShatteredSunOffersBaseline -or $RexxarsWhistleBaseline -or $NetherResidueBaseline -or $NetherstormTransformsBaseline -or $MuddlecapBaseline -or $DeathforgePacksBaseline -or $DetaCullerBaseline -or $ZethGorBurnBaseline -or $BoreanResearchQuestsBaseline -or $BlackrockWeaponsBaseline -or $RitualMaterialsBaseline -or $RecruitmentBaseline -or $SkitteringSpiderlingBaseline -or $Baseline -or $EndgameGunshipObserve -or $KeelHarborObserve -or $DreadlordsPrizePortalBaseline -or $SunGateBaseline -or $AzsharaDetonatorBaseline -or $WanderingIsleDepartureBaseline -or $WanderingIsleHealingBaseline -or $WanderingIsleThornBaseline -or $WanderingIsleRescueBaseline -or $WanderingIsleMedicalBaseline -or $WanderingIsleSouthBaseline -or $WanderingIsleMandoriBaseline -or $WanderingIsleBalloonBaseline -or $PassingWisdomBaseline -or $PassingWisdomOrphanBaseline -or $SingingPoolsBaseline -or $SingingPoolsWaterBaseline -or $SingingPoolsReedsBaseline -or $SingingPoolsRockBaseline -or $SingingPoolsPearlBaseline -or $SingingPoolsShuAdmissionBaseline -or $SingingPoolsReflectionBaseline -or $SingingPoolsCoaxBaseline -or $SingingPoolsSpoutBaseline -or $SingingPoolsCartBaseline -or $SingingPoolsFarmBaseline -or $SingingPoolsMalletBaseline -or $SingingPoolsGongBaseline -or $SingingPoolsWugouBaseline -or $SingingPoolsScrollBaseline -or $SingingPoolsBreezeSuppliesBaseline -or $SingingPoolsFeFengBaseline -or $SingingPoolsRuffianBaseline -or $SingingPoolsWindEscortBaseline -or $SingingPoolsZhaoBaseline -or $SeasoningBaseline -or $AquantionBaseline -or $AnowynBaseline -or $AlliedCityBaseline -or $DuskwitherBaseline -or $RedSnapperBaseline -or $SwiftDisciplineBaseline -or $ExtinguishingHopeBaseline -or $MulgoreCagesBaseline -or $AshenvaleFelWoodBaseline -or $ElwynnQuestsBaseline -or $SupplyChestsBaseline -or $ForestHeartBaseline -or $StillpinePrimerBaseline -or $MonkeyBusinessBaseline -or $MonkeyBusinessFlightBaseline -or $HogtiedRazormaneBaseline -or $TongaGuideBaseline -or $AirfieldFirefightingBaseline -or $FelfireSeedlingsBaseline -or $BattleboarTroughsBaseline -or $BalboaBasaltBaseline -or $VileFinLeashBaseline -or $AbsorbentBaseline -or $SfgMinefieldBaseline -or $DozercismBaseline -or $StagnantOasisBaseline -or $AmaniCatacombsBaseline -or $RavagerCageBaseline -or $AkidaCagesBaseline -or $PrincessStillpineBaseline -or $BloodcupBraidBaseline -or $SamophlangeManualBaseline -or $GutsAndGoreBaseline -or $ThelgenSeismographBaseline -or $LovelyCharmGiftsBaseline -or $DarkmoonCraftingBaseline -or $DarkmoonFairTargetsBaseline -or $DarkmoonBannerBaseline -or $IronforgeBaitBaseline -or $IronforgeRationsBaseline -or $LiberationDayBaseline -or $IncendiciteOreBaseline -or $KneeDeepBaseline -or $PerfumedGuardAnalysisBaseline -or $SwiftclawRideBaseline -or $KorothBannerBaseline -or $WoodsEndCofferBaseline -or $FromTheShadowsBaseline -or $VolcanothBaseline -or $ScorpidVenomBaseline -or $PricelessTreasuresBaseline -or $WestfallStewBaseline -or $NoTanksBaseline -or $PaintItBlackBaseline -or $DownWithCrushcogBaseline -or $StaggeringEffortBaseline -or $RedridgeSeaforiumBaseline -or $BlackrockPrisonersBaseline -or $IlgalarWardBaseline -or $ChallengerFiresBaseline -or $HuoOfferingsBaseline -or $ForestEttinBaseline -or $KezanHotRodBaseline);game=(Get-FileHash $game).Hash;scripts=(Get-FileHash $scriptsLibrary).Hash;executable=(Get-FileHash "$out/probe.exe").Hash;source=(Get-FileHash $probeSource).Hash;run=$run;exit=$exit}|ConvertTo-Json|Set-Content "$out/native-inputs.json"
'PASS native execution/exit/stdout/stderr/DBErrors; wrapper must also inspect crash and appended server diagnostics'

INSERT IGNORE INTO spell_script_names (spell_id, ScriptName) VALUES
(111102,'spell_sunsong_plant_vegetable'),(116356,'spell_sunsong_plant_vegetable'),
(123361,'spell_sunsong_plant_vegetable'),(123362,'spell_sunsong_plant_vegetable'),
(123485,'spell_sunsong_plant_vegetable'),(123486,'spell_sunsong_plant_vegetable'),
(123535,'spell_sunsong_plant_vegetable'),(123537,'spell_sunsong_plant_vegetable'),
(123565,'spell_sunsong_plant_vegetable'),(123566,'spell_sunsong_plant_vegetable'),
(123568,'spell_sunsong_plant_vegetable'),(123567,'spell_sunsong_plant_vegetable'),
(129974,'spell_sunsong_plant_vegetable'),(131093,'spell_sunsong_plant_vegetable'),
(129976,'spell_sunsong_plant_vegetable'),(131094,'spell_sunsong_plant_vegetable'),
(129978,'spell_sunsong_plant_vegetable'),(131095,'spell_sunsong_plant_vegetable'),
(111123,'spell_sunsong_harvest_vegetable'),(123353,'spell_sunsong_harvest_vegetable'),
(123445,'spell_sunsong_harvest_vegetable'),(123524,'spell_sunsong_harvest_vegetable'),
(123548,'spell_sunsong_harvest_vegetable'),(123570,'spell_sunsong_harvest_vegetable'),
(129983,'spell_sunsong_harvest_vegetable'),(130025,'spell_sunsong_harvest_vegetable'),
(130042,'spell_sunsong_harvest_vegetable');

INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag) VALUES
(58567,111123,1,0,1),(63154,123353,1,0,1),(63185,123445,1,0,1),(63229,123524,1,0,1),
(63250,123548,1,0,1),(63265,123570,1,0,1),(66085,129983,1,0,1),(66113,130025,1,0,1),
(66129,130042,1,0,1);

INSERT IGNORE INTO spell_loot_template (entry,item,Reference,Chance,QuestRequired,LootMode,GroupId,MinCount,MaxCount,Comment) VALUES
(111123,74840,0,100,0,1,0,5,5,'Green Cabbage - ordinary Sunsong harvest'),
(123353,74841,0,100,0,1,0,5,5,'Juicycrunch Carrot - ordinary Sunsong harvest'),
(123445,74842,0,100,0,1,0,5,5,'Mogu Pumpkin - ordinary Sunsong harvest'),
(123524,74844,0,100,0,1,0,5,5,'Red Blossom Leek - ordinary Sunsong harvest'),
(123548,74849,0,100,0,1,0,5,5,'Pink Turnip - ordinary Sunsong harvest'),
(123570,74850,0,100,0,1,0,5,5,'White Turnip - ordinary Sunsong harvest'),
(129983,74846,0,100,0,1,0,5,5,'Witchberries - ordinary Sunsong harvest'),
(130025,74847,0,100,0,1,0,5,5,'Jade Squash - ordinary Sunsong harvest'),
(130042,74848,0,100,0,1,0,5,5,'Striped Melon - ordinary Sunsong harvest');

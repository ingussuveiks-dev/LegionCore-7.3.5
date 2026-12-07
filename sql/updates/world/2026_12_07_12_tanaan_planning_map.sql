-- Bind only the two outdoor faction planning boards.
UPDATE gameobject_template SET ScriptName='go_tanaan_planning_map'
WHERE entry IN(239902,241725) AND type=10 AND ScriptName='';

-- The Alliance Iron Front selection tracker is reset with the other thirteen.
UPDATE quest_template SET Flags=Flags | 4096 WHERE ID=38039 AND Flags=1024;

-- Local pair for the two sites absent from the three preserved choice menus.
-- The quest itself supplies the reward. These rows only describe the selection.
INSERT IGNORE INTO playerchoice (ChoiceId,UiTextureKitId,Question,HideWarboardHeader,VerifiedBuild)
VALUES (5000,0,'Battle Plan of Tanaan',0,0);
INSERT IGNORE INTO playerchoice_response
(ChoiceId,ResponseId,`Index`,ChoiceArtFileId,Header,Answer,Description,Confirmation,VerifiedBuild)
VALUES (5000,5001,0,0,'','Ruins of Kra''nak','Disrupt the Shadow Council at the Ruins of Kra''nak.','',0),
       (5000,5002,1,0,'','The Iron Front','Support our forces at the Iron Front.','',0);
INSERT IGNORE INTO playerchoice_response_reward
(ChoiceId,ResponseId,TitleId,PackageId,SkillLineId,SkillPointCount,ArenaPointCount,HonorPointCount,Money,Xp,SpellID,VerifiedBuild)
VALUES (5000,5001,0,0,0,0,0,0,462000,0,0,0),(5000,5002,0,0,0,0,0,0,462000,0,0,0);
INSERT IGNORE INTO playerchoice_response_reward_currency (ChoiceId,ResponseId,`Index`,CurrencyId,Quantity,VerifiedBuild)
VALUES (5000,5001,0,1101,600,0),(5000,5002,0,1101,600,0);

-- Both original quartermasters offer one of their six gathering dailies after the oil turn-in.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES
    (90974,39567),(90974,39568),(90974,39569),(90974,39570),(90974,39571),(90974,39573),
    (96014,39509),(96014,39510),(96014,39511),(96014,39512),(96014,39513),(96014,39514);

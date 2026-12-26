-- Restore the Protectorate Avenger's post-victory broadcast.
SET @ultris_victory := EXISTS (SELECT 1 FROM `creature_template` WHERE entry=20985 AND ScriptName='npc_netherstorm_saeed')
    AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE CreatureID=21805 AND GroupID=0);
INSERT INTO `creature_text` (CreatureID,GroupID,ID,`Text`,`Type`,Language,Probability,BroadcastTextID,`comment`)
SELECT 21805,0,0,'We are victorious! Report back to the Professor.',12,0,100,18649,'Protectorate Avenger - Dimensius defeated'
WHERE @ultris_victory=1;
SET @ultris_victory := NULL;

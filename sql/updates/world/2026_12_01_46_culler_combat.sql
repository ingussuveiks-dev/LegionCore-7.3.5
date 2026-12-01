-- Bind Karen the Culler's existing three combat events to her original template.
UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry`=25803 AND `AIName`='' AND `ScriptName`='';

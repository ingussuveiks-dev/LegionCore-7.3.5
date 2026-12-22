-- Match the original phased visibility model. Detection 34830 reveals invisibility aura 34840.
START TRANSACTION;

UPDATE `creature` AS c
JOIN `creature_template_addon` AS a ON a.`entry`=c.`id`
SET c.`phaseMask`=1, a.`auras`='34840'
WHERE c.`guid`=24220 AND c.`id`=20086 AND c.`map`=530 AND c.`zoneId`=3523 AND c.`areaId`=3735
    AND c.`spawnMask`=1 AND c.`phaseMask`=2 AND COALESCE(c.`PhaseId`,'')=''
    AND ABS(c.`position_x`-4199.70)<0.02 AND ABS(c.`position_y`-1766.39)<0.02
    AND ABS(c.`position_z`-133.21)<0.02 AND COALESCE(a.`auras`,'')='';

-- A spawn event with target NONE has no invoker. The native addon now owns the aura.
DELETE s FROM `smart_scripts` AS s
JOIN `creature_template_addon` AS a ON a.`entry`=s.`entryorguid` AND a.`auras`='34840'
JOIN `creature` AS c ON c.`guid`=24220 AND c.`id`=a.`entry` AND c.`map`=530 AND c.`phaseMask`=1
WHERE s.`entryorguid`=20086 AND s.`source_type`=0 AND s.`id`=0 AND s.`link`=0
    AND s.`event_type`=11 AND s.`event_phase_mask`=0 AND s.`event_flags`=0
    AND s.`action_type`=11 AND s.`action_param1`=34840 AND s.`action_param2`=0 AND s.`target_type`=0;

COMMIT;

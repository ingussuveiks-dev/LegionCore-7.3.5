-- Keep the existing SmartAI handoff and flight actions. The delegate phases
-- Ka'alu's attack vehicle and signals the original rider's return after credit.
UPDATE `creature_template` SET `ScriptName` = 'npc_aligned_kaalu'
WHERE `entry` = 82890 AND `VehicleId` = 3716 AND `AIName` = 'SmartAI' AND `ScriptName` = '';

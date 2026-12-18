-- Scenario Tethys carries Crackers on his shoulder.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 18, 102179, 46598, 0, 0, 31, 0, 3, 102184, 0, 0, 0, '',
    'Dreadblades - only Crackers can use the spell-click seat on scenario Tethys'
WHERE EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry = 102179 AND spell_id = 46598)
    AND EXISTS (SELECT 1 FROM vehicle_template_accessory WHERE EntryOrAura = 102179 AND accessory_entry = 102184 AND seat_id = 0)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId = 18 AND SourceGroup = 102179 AND SourceEntry = 46598
        AND SourceId = 0 AND ElseGroup = 0 AND ConditionTypeOrReference = 31 AND ConditionTarget = 0
        AND ConditionValue1 = 3 AND ConditionValue2 = 102184 AND ConditionValue3 = 0 AND NegativeCondition = 0);

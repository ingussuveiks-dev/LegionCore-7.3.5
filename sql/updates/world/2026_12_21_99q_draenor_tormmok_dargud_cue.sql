-- Tormmok comments on the successful Dar'gud objective through its original localized line.
SET @tormmok_recovery_text_slot_free = (SELECT COUNT(*) = 0 FROM creature_text WHERE CreatureID=86682 AND GroupID=5);
INSERT INTO creature_text
    (CreatureID, GroupID, ID, Text, Type, Language, Probability, Emote, Duration, Sound, BroadcastTextID, MinTimer, MaxTimer, SpellID, comment)
SELECT 86682, 5, 0, '', 12, 0, 100, 0, 0, 0, 89670, 0, 0, 0, 'Tormmok - After the owner receives Dar''gud credit'
WHERE @tormmok_recovery_text_slot_free;

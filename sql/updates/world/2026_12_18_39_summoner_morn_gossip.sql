-- Summoner Morn (106457) uses option 0 to open the Lesser Elemental work orders.
-- Remove its two identical copies from menu 19959.
DELETE duplicate_option
FROM gossip_menu_option AS duplicate_option
JOIN gossip_menu_option AS original_option
  ON original_option.MenuID = duplicate_option.MenuID AND original_option.OptionID = 0
WHERE duplicate_option.MenuID = 19959 AND duplicate_option.OptionID IN (1, 2)
  AND original_option.OptionNpc = 28 AND original_option.OptionBroadcastTextID = 115692
  AND duplicate_option.OptionNpc = original_option.OptionNpc
  AND duplicate_option.OptionBroadcastTextID = original_option.OptionBroadcastTextID
  AND duplicate_option.ActionMenuID = original_option.ActionMenuID
  AND duplicate_option.ActionPoiID = original_option.ActionPoiID
  AND duplicate_option.BoxCoded = original_option.BoxCoded
  AND duplicate_option.BoxMoney = original_option.BoxMoney
  AND duplicate_option.BoxBroadcastTextID = original_option.BoxBroadcastTextID
  AND BINARY duplicate_option.OptionText <=> BINARY original_option.OptionText
  AND BINARY duplicate_option.BoxText <=> BINARY original_option.BoxText
  AND NOT EXISTS (
      SELECT 1 FROM conditions
      WHERE SourceTypeOrReferenceId = 15 AND SourceGroup = duplicate_option.MenuID
        AND SourceEntry IN (original_option.OptionID, duplicate_option.OptionID)
  )
  AND NOT EXISTS (
      SELECT 1 FROM gossip_menu_option_locale
      WHERE MenuID = duplicate_option.MenuID AND OptionID = duplicate_option.OptionID
  );

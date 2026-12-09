-- Restore Baros' campaign offer now that the original rose and receiver are available.
DELETE FROM `disables`
WHERE `sourceType`=1 AND `entry`=36160 AND `flags`=0
  AND `params_0`='' AND `params_1`='' AND `comment`='';

-- grant all privileges on cgame.* to cgameproc@'%' identified by 'cgameproPWD2025#';
-- flush privileges;
-- DROP DATABASE cgame;
-- CREATE DATABASE cgame DEFAULT CHARACTER SET utf8mb4;
USE cgame;
-- select TABLE_NAME,TABLE_ROWS from information_schema.TABLES where TABLE_SCHEMA = 'cgame' AND TABLE_ROWS>0;

DELIMITER $$
DROP PROCEDURE IF EXISTS sp_chaingame_exec$$
CREATE PROCEDURE sp_chaingame_exec(IN p_path VARCHAR(255),IN p_reqjson TEXT)
BEGIN
    DECLARE EXIT HANDLER FOR SQLEXCEPTION
    BEGIN
        ROLLBACK;
    END;
    START TRANSACTION;
    SET @sql_text = CONCAT('CALL sp_chaingame_exec_',p_path,'(?)');
    PREPARE stmt FROM @sql_text;
    SET @in_json = p_reqjson;
    EXECUTE stmt USING @in_json;
    DEALLOCATE PREPARE stmt;
    COMMIT;
END$$
DELIMITER ;


DELIMITER $$
DROP PROCEDURE IF EXISTS sp_chaingame_exec_test$$
CREATE PROCEDURE sp_chaingame_exec_test(IN p_reqjson TEXT)
BEGIN
    SELECT JSON_OBJECT('code',0,'msg','OK','info',CAST(p_reqjson AS JSON));
END$$
DELIMITER ;
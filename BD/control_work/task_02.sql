CREATE OR REPLACE PROCEDURE TRANSFER_TEACHER(p_teacher in TEACHER.TEACHER%TYPE, p_new_pulpit in PULPIT.PULPIT%TYPE, p_old_pulpit out PULPIT.PULPIT%TYPE, p_status out VARCHAR2)
    IS
        is_exists number(2);
    BEGIN
        SELECT count(*)
            into is_exists
            FROM TEACHER tch
            WHERE tch.TEACHER = p_teacher;
        IF is_exists = 0 THEN
            p_status := 'Ошибка: преподаватель не найден.';
            return;
        END IF;
        
        
        is_exists := 0;
            
        SELECT count(*)
            into is_exists
            FROM PULPIT pul
            WHERE pul.PULPIT = p_new_pulpit;
        IF is_exists = 0 THEN
            p_status := 'Ошибка: кафедра не найдена.';
            return;
        END IF;
        
        
        SELECT tch.PULPIT
            into p_old_pulpit
            FROM TEACHER tch 
            WHERE tch.TEACHER = p_teacher;
        IF p_new_pulpit = p_old_pulpit THEN
            p_status := 'Ошибка: преподаватель уже работает на новой кафедре';
            return;
        END IF;
        
        
        p_status := 'Преподаватель успешно переведен на новую кафедру.';
        UPDATE TEACHER tch
            SET tch.PULPIT = p_new_pulpit
            WHERE tch.TEACHER = p_teacher;
    END;
    /
    

DECLARE 
    old_pulpit varchar2(200) := 'ddd';
    p_status varchar(200) := 'bad';
BEGIN
    TRANSFER_TEACHER('СМЛВ', 'ОВ', old_pulpit, p_status);
    DBMS_OUTPUT.PUT_LINE(p_status);
END;
/

SELECT * FROM TEACHER;

DECLARE
    Procedure GET_TEACHERS(PCODE TEACHER.PULPIT%TYPE)
        IS  
        BEGIN
            FOR teacher in (
                SELECT TEACHER_NAME, PULPIT
                    FROM TEACHER tch
                    WHERE tch.PULPIT = PCODE
            ) LOOP
                DBMS_OUTPUT.PUT_LINE(teacher.TEACHER_NAME || '  |  ' || teacher.PULPIT);
            END LOOP;
        END;
BEGIN
    DBMS_OUTPUT.PUT_LINE('Преподаватель    |    Кафедра');
    GET_TEACHERS('ИСиТ');
END;
/
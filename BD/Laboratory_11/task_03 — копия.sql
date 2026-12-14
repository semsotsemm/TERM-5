CREATE or REPLACE Procedure GET_TEACHERS(FCODE FACULTY.FACULTY%TYPE) 
    IS
    BEGIN
        FOR teacher IN(
            SELECT fac.FACULTY, tch.TEACHER_NAME
                FROM FACULTY fac
                join PULPIT pul
                on fac.FACULTY = pul.FACULTY
                join TEACHER tch
                on tch.PULPIT = pul.PULPIT
                WHERE fac.FACULTY = FCODE
        ) LOOP        
            DBMS_OUTPUT.PUT_LINE(teacher.faculty || '  |  ' || teacher.TEACHER_NAME);
        END LOOP;
    END;
    /
    
    

CREATE or REPLACE Procedure GET_SUBJECT(PCODE SUBJECT.PULPIT%TYPE)
    IS
    BEGIN
        FOR subject IN (
            SELECT subj.SUBJECT, subj.PULPIT
                FROM SUBJECT subj
                WHERE subj.PULPIT = PCODE
        ) LOOP
            DBMS_OUTPUT.PUT_LINE(subject.SUBJECT || '  |  ' || subject.PULPIT);
        END LOOP;
    END;
    /
    
    

    
BEGIN
    DBMS_OUTPUT.PUT_LINE('Факультет    |    Преподаватель');
    GET_TEACHERS('ИДиП');
    
    DBMS_OUTPUT.PUT_LINE('Предмет    |    Кафедра');
    GET_SUBJECT('ИСиТ');
END;
/
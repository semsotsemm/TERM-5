CREATE or REPLACE PACKAGE TEACHER_PKG
    IS
        Procedure GET_TEACHERS(FCODE FACULTY.FACULTY%TYPE);
        Procedure GET_SUBJECT(PCODE SUBJECT.PULPIT%TYPE);
        Function GET_NUM_SUBJECT(PCODE SUBJECT.PULPIT%TYPE) return number;
        Function GET_NUM_TEACHERS(FCODE FACULTY.FACULTY%TYPE) return number;
    END;
    /
    
    
CREATE or REPLACE PACKAGE BODY TEACHER_PKG
    IS 
    Function GET_NUM_TEACHERS(FCODE FACULTY.FACULTY%TYPE) return number
        IS
          v_count_of_teachers number;  
        BEGIN 
            SELECT COUNT(*)
                into v_count_of_teachers
                FROM TEACHER tch
                join PULPIT pul on pul.PULPIT = tch.PULPIT
                join FACULTY fac on fac.FACULTY = pul.FACULTY
                WHERE fac.FACULTY = FCODE;
            return v_count_of_teachers;
        END;
    
    
    Function GET_NUM_SUBJECT(PCODE SUBJECT.PULPIT%TYPE) return number
        IS
            count_of_subject number;
        BEGIN
            SELECT count(*) 
                into count_of_subject
                FROM SUBJECT subj
                WHERE subj.PULPIT = PCODE;
            
            return count_of_subject;
        END;
        
        
    Procedure GET_SUBJECT(PCODE SUBJECT.PULPIT%TYPE)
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
       
        
    Procedure GET_TEACHERS(FCODE FACULTY.FACULTY%TYPE) 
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
    END;
    /
 
 
    
BEGIN
    DBMS_OUTPUT.PUT_LINE(TEACHER_PKG.GET_NUM_TEACHERS('ИДиП'));
    DBMS_OUTPUT.PUT_LINE(TEACHER_PKG.GET_NUM_SUBJECT('ИСиТ'));
    TEACHER_PKG.GET_TEACHERS('ИДиП');
    TEACHER_PKG.GET_SUBJECT('ИСиТ');
END;
/
DECLARE 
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
BEGIN
    DBMS_OUTPUT.PUT_LINE('Количество преподавателей на факультете ХТиТ: ' || GET_NUM_TEACHERS('ХТиТ'));
    DBMS_OUTPUT.PUT_LINE('Количество дисциплиин на кафедре ИСиТ: ' || GET_NUM_SUBJECT('ИСиТ'));
END;
/
DECLARE 
    v_count_of_teacher number;


    Function GET_NUM_TEACHERS(PCODE TEACHER.PULPIT%TYPE) return number
        IS
            v_count_of_teachers number;
        BEGIN
            SELECT count(tch.TEACHER)
                into v_count_of_teachers
                FROM TEACHER tch
                WHERE tch.PULPIT = PCODE;
            return v_count_of_teachers;
        END;
BEGIN
    v_count_of_teacher := GET_NUM_TEACHERS('ЛУ');   
    DBMS_OUTPUT.PUT_LINE(v_count_of_teacher);
END;
/
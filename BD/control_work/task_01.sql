CREATE or REPLACE Function GET_FACULTY_BY_TEACER(p_teacher TEACHER.TEACHER%TYPE) return varchar2
    is
        teacher_faculty varchar2(20);
    begin
        
        SELECT pul.FACULTY
            into teacher_faculty
            FROM TEACHER tch
                join PULPIT pul on tch.PULPIT = pul.PULPIT
            WHERE tch.TEACHER = p_teacher;
        
        return teacher_faculty;
        
        EXCEPTION WHEN NO_DATA_FOUND THEN
            return 'Преподаватель не найден';
    end;
    /
        
    
DECLARE
BEGIN
    DBMS_OUTPUT.PUT_LINE(GET_FACULTY_BY_TEACER('СМЛВ'));
END;
/
CREATE OR REPLACE Package pkg_edu_report
    is
        Function GET_SUBJECT_LIST(p_pulpit PULPIT.PULPIT%TYPE) return SYS_REFCURSOR;
        Function GET_SUBJECT_LIST(p_faculty PULPIT.FACULTY%TYPE) return SYS_REFCURSOR;
    end;
    /
    
CREATE OR REPLACE Package body pkg_edu_report
    IS
        Function GET_SUBJECT_LIST(p_pulpit PULPIT.PULPIT%TYPE) return SYS_REFCURSOR
            IS
                c_subject SYS_REFCURSOR;
            BEGIN
                OPEN c_subject FOR
                    SELECT *
                        FROM SUBJECT subj
                        WHERE subj.PULPIT = p_pulpit;
                return c_subject;
            END;
        
        
        Function GET_SUBJECT_LIST(p_faculty PULPIT.FACULTY%TYPE) return SYS_REFCURSOR
            IS 
                c_subject SYS_REFCURSOR;
            BEGIN
                OPEN c_subject FOR
                    SELECT * 
                        FROM subject subj
                            join PULPIT pul on pul.PULPIT = subj.PULPIT
                        WHERE p_faculty = pul.FACULTY;
                 return c_subject;
            END;
    END;
    /


DECLARE
    test_pulpit   PULPIT.PULPIT%TYPE  := 'ИСиТ';
    test_faculty  PULPIT.FACULTY%TYPE := 'ИДиП';
    v_cur         SYS_REFCURSOR;
    v_subj_row    SUBJECT%ROWTYPE;
    v_pulpit_name PULPIT.PULPIT_NAME%TYPE;
    v_subj_name   SUBJECT.SUBJECT_NAME%TYPE;
BEGIN
    v_cur := pkg_edu_report.GET_SUBJECT_LIST(p_pulpit => test_pulpit);
    LOOP
        FETCH v_cur INTO v_subj_row;
        EXIT WHEN v_cur%NOTFOUND;
        DBMS_OUTPUT.PUT_LINE(v_subj_row.SUBJECT || ' — ' || v_subj_row.SUBJECT_NAME);
    END LOOP;
    CLOSE v_cur;

    DBMS_OUTPUT.PUT_LINE('---');

    v_cur := pkg_edu_report.GET_SUBJECT_LIST(p_faculty => test_faculty);
    LOOP
        FETCH v_cur INTO v_pulpit_name, v_subj_name;
        EXIT WHEN v_cur%NOTFOUND;
        DBMS_OUTPUT.PUT_LINE(v_pulpit_name || ' — ' || v_subj_name);
    END LOOP;
    CLOSE v_cur;
END;
/
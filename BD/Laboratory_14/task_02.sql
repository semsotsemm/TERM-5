CREATE OR REPLACE Package pkg_archive_job 
is
    Procedure execute_archiving;
    Procedure create_weekly_job;
    Procedure check_job_executed;

    Function  is_job_running return boolean;
    Procedure check_job_running;

    Procedure reschedule_job( p_next_date in date, p_interval in varchar2 default null);
    Procedure run_now;
    Procedure pause_job;
    Procedure resume_job(p_next_date in date default SYSDATE);
    Procedure cancel_job;
END pkg_archive_job;
/



CREATE OR REPLACE Package body pkg_archive_job 
is
    c_job_what constant varchar2(100) := 'pkg_archive_job.execute_archiving;';
    c_job_name constant varchar2(100) := 'ARCHIVE_USERS_ACTION';



    Function get_job_id
    return number
    is
        v_job_id number;
    BEGIN
        SELECT job
            INTO v_job_id
            FROM user_jobs
            WHERE what = c_job_what;

        return v_job_id;
    EXCEPTION
        WHEN NO_DATA_FOUND then
            return null;
    END get_job_id;



    Procedure write_log(p_status in varchar2,p_rows_moved in number default 0,p_error_message in varchar2 default 0)
    is
        PRAGMA AUTONOMOUS_TRANSACTION;
    BEGIN
        INSERT INTO job_log (job_name, status, rows_moved, error_message)
        VALUES (c_job_name, p_status, p_rows_moved, p_error_message);
        COMMIT;
    END write_log;



    Procedure execute_archiving 
    is
        v_rows_count number := 0;
        v_err_msg varchar2(4000 char);
    BEGIN
        insert into archive_action (user_id, action_time, action)
            SELECT user_id, action_time, action
            FROM users_action
            WHERE action IN ('Create', 'Alter', 'Insert');

        v_rows_count := SQL%ROWCOUNT;

        DELETE FROM users_action
            WHERE action IN ('Create', 'Alter', 'Insert');

        COMMIT;

        write_log(p_status => 'SUCCESS', p_rows_moved => v_rows_count);
    EXCEPTION
        WHEN OTHERS THEN
            v_err_msg := SUBSTR(SQLERRM, 1, 4000);
            ROLLBACK;
            write_log(p_status => 'ERROR', p_rows_moved => 0, p_error_message => v_err_msg);
            RAISE;
    END execute_archiving;



    Procedure create_weekly_job IS
        v_job_id NUMBER;
    BEGIN
        v_job_id := get_job_id();
        IF v_job_id IS NOT NULL THEN
            DBMS_OUTPUT.PUT_LINE('Задание уже существует (JOB ID = ' || v_job_id || ').');
            RETURN;
        END IF;
        
        
        
        -- Тут про воскресенье --
        DBMS_JOB.SUBMIT(job => v_job_id, what => c_job_what, next_date => TRUNC(SYSDATE + 20/24, 'IW') + 6 + 4/24, interval => 'TRUNC(SYSDATE + 20/24, ''IW'') + 6 + 4/24');
        COMMIT;




        DBMS_OUTPUT.PUT_LINE('Создано еженедельное задание (воскресенье 04:00), JOB ID = ' || v_job_id);
    END create_weekly_job;



    Procedure check_job_executed 
    is
        v_job_id number;
        v_last_date date;
        v_next_date date;
        v_failures number;
        v_broken varchar2(1);
        v_log_status varchar2(20 CHAR);
        v_log_time timestamp(3) with time zone;
        v_log_rows number;
    BEGIN
        v_job_id := get_job_id();
        IF v_job_id is null then
            DBMS_OUTPUT.PUT_LINE('Задание не зарегистрировано в планировщике.');
        ELSE
            SELECT last_date, next_date, NVL(failures, 0), broken
                INTO v_last_date, v_next_date, v_failures, v_broken
                FROM user_jobs
                WHERE job = v_job_id;

            IF v_last_date is null then
                DBMS_OUTPUT.PUT_LINE('Задание (ID=' || v_job_id || ') ещё не выполнялось успешно. Следующий запуск: ' || TO_CHAR(v_next_date, 'YYYY-MM-DD HH24:MI:SS'));
            ELSE
                DBMS_OUTPUT.PUT_LINE('Последний успешный запуск (ID=' || v_job_id || '): ' || TO_CHAR(v_last_date, 'YYYY-MM-DD HH24:MI:SS') || ' | Ошибок: ' || v_failures || ' | Приостановлено (BROKEN): ' || v_broken);
            END IF;
        END IF;

        BEGIN
            SELECT status, exec_time, rows_moved
                INTO v_log_status, v_log_time, v_log_rows
                FROM job_log
                WHERE job_name = c_job_name
                ORDER BY exec_time DESC
                FETCH FIRST 1 ROW ONLY;

            DBMS_OUTPUT.PUT_LINE('Последняя запись в job_log: статус = ' || v_log_status || ', время = ' || TO_CHAR(v_log_time, 'YYYY-MM-DD HH24:MI:SS') || ', перенесено строк = ' || v_log_rows);
        EXCEPTION
            WHEN NO_DATA_FOUND THEN
                DBMS_OUTPUT.PUT_LINE('Записей о попытках выполнения в job_log пока нет.');
        END;
    END check_job_executed;




    Function is_job_running return boolean
    is
        v_count number;
    BEGIN
        SELECT COUNT(*)
            INTO v_count
            FROM user_jobs
            WHERE what = c_job_what AND this_date IS NOT NULL;

        return (v_count > 0);
    END is_job_running;



    Procedure check_job_running 
    is
    BEGIN
        IF is_job_running() THEN
            DBMS_OUTPUT.PUT_LINE('Статус: задание ВЫПОЛНЯЕТСЯ прямо сейчас.');
        ELSE
            DBMS_OUTPUT.PUT_LINE('Статус: задание сейчас НЕ выполняется.');
        END IF;
    END check_job_running;



    Procedure reschedule_job(p_next_date in date, p_interval in varchar2 default null) 
    is
        v_job_id number := get_job_id();
    BEGIN
        IF v_job_id IS NULL THEN
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено. Сначала вызовите create_weekly_job.');
        END IF;

        DBMS_JOB.NEXT_DATE(v_job_id, p_next_date);

        IF p_interval IS NOT NULL THEN
            DBMS_JOB.INTERVAL(v_job_id, p_interval);
        END IF;

        COMMIT;
        DBMS_OUTPUT.PUT_LINE('Время следующего запуска изменено на ' || TO_CHAR(p_next_date, 'YYYY-MM-DD HH24:MI:SS'));
    END reschedule_job;



    Procedure run_now
    is
        v_job_id number := get_job_id();
    BEGIN
        IF v_job_id is null then
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено. Сначала вызовите create_weekly_job.');
        END IF;

        DBMS_JOB.RUN(v_job_id);
        DBMS_OUTPUT.PUT_LINE('Задание (ID=' || v_job_id || ') выполнено принудительно.');
    END run_now;



    Procedure pause_job 
    is
        v_job_id number := get_job_id();
    BEGIN
        IF v_job_id is null then
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено.');
        END IF;

        DBMS_JOB.BROKEN(v_job_id, TRUE);
        COMMIT;
        DBMS_OUTPUT.PUT_LINE('Задание (ID=' || v_job_id || ') приостановлено.');
    END pause_job;



    Procedure resume_job(p_next_date in date default SYSDATE) 
    is
        v_job_id number := get_job_id();
    BEGIN
        IF v_job_id is null then
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено.');
        END IF;

        DBMS_JOB.BROKEN(v_job_id, FALSE);
        COMMIT;
        DBMS_OUTPUT.PUT_LINE('Задание (ID=' || v_job_id || ') возобновлено. Следующий запуск: ' || TO_CHAR(p_next_date, 'YYYY-MM-DD HH24:MI:SS'));
    END resume_job;



    Procedure cancel_job 
    is
        v_job_id NUMBER := get_job_id();
    BEGIN
        IF v_job_id is null then
            DBMS_OUTPUT.PUT_LINE('Задание уже удалено или не существует.');
            return;
        END IF;

        DBMS_JOB.REMOVE(v_job_id);
        COMMIT;
        DBMS_OUTPUT.PUT_LINE('Задание (ID=' || v_job_id || ') полностью отменено и удалено.');
    END cancel_job;

END pkg_archive_job;
/



EXEC pkg_archive_job.create_weekly_job;



EXEC pkg_archive_job.check_job_executed;
EXEC pkg_archive_job.check_job_running;



EXEC pkg_archive_job.run_now;
EXEC pkg_archive_job.check_job_running;

EXEC pkg_archive_job.check_job_executed;



SELECT * FROM archive_action;
SELECT * FROM job_log ORDER BY exec_time DESC;



EXEC pkg_archive_job.reschedule_job(TRUNC(SYSDATE + 1) + 10.5/24);



EXEC pkg_archive_job.cancel_job;

SELECT * FROM user_scheduler_jobs;


EXEC pkg_archive_job.cancel_job;
DROP PACKAGE pkg_archive_job;
DROP Function GetRandomWord;
DROP TABLE job_log PURGE;
DROP TABLE archive_action PURGE;
DROP TABLE users_action PURGE;
DROP TABLE db_users PURGE;

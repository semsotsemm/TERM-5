CREATE OR REPLACE PACKAGE pkg_archive_scheduler IS
    PROCEDURE execute_archiving;

    PROCEDURE create_weekly_job;

    PROCEDURE check_job_executed;

    FUNCTION  is_job_running RETURN BOOLEAN;
    PROCEDURE check_job_running;

    PROCEDURE reschedule_job(
        p_start_date      IN DATE,
        p_repeat_interval IN VARCHAR2 DEFAULT NULL
    );
    PROCEDURE run_now;
    PROCEDURE pause_job;
    PROCEDURE resume_job;
    PROCEDURE cancel_job;
END pkg_archive_scheduler;
/


CREATE OR REPLACE PACKAGE BODY pkg_archive_scheduler IS

    c_job_name CONSTANT VARCHAR2(100) := 'ARCHIVE_USERS_SCHED_JOB';



    FUNCTION job_exists RETURN BOOLEAN IS
        v_cnt NUMBER;
    BEGIN
        SELECT COUNT(*)
        INTO v_cnt
        FROM user_scheduler_jobs
        WHERE job_name = c_job_name;

        RETURN (v_cnt > 0);
    END job_exists;



    PROCEDURE write_log(
        p_status        IN VARCHAR2,
        p_rows_moved    IN NUMBER   DEFAULT 0,
        p_error_message IN VARCHAR2 DEFAULT NULL
    ) IS
        PRAGMA AUTONOMOUS_TRANSACTION;
    BEGIN
        INSERT INTO job_log (job_name, status, rows_moved, error_message)
        VALUES (c_job_name, p_status, p_rows_moved, p_error_message);
        COMMIT;
    END write_log;



    PROCEDURE execute_archiving IS
        v_rows_count NUMBER := 0;
        v_err_msg    VARCHAR2(4000 CHAR);
    BEGIN
        INSERT INTO archive_action (user_id, action_time, action)
            SELECT user_id, action_time, action
            FROM users_action
            WHERE action IN ('Create', 'Alter', 'Insert');

        v_rows_count := SQL%ROWCOUNT;

        DELETE FROM users_action
        WHERE action IN ('Create', 'Alter', 'Insert');

        COMMIT;

        write_log(
            p_status     => 'SUCCESS',
            p_rows_moved => v_rows_count
        );
    EXCEPTION
        WHEN OTHERS THEN
            v_err_msg := SUBSTR(SQLERRM, 1, 4000);
            ROLLBACK;
            write_log(
                p_status        => 'ERROR',
                p_rows_moved    => 0,
                p_error_message => v_err_msg
            );
            RAISE;
    END execute_archiving;



    PROCEDURE create_weekly_job IS
    BEGIN
        IF job_exists() THEN
            DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' уже существует.');
            RETURN;
        END IF;

        DBMS_SCHEDULER.CREATE_JOB(
            job_name        => c_job_name,
            job_type        => 'STORED_PROCEDURE',
            job_action      => 'pkg_archive_scheduler.execute_archiving',
            start_date      => SYSTIMESTAMP,
            repeat_interval => 'FREQ=WEEKLY; BYDAY=SUN; BYHOUR=4; BYMINUTE=0; BYSECOND=0',
            enabled         => TRUE,
            -- тут про автодроп фолс --
            auto_drop       => FALSE,
            comments        => 'Еженедельное архивирование Create/Alter/Insert по воскресеньям в 04:00'
        );

        DBMS_OUTPUT.PUT_LINE('Создано еженедельное задание ' || c_job_name || ' (воскресенье 04:00).');
    END create_weekly_job;


    PROCEDURE check_job_executed IS
        v_state        VARCHAR2(30);
        v_run_count    NUMBER;
        v_fail_count   NUMBER;
        v_last_start   TIMESTAMP WITH TIME ZONE;
        v_next_run     TIMESTAMP WITH TIME ZONE;
        v_log_status   VARCHAR2(20 CHAR);
        v_log_time     TIMESTAMP(3) WITH TIME ZONE;
        v_log_rows     NUMBER;
    BEGIN
        IF NOT job_exists() THEN
            DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' не зарегистрировано в DBMS_SCHEDULER.');
        ELSE
            SELECT state, run_count, failure_count, last_start_date, next_run_date
            INTO v_state, v_run_count, v_fail_count, v_last_start, v_next_run
            FROM user_scheduler_jobs
            WHERE job_name = c_job_name;

            IF v_last_start IS NULL THEN
                DBMS_OUTPUT.PUT_LINE('Задание ещё не запускалось. Состояние: ' || v_state ||
                                     ' | Следующий запуск: ' || TO_CHAR(v_next_run, 'YYYY-MM-DD HH24:MI:SS'));
            ELSE
                DBMS_OUTPUT.PUT_LINE('Последний запуск: ' || TO_CHAR(v_last_start, 'YYYY-MM-DD HH24:MI:SS') ||
                                     ' | Всего запусков: ' || v_run_count ||
                                     ' | Ошибок: ' || v_fail_count ||
                                     ' | Состояние: ' || v_state);
            END IF;
        END IF;

        BEGIN
            SELECT status, exec_time, rows_moved
            INTO v_log_status, v_log_time, v_log_rows
            FROM job_log
            WHERE job_name = c_job_name
            ORDER BY exec_time DESC
            FETCH FIRST 1 ROW ONLY;

            DBMS_OUTPUT.PUT_LINE('Последняя запись в job_log: статус = ' || v_log_status ||
                                 ', время = ' || TO_CHAR(v_log_time, 'YYYY-MM-DD HH24:MI:SS') ||
                                 ', перенесено строк = ' || v_log_rows);
        EXCEPTION
            WHEN NO_DATA_FOUND THEN
                DBMS_OUTPUT.PUT_LINE('Записей о попытках выполнения в job_log пока нет.');
        END;
    END check_job_executed;


    FUNCTION is_job_running RETURN BOOLEAN IS
        v_cnt NUMBER;
    BEGIN
        SELECT COUNT(*)
        INTO v_cnt
        FROM user_scheduler_running_jobs
        WHERE job_name = c_job_name;

        RETURN (v_cnt > 0);
    END is_job_running;

    PROCEDURE check_job_running IS
    BEGIN
        IF is_job_running() THEN
            DBMS_OUTPUT.PUT_LINE('Статус: задание ' || c_job_name || ' ВЫПОЛНЯЕТСЯ прямо сейчас.');
        ELSE
            DBMS_OUTPUT.PUT_LINE('Статус: задание ' || c_job_name || ' сейчас НЕ выполняется.');
        END IF;
    END check_job_running;


    PROCEDURE reschedule_job(
        p_start_date      IN DATE,
        p_repeat_interval IN VARCHAR2 DEFAULT NULL
    ) IS
    BEGIN
        IF NOT job_exists() THEN
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено. Сначала вызовите create_weekly_job.');
        END IF;

        DBMS_SCHEDULER.SET_ATTRIBUTE(
            name      => c_job_name,
            attribute => 'start_date',
            value     => FROM_TZ(CAST(p_start_date AS TIMESTAMP), SESSIONTIMEZONE)
        );

        IF p_repeat_interval IS NOT NULL THEN
            DBMS_SCHEDULER.SET_ATTRIBUTE(
                name      => c_job_name,
                attribute => 'repeat_interval',
                value     => p_repeat_interval
            );
        END IF;

        DBMS_OUTPUT.PUT_LINE('Новое время запуска установлено: ' || TO_CHAR(p_start_date, 'YYYY-MM-DD HH24:MI:SS'));
    END reschedule_job;


    PROCEDURE run_now IS
    BEGIN
        IF NOT job_exists() THEN
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено. Сначала вызовите create_weekly_job.');
        END IF;

        DBMS_SCHEDULER.RUN_JOB(
            job_name            => c_job_name,
            use_current_session => TRUE
        );
        DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' выполнено принудительно.');
    END run_now;


    PROCEDURE pause_job IS
    BEGIN
        IF NOT job_exists() THEN
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено.');
        END IF;

        DBMS_SCHEDULER.DISABLE(
            name  => c_job_name,
            force => TRUE
        );
        DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' приостановлено (DISABLED).');
    END pause_job;

    -- Пункт 5: возобновить приостановленное задание
    PROCEDURE resume_job IS
    BEGIN
        IF NOT job_exists() THEN
            RAISE_APPLICATION_ERROR(-20001, 'Задание не найдено.');
        END IF;

        DBMS_SCHEDULER.ENABLE(name => c_job_name);
        DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' возобновлено (ENABLED).');
    END resume_job;


    PROCEDURE cancel_job IS
    BEGIN
        IF NOT job_exists() THEN
            DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' уже удалено или не существует.');
            RETURN;
        END IF;

        DBMS_SCHEDULER.DROP_JOB(
            job_name => c_job_name,
            force    => TRUE
        );
        DBMS_OUTPUT.PUT_LINE('Задание ' || c_job_name || ' полностью отменено и удалено.');
    END cancel_job;

END pkg_archive_scheduler;
/



INSERT INTO users_action (user_id, action)
SELECT user_id, 'Insert' FROM db_users FETCH FIRST 3 ROWS ONLY;
COMMIT;


EXEC pkg_archive_scheduler.create_weekly_job;


EXEC pkg_archive_scheduler.check_job_executed;
EXEC pkg_archive_scheduler.check_job_running;


EXEC pkg_archive_scheduler.run_now;
EXEC pkg_archive_scheduler.check_job_executed;


SELECT * FROM job_log ORDER BY exec_time DESC;

SELECT job_name, status, actual_start_date, run_duration, additional_info
FROM user_scheduler_job_run_details
WHERE job_name = 'ARCHIVE_USERS_SCHED_JOB'
ORDER BY actual_start_date DESC;


EXEC pkg_archive_scheduler.reschedule_job(TRUNC(SYSDATE + 1) + 10.5/24, 'FREQ=DAILY; BYHOUR=10; BYMINUTE=30; BYSECOND=0');



EXEC pkg_archive_scheduler.pause_job;
EXEC pkg_archive_scheduler.resume_job;



ALTER TABLE archive_action READ ONLY;
BEGIN
    pkg_archive_scheduler.run_now;
EXCEPTION
    WHEN OTHERS THEN
        DBMS_OUTPUT.PUT_LINE('Ожидаемая ошибка поймана: ' || SQLERRM);
END;
/


ALTER TABLE archive_action READ WRITE;



SELECT * FROM job_log ORDER BY exec_time DESC;



EXEC pkg_archive_scheduler.cancel_job;



DROP PACKAGE pkg_archive_scheduler;

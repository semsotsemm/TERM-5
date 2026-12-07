GRANT CREATE JOB TO AAR;

CREATE Table db_users(
    user_id number generated always as identity,
    username varchar2(50 char) not null,
    email varchar2(50 char) not null,
    user_password raw(256) not null,
    
    constraint pk_u_user_id primary key (user_id),
    constraint uk_u_email unique(email),
    constraint uk_u_username unique(username)
);



CREATE Table users_action(
    user_id number not null,
    action_time timestamp(3) with time zone default systimestamp,
    action varchar2(10 char),
    
    constraint fk_ua_user_id foreign key (user_id) references db_users(user_id)
);



CREATE TABLE archive_action (
    archive_id number generated always as identity,
    user_id number not null,
    action_time timestamp(3) with time zone default SYSTIMESTAMP,
    action varchar2(10 char),

    constraint pk_aa_archive_id primary key (archive_id),
    constraint fk_aa_user_id foreign key (user_id) references db_users(user_id)
);



CREATE TABLE job_log (
    log_id number generated always as identity,
    job_name varchar2(100 char) not null,
    exec_time timestamp(3) with time zone default SYSTIMESTAMP,
    status varchar2(20 char) not null,
    rows_moved number default 0,
    error_message varchar2(4000 char),

    constraint pk_jl_log_id primary key (log_id)
);



CREATE or REPLACE Function GetRandomWord(word_list in varchar2)
return varchar2
IS 
    word_count number;
    random_number number;
    random_word varchar2(500 char);
BEGIN 
    word_count := regexp_count(word_list, '[^,]+');
    
    if word_count = 0 or word_list is null then
        return null;
    end if;
    
    random_number := trunc(dbms_random.value(1, word_count + 1));
    random_word := regexp_substr(word_list, '[^,]+', 1, random_number);
    return trim(random_word);
END;
/


DECLARE
    users_names varchar2(1000 char) := 'Алексей,Александр,Александра,Анастасия,Андрей,Анна,Антон,Артем,Вадим,Валентина,Валерия,Василий,Виктор,Виктория,Владимир,Владислав,Галина,Дарья,Денис,Дмитрий';
    users_surnames varchar2(1000 char) := 'Алексеевич,Александрович,Анатольевич,Андреевич,Антонович,Артемович,Борисович,Вадимович,Васильевич,Викторович,Владимирович,Геннадьевич,Дмитриевич,Евгеньевич,Иванович,Игоревич,Максимович,Михайлович,Николаевич,Сергеевич';
    users_names_for_email varchar2(1000 char) := 'petrov,ivanov,sidorov,smirnov,kuznetsov,popov,vasiliev,sokolov,mikhailov,novikov,fedorov,morozov,volkov,alekseev,lebedev,semenov,egorov,pavlov,kozlov,stepanov';
    users_lastnames_for_email varchar2(1000 char) := 'alexey,alexander,alexandra,anastasia,andrey,anna,anton,artem,vadim,valentina,valeria,vasily,victor,victoria,vladimir,vladislav,galina,daria,denis,dmitry';
    list_of_actions varchar2(1000 char) := 'Create,Alter,Drop,Truncate,Select,Insert,Update,Delete,Merge,Grant,Revoke,Commit,Rollback,Savepoint,Execute,Compile,Enable,Disable,Validate,Backup';

    random_username varchar2(50 char);
    random_email varchar2(50 char);
    random_action varchar2(20 char);
    random_user_id number;
BEGIN
    for i in 1..10 loop
        random_username := GetRandomWord(users_names) || ' ' || GetRandomWord(users_surnames);
        random_email := GetRandomWord(users_lastnames_for_email) || '_' || GetRandomWord(users_names_for_email) || '@gmail.com';
        
        INSERT into db_users(username, email, user_password)
            values(random_username, random_email, standard_hash(random_username, 'SHA256'));
    end loop;
    commit;
    
    
    for i in 1..100 loop
        random_action := GetRandomWord(list_of_actions);
        random_user_id := trunc(dbms_random.value(1, 11));
        
        INSERT into users_action(user_id, action)
            values(random_user_id, random_action);
    end loop;
    commit;
END;
/



SELECT username as "Имя пользователя", email as "Email", user_password as "Пароль(SHA256)", action as "Действие", action_time as "Время совершения"
    FROM users_action ua inner join db_users dbu
    on ua.user_id = dbu.user_id;



DROP Table db_users purge;
DROP Table users_action purge;
DROP Table archive_action purge;
DROP Function GetRandomWord;
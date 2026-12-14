CREATE TABLE T_RANGE_EXCHANGE (
    id          NUMBER NOT NULL,
    description VARCHAR2(100),
    created_at  DATE DEFAULT SYSDATE
);



INSERT INTO T_RANGE_EXCHANGE (id, description)
    VALUES (7777, 'Пришла из обычной таблицы');
    COMMIT;



SELECT object_name, subobject_name, object_type, data_object_id
    FROM user_objects
    WHERE (object_name = 'T_RANGE' AND subobject_name = 'P_MID') OR object_name = 'T_RANGE_EXCHANGE';




SELECT * 
    FROM T_RANGE PARTITION (p_mid);
SELECT * 
    FROM T_RANGE_EXCHANGE;



ALTER TABLE T_RANGE
    EXCHANGE PARTITION p_mid
    WITH TABLE T_RANGE_EXCHANGE
    WITH VALIDATION;



SELECT object_name, subobject_name, object_type, data_object_id
    FROM user_objects
    WHERE (object_name = 'T_RANGE' AND subobject_name = 'P_MID') OR object_name = 'T_RANGE_EXCHANGE';



SELECT *
    FROM T_RANGE PARTITION (p_mid);
SELECT * 
    FROM T_RANGE_EXCHANGE;




DROP TABLE T_RANGE_EXCHANGE PURGE;
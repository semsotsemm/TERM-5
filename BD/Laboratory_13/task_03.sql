CREATE TABLE T_HASH (
    id          NUMBER NOT NULL,
    code        VARCHAR2(50) NOT NULL,
    description VARCHAR2(100)
) PARTITION BY HASH (code) (
    PARTITION p_hash_1,
    PARTITION p_hash_2,
    PARTITION p_hash_3,
    PARTITION p_hash_4
);

INSERT INTO T_HASH VALUES (1, 'alpha',   'Запись 1');
INSERT INTO T_HASH VALUES (2, 'beta',    'Запись 2');
INSERT INTO T_HASH VALUES (3, 'gamma',   'Запись 3');
INSERT INTO T_HASH VALUES (4, 'delta',   'Запись 4');
INSERT INTO T_HASH VALUES (5, 'epsilon', 'Запись 5');
INSERT INTO T_HASH VALUES (6, 'zeta',    'Запись 6');
COMMIT;


SELECT t.id, t.code, o.subobject_name AS partition_name
    FROM T_HASH t
    JOIN user_objects o
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid);    


DROP TABLE T_HASH PURGE;
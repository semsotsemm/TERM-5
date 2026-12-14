ALTER TABLE T_RANGE ENABLE ROW MOVEMENT;
ALTER TABLE T_INTERVAL ENABLE ROW MOVEMENT;
ALTER TABLE T_HASH ENABLE ROW MOVEMENT;
ALTER TABLE T_LIST ENABLE ROW MOVEMENT;


SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.description
    FROM T_RANGE t
    JOIN user_objects o
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 100;


UPDATE T_RANGE
    SET id = 55000
    WHERE id = 100;
    COMMIT;


SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.description
    FROM T_RANGE t
    JOIN user_objects o
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 55000;




SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.event_date
    FROM T_INTERVAL t
    JOIN user_objects o 
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 1;


UPDATE T_INTERVAL
    SET event_date = TO_DATE('2025-05-15', 'YYYY-MM-DD')
    WHERE id = 1;
    COMMIT;


SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.event_date
    FROM T_INTERVAL t
    JOIN user_objects o 
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 1;




SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.code
    FROM T_HASH t
    JOIN user_objects o 
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 1;


UPDATE T_HASH
    SET code = 'moved_key_999'
    WHERE id = 1;
    COMMIT;


SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.code
    FROM T_HASH t
    JOIN user_objects o 
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 1;




SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.region_code
    FROM T_LIST t
    JOIN user_objects o 
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 1;


UPDATE T_LIST
    SET region_code = 'JP'
    WHERE id = 1;
    COMMIT;


SELECT t.rowid, o.subobject_name AS partition_name, t.id, t.region_code
    FROM T_LIST t
    JOIN user_objects o ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid)
    WHERE t.id = 1;
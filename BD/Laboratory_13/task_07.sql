SELECT partition_name, high_value, partition_position
    FROM user_tab_partitions
    WHERE table_name = 'T_RANGE';


SELECT o.subobject_name AS partition_name, t.id, t.description
    FROM T_RANGE t
    JOIN user_objects o
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid);


ALTER TABLE T_RANGE
    MERGE PARTITIONS p_mid, p_high
    INTO PARTITION p_mid_high;


SELECT partition_name, high_value, partition_position
    FROM user_tab_partitions
    WHERE table_name = 'T_RANGE';


SELECT o.subobject_name AS partition_name, DBMS_ROWID.ROWID_OBJECT(t.rowid) AS data_object_id, t.id, t.description
    FROM T_RANGE t
    JOIN user_objects o
    ON o.data_object_id = DBMS_ROWID.ROWID_OBJECT(t.rowid);


SELECT * 
    FROM T_RANGE PARTITION (p_mid_high);
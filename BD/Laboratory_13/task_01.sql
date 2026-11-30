CREATE TABLE T_RANGE (
    id          NUMBER NOT NULL,
    description VARCHAR2(100),
    created_at  DATE DEFAULT SYSDATE
) PARTITION BY RANGE (id) (
        PARTITION p_low  VALUES LESS THAN (1000),
        PARTITION p_mid  VALUES LESS THAN (10000),
        PARTITION p_high VALUES LESS THAN (100000),
        PARTITION p_max  VALUES LESS THAN (MAXVALUE)
    );


INSERT INTO T_RANGE (id, description) VALUES (100,    'p_low');
INSERT INTO T_RANGE (id, description) VALUES (5000,   'p_mid');
INSERT INTO T_RANGE (id, description) VALUES (500000, 'p_max');
COMMIT;

    
SELECT segment_name, partition_name, segment_type, tablespace_name,  bytes, blocks
    FROM user_segments
    WHERE segment_name = 'T_RANGE';
    
    
DROP TABLE T_RANGE PURGE;
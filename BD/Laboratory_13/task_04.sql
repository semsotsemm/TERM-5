CREATE TABLE T_LIST (
    id          NUMBER NOT NULL,
    region_code CHAR(2) NOT NULL,
    description VARCHAR2(100)
) PARTITION BY LIST (region_code) (
    PARTITION p_eu      VALUES ('BY', 'PL', 'DE'),
    PARTITION p_us      VALUES ('US', 'CA'),
    PARTITION p_asia    VALUES ('JP', 'CN'),
    PARTITION p_default VALUES (DEFAULT)
);

INSERT INTO T_LIST VALUES (1, 'BY', 'Попадёт в p_eu');
INSERT INTO T_LIST VALUES (2, 'US', 'Попадёт в p_us');
INSERT INTO T_LIST VALUES (3, 'BR', 'Попадёт в p_default');
COMMIT;


SELECT partition_name, high_value
    FROM user_tab_partitions
    WHERE table_name = 'T_LIST';
    

DROP TABLE T_LIST PURGE;
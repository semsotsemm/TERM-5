const mssql = require('mssql');


const TABLE_PK_MAP = {
    FACULTY: 'FACULTY',
    PULPIT: 'PULPIT',
    TEACHER: 'TEACHER',
    SUBJECT: 'SUBJECT'
};


class DbClient{
    constructor(config)
    {
        this.connection_config = config;
        this.connection_pool = null;
    }


    async CreateConnectionPool()
    {
        this.connection_pool = await new mssql.ConnectionPool(this.connection_config).connect();
    }


    async IsTableExists(table_name)
    {
        const check_exists = await this.connection_pool.request().input("table", mssql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");
        return check_exists.recordset[0].is_exists !== 0
    }

    async IsDataExists(table_name, checking_data_pk)
    {
        const result = await this.connection_pool.request().input("pk", mssql.NVarChar, checking_data_pk).query(`SELECT count(*) as cnt FROM [${table_name}] WHERE [${TABLE_PK_MAP[table_name.toUpperCase()]}] = @pk`);
        return result.recordset[0].cnt > 0;
    }

    async GetData(table_name, filter_object)
    {
        const normalized_table_name = table_name.toUpperCase();
        if(!await this.IsTableExists(normalized_table_name))
        {
            throw new Error("Table not exists");
        }

        if (!filter_object)
        {
            const result = await this.connection_pool.request().query(`SELECT * FROM ${normalized_table_name}`);
            return result.recordset;
        }

        const result = await this.connection_pool.request().input("filter", mssql.NVarChar, filter_object).query(`SELECT * FROM ${normalized_table_name} WHERE [${TABLE_PK_MAP[normalized_table_name]}] = @filter`);
        return result.recordset;
    }


    async InsertOrUpdateTable(table_name, new_data)
    {
        const normalized_table_name = table_name.toUpperCase();
        const primary_key = TABLE_PK_MAP[normalized_table_name];
        if(!await this.IsTableExists(normalized_table_name) || !primary_key)
        {
            throw new Error("Table not exists");
        }


        const keys = Object.keys(new_data);
        const request = this.connection_pool.request();
        for (const [key, value] of Object.entries(new_data)) {
            request.input(key, mssql.NVarChar, value);
        }
        if(await this.IsDataExists(normalized_table_name, new_data[primary_key]))
        {
            const updating_keys = keys.filter(key => key !== primary_key);
            const updating_line = updating_keys.map(key => `[${key}] = @${key}`).join(", ");

            await request.query(`UPDATE [${normalized_table_name}] SET ${updating_line} WHERE [${primary_key}] = @${primary_key}`);
            return { ...new_data, operation: "Update" };
        }
        else
        {
            const keys_for_insert = keys.map(key => `[${key}]`).join(", ");
            const params_for_insert = keys.map(key => `@${key}`).join(", ");

            await request.query(`INSERT INTO [${normalized_table_name}] (${keys_for_insert}) VALUES (${params_for_insert})`);
            return { ...new_data, operation: "Insert" };
        }
    }

    async GetSubjectsByFaculty(faculty)
    {
        const query_request = `
            SELECT subj.SUBJECT, subj.SUBJECT_NAME, subj.PULPIT
                FROM FACULTY fac
                    JOIN PULPIT pul on fac.FACULTY = pul.FACULTY
                    JOIN SUBJECT subj on subj.PULPIT = pul.PULPIT
                WHERE fac.FACULTY = @faculty
        `;
        const result = await this.connection_pool.request().input("faculty", mssql.NVarChar, faculty).query(query_request);
        return result.recordset;
    }


    async GetTeachersByFaculty(faculty)
    {
        const query_request = `
            SELECT tch.TEACHER, tch.TEACHER_NAME, tch.PULPIT
                FROM FACULTY fac
                    JOIN PULPIT pul on fac.FACULTY = pul.FACULTY
                    JOIN TEACHER tch on tch.PULPIT = pul.PULPIT
                WHERE fac.FACULTY = @faculty
        `;
        const result = await this.connection_pool.request().input("faculty", mssql.NVarChar, faculty).query(query_request);
        return result.recordset;
    }


    async DeleteFromTable(table_name, pk_value)
    {
        const normalized_table_name = table_name.toUpperCase();
        if(!await this.IsTableExists(normalized_table_name))
        {
            throw new Error("Table not exists");
        }

        const primary_key = TABLE_PK_MAP[normalized_table_name];
        const query_request = `
            DELETE FROM [${normalized_table_name}]
                WHERE [${primary_key}] = @pk_val
        `;

        const result = await this.connection_pool.request().input("pk_val", mssql.NVarChar, pk_value).query(query_request);
        return result.rowsAffected[0] > 0;
    }
}

module.exports = DbClient;
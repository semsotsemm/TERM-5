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


    async GetData(table_name, filter_object)
    {
        const normalized_table_name = table_name.toUpperCase();
        const check_exists = await this.connection_pool.request().input("table", mssql.NVarChar, `dbo.${normalized_table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");
        if(check_exists.recordset[0].is_exists === 0)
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


    async UpdateData(table_name, new_data)
    {
        const check = await this.connection_pool.request().input("table",  mssql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists)");
        if(check.recordset[0].is_exists === 0)
        {
            return {error: "Table not exists"}
        }
    }


}

module.exports = DbClient;
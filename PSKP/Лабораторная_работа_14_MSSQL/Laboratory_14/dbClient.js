const sql = require("mssql");


class DbClient {
    constructor(config)
    {
        this.connection_config = config;
        this.connection_pool = null;
    }

    async CreatePool()
    {
        this.connection_pool = await new sql.ConnectionPool(this.connection_config).connect();
    }

    async ExecuteRequest(sql_request)
    {
        const result = await this.connection_pool.request().query(sql_request);
        return result.recordset;
    }

    async ClosePool()
    {
        if (this.connection_pool)
        {
            await this.connection_pool.close();
        }
    }

    async GetDataFromTable(table_name)
    {
        const check = await this.connection_pool.request().input("table", sql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");
        if (check.recordset[0].is_exists === 1)
        {
            const result = await this.connection_pool.request().query(`SELECT * FROM ${table_name}`);
            return result.recordset;
        }
        else
        {
            return {error: "Table not exists"};
        }
    }

    async InsertDataIntoTable(table_name, data)
    {

    }
}


module.exports = DbClient;
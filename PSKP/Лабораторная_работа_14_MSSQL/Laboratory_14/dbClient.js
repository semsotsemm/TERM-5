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
        const check = await this.connection_pool.request().input("table", sql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");
        if (check.recordset[0].is_exists === 1)
        {
            const keys = Object.keys(data);
            if (keys.length === 0)
            {
                return {error: "Object is empty"}
            }
            else
            {
                const request = this.connection_pool.request();

                const columns = keys.map((key) => `[${key}]`).join(", ");
                const params = keys.map((key, index) => {
                    const paramName = `val_${index}`;
                    request.input(paramName, data[key]);
                    return `@${paramName}`;
                }).join(",");

                const result = await request.query(`INSERT INTO ${table_name} (${columns}) OUTPUT INSERTED.* VALUES (${params})`);
                return result.recordset[0];
            }
        }
        else
        {
            return {error: "Table not exists"};
        }
    }

    async UpdateDataIntoTable(table_name, data)
    {
        const check = await this.connection_pool.request().input("table", sql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");

        if (check.recordset[0].is_exists !== 1)
        {
            return {error: "Table not exists"};
        }

        const keys = Object.keys(data);
        const pk_key = keys.find((key) => key.toUpperCase() === table_name.toUpperCase());
        const update_keys = keys.filter((key) => key !== pk_key);

        if (!pk_key || !data[pk_key] || update_keys.length === 0)
        {
            return {error: "Invalid data"};
        }

        const request = this.connection_pool.request();

        const set_clause = update_keys.map((key, index) => {
            const param_name = `val_${index}`;
            request.input(param_name, data[key]);
            return `[${key}] = @${param_name}`;
        }).join(", ");

        request.input("pk_val", data[pk_key]);

        const result = await request.query(
            `UPDATE [${table_name}] SET ${set_clause} OUTPUT INSERTED.* WHERE [${pk_key}] = @pk_val`
        );

        if (result.rowsAffected[0] === 0)
        {
            return {error: "Data not found"};
        }

        return result.recordset[0];
    }

    async DeleteDataFromTable(table_name, id)
    {
        const check = await this.connection_pool.request().input("table", sql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");

        if (check.recordset[0].is_exists !== 1)
        {
            return {error: "Table not exists"};
        }

        if (!id || String(id).trim() === "")
        {
            return {error: "Invalid id"};
        }

        const result = await this.connection_pool
            .request()
            .input("pk_val", id)
            .query(`DELETE FROM [${table_name}] OUTPUT DELETED.* WHERE [${table_name}] = @pk_val`);

        if (result.rowsAffected[0] === 0)
        {
            return {error: "Data not found"};
        }

        return result.recordset[0];
    }

    async GetDataById(table_name, id)
    {
        const check = await this.connection_pool.request().input("table", sql.NVarChar, `dbo.${table_name}`).query("SELECT CASE WHEN OBJECT_ID(@table, N'U') IS NOT NULL THEN 1 ELSE 0 END AS is_exists");

        if (check.recordset[0].is_exists !== 1)
        {
            return {error: "Table not exists"};
        }

        const result = await this.connection_pool.request().input("pk_val", id).query(`SELECT * FROM [${table_name}] WHERE [${table_name}] = @pk_val`);

        if (result.recordset.length === 0)
        {
            return {error: "Data not found"};
        }

        return result.recordset[0];
    }
}


module.exports = DbClient;
class DbcClient
{
    constructor(config)
    {
        this.connection_config = config;
        this.connection_pool = null;
    }

    async AddNewObject(table_name, new_object)
    {
        return true;
    }

    async UpdateObject()
    {
        return true;
    }

    async DeleteObject()
    {
        return true;
    }
}
const { MongoClient } = require("mongodb");


class DbClient {
    constructor(config)
    {
        this.connection_config = config;
        this.client = null;
        this.db = null;
    }

    async Connect()
    {
        this.client = new MongoClient(this.connection_config.uri);
        await this.client.connect();
        this.db = this.client.db(this.connection_config.database);
    }

    async CollectionExists(collection_name)
    {
        const collections = await this.db.listCollections({ name: collection_name }).toArray();
        return collections.length > 0;
    }

    async GetDataFromCollection(collection_name)
    {
        const is_exists = await this.CollectionExists(collection_name);
        if (is_exists)
        {
            const result = await this.db.collection(collection_name).find({}).toArray();
            return result;
        }
        else
        {
            return { error: "Collection not exists" };
        }
    }

    async GetDataById(collection_name, id)
    {
        const is_exists = await this.CollectionExists(collection_name);
        if (!is_exists)
        {
            return { error: "Collection not exists" };
        }

        if (!id || String(id).trim() === "")
        {
            return { error: "Invalid id" };
        }

        const result = await this.db.collection(collection_name).findOne({ [collection_name]: id });
        if (!result)
        {
            return { error: "Data not found" };
        }

        return result;
    }

    async InsertDataIntoCollection(collection_name, data)
    {
        const is_exists = await this.CollectionExists(collection_name);
        if (!is_exists)
        {
            return { error: "Collection not exists" };
        }

        if (!data || typeof data !== "object" || Array.isArray(data) || Object.keys(data).length === 0)
        {
            return { error: "Object is empty" };
        }

        const pk_value = data[collection_name];
        if (!pk_value || String(pk_value).trim() === "")
        {
            return { error: `Field '${collection_name}' is required` };
        }

        const existing = await this.db.collection(collection_name).findOne({ [collection_name]: pk_value });
        if (existing)
        {
            return { error: "Record already exists" };
        }

        const result = await this.db.collection(collection_name).insertOne(data);
        const inserted = await this.db.collection(collection_name).findOne({ _id: result.insertedId });
        return inserted;
    }

    async UpdateDataInCollection(collection_name, data)
    {
        const is_exists = await this.CollectionExists(collection_name);
        if (!is_exists)
        {
            return { error: "Collection not exists" };
        }

        if (!data || typeof data !== "object" || Array.isArray(data))
        {
            return { error: "Invalid data" };
        }

        const keys = Object.keys(data);
        const pk_key = keys.find((key) => key.toLowerCase() === collection_name.toLowerCase());
        const update_keys = keys.filter((key) => key !== pk_key && key !== "_id");

        if (!pk_key || !data[pk_key] || update_keys.length === 0)
        {
            return { error: "Invalid data" };
        }

        const update_fields = {};
        for (const key of update_keys)
        {
            update_fields[key] = data[key];
        }

        const updated = await this.db.collection(collection_name).findOneAndUpdate(
            { [collection_name]: data[pk_key] },
            { $set: update_fields },
            { returnDocument: "after" }
        );

        if (!updated)
        {
            return { error: "Data not found" };
        }

        return updated;
    }

    async DeleteDataFromCollection(collection_name, id)
    {
        const is_exists = await this.CollectionExists(collection_name);
        if (!is_exists)
        {
            return { error: "Collection not exists" };
        }

        if (!id || String(id).trim() === "")
        {
            return { error: "Invalid id" };
        }

        const deleted = await this.db.collection(collection_name).findOneAndDelete({ [collection_name]: id });
        if (!deleted)
        {
            return { error: "Data not found" };
        }

        return deleted;
    }
}


module.exports = DbClient;

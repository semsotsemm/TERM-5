const resolvers = {
    async getFaculties({faculty}, db_client)
    {
        if (!db_client)
        {
            throw new Error("Missing context");
        }
        return await db_client.GetData("FACULTY", faculty);
    },

    async getTeachers({teacher}, db_client)
    {
        if (!db_client)
        {
            throw new Error("Missing context");
        }
        return await db_client.GetData("TEACHER", teacher);
    },

    async getPulpits({pulpit}, db_client)
    {
        if (!db_client)
        {
            throw new Error("Missing context");
        }
        return await db_client.GetData("PULPIT", pulpit);
    },

    async getSubjects({subject}, db_client)
    {
        if (!db_client)
        {
            throw new Error("Missing context");
        }
        return await db_client.GetData("SUBJECT", subject);
    }
}

module.exports = resolvers;
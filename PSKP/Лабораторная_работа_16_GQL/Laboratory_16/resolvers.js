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
        },

        async setFaculty({new_faculty}, db_client)
        {
            if (!new_faculty)
            {
                throw new Error("Missing new data.");
            }
            if (!db_client)
            {
                throw new Error("Missing context.");
            }
            return await db_client.InsertOrUpdateTable("FACULTY", new_faculty);
        },

        async setTeacher({new_teacher}, db_client)
        {
            if (!new_teacher)
            {
                throw new Error("Missing new data.");
            }
            if (!db_client)
            {
                throw new Error("Missing context.");
            }
            return await db_client.InsertOrUpdateTable("TEACHER", new_teacher);
        },

        async setSubject({new_subject}, db_client)
        {
            if (!new_subject)
            {
                throw new Error("Missing new data.");
            }
            if (!db_client)
            {
                throw new Error("Missing context.");
            }
            return await db_client.InsertOrUpdateTable("SUBJECT", new_subject);
        },

        async setPulpit({new_pulpit}, db_client)
        {
            if (!new_pulpit)
            {
                throw new Error("Missing new data.");
            }
            if (!db_client)
            {
                throw new Error("Missing context.");
            }
            return await db_client.InsertOrUpdateTable("PULPIT", new_pulpit);
        },

        async getSubjectsByFaculty({faculty}, db_client)
        {
            if (!db_client)
            {
                throw new Error("Missing context.");
            }
            if(!faculty)
            {
                throw new Error("Faculty is required.");
            }
            return await db_client.GetSubjectsByFaculty(faculty);
        },

        async getTeachersByFaculty({ faculty }, db_client) {
            if (!db_client) {
                throw new Error("Missing context.");
            }
            if (!faculty) {
                throw new Error("Faculty is required.");
            }
            return await db_client.GetTeachersByFaculty(faculty);
        },

        async delFaculty({ faculty }, db_client) {
            if (!db_client) {
                throw new Error("Missing context.");
            }
            if (!faculty) {
                throw new Error("Faculty is required.");
            }
            return await db_client.DeleteFromTable("FACULTY", faculty);
        },

        async delTeacher({ teacher }, db_client) {
            if (!db_client) {
                throw new Error("Missing context.");
            }
            if (!teacher) {
                throw new Error("Faculty is required.");
            }
            return await db_client.DeleteFromTable("TEACHER", teacher);
        },

        async delPulpit({ pulpit }, db_client) {
            if (!db_client) {
                throw new Error("Missing context.");
            }
            if (!pulpit) {
                throw new Error("Faculty is required.");
            }
            return await db_client.DeleteFromTable("PULPIT", pulpit);
        },

        async delSubject({ subject }, db_client) {
            if (!db_client) {
                throw new Error("Missing context.");
            }
            if (!subject) {
                throw new Error("Faculty is required.");
            }
            return await db_client.DeleteFromTable("SUBJECT", subject);
        },

    }

    module.exports = resolvers;
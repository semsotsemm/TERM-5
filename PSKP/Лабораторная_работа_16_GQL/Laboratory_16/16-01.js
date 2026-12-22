const http = require("http");
const DbClient = require("./DbClient");
const { graphql } = require("graphql");
const resolvers = require("./resolvers");
const schema = require("./schema");


const  PORT = 3000;
const DB_CONFIG = {
    server: "localhost",
    port: 1433,
    database: "AAR",
    user: "student",
    password : "fitfit",
    pool: {
        max: 10,
        min: 0,
        idleTimeoutMillis:10000,
    },
    options: {
        encrypt: true,
        trustServerCertificate: true
    }
};
const db_client = new DbClient(DB_CONFIG);


const server = http.createServer(async (req, res) => {
    if(req.method !== 'POST')
    {
        res.statusCode = 405;
        res.setHeader('Content-Type', 'text/plain; charset=utf-8');
        res.end("Ресурс поддерживает только POST запросы.");
        return;
    }


    let body = "";

    req.on("data", (chunk) => {
        body += chunk;
    });
    req.on("end", async () => {
        res.setHeader("Content-Type", "application/json; charset=utf-8");

        try
        {
            const {query, variables} = JSON.parse(body || "{}");
            if(!query)
            {
                res.statusCode = 400;
                res.end(JSON.stringify({ error: "Query value is required" }));
                return;
            }

            const result = await graphql({
                schema,
                source: query,
                rootValue: resolvers,
                contextValue: db_client,
                variableValues: variables
            });

            res.statusCode = 200;
            res.end(JSON.stringify(result));
        }
        catch(error)
        {
            res.statusCode = 500;
            res.end(JSON.stringify({error: error.message}));
        }
    });
});


async function StartServer()
{
    await db_client.CreateConnectionPool();
    server.listen(PORT, () => {
        console.log(`Сервер запущен по адресу: http://localhost:${PORT}`);
    });
}

StartServer().catch(console.error);
const http = require("http");
const DbClient = require("./dbClient");
const path = require("path");
const fs = require("fs");


const connection_config = {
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


const PORT = 3000;
const CURRENT_DIR = __dirname;
const db_client = new DbClient(connection_config);
const endpoint_table_map = new Map([
    ["/api/faculties", "FACULTY"],
    ["/api/pulpits", "PULPIT"],
    ["/api/subjects", "SUBJECT"],
    ["/api/auditoriumstypes", "AUDITORIUM_TYPE"],
    ["/api/auditoriums", "AUDITORIUM"],
    ["/api/teachers", "TEACHER"],
]);
const STATIC_DIR_PATH = path.join(CURRENT_DIR, "static");


const server = http.createServer(async (req, res) => {
    switch(req.method)
    {
        case "GET":
        {
            const parsed_url = new URL(req.url, `http://${req.headers.host}`);
            const last_slash = parsed_url.pathname.lastIndexOf("/");
            const base_endpoint = parsed_url.pathname.slice(0, last_slash);
            const raw_id = parsed_url.pathname.slice(last_slash + 1);

            if (parsed_url.pathname === "/")
            {
                fs.readFile(path.join(STATIC_DIR_PATH, "index.html"), (error, data) => {
                    if (error)
                    {
                        res.statusCode = 500;
                        res.setHeader("Content-Type", "text/plain; charset=utf-8");
                        res.end("Ошибка чтения файла");
                    }
                    else
                    {
                        res.statusCode = 200;
                        res.setHeader("Content-Type", "text/html; charset=utf-8");
                        res.end(data);
                    }
                });
            }
            else if (endpoint_table_map.has(parsed_url.pathname))
            {
                try
                {
                    const request_result = await db_client.GetDataFromTable(endpoint_table_map.get(parsed_url.pathname));
                    res.statusCode = request_result.error ? 400 : 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(request_result));
                }
                catch(exception)
                {
                    res.statusCode = 400;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify({ error: exception.message }));
                }
            }
            else if (endpoint_table_map.has(base_endpoint) && raw_id)
            {
                try
                {
                    const id = decodeURIComponent(raw_id);
                    const record = await db_client.GetDataById(endpoint_table_map.get(base_endpoint), id);
                    res.statusCode = record.error ? 404 : 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(record));
                }
                catch(exception)
                {
                    res.statusCode = 400;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify({ error: exception.message }));
                }
            }
            else
            {
                res.statusCode = 404;
                res.setHeader("Content-Type", "text/plain; charset=utf-8");
                res.end("Page Not Found");
            }
            break;
        }
        case "POST":
        {
            if(endpoint_table_map.has(req.url))
            {
                let body = "";

                req.on("data", (chunk) => {
                    body += chunk.toString();
                });

                req.on("end", async () => {
                    try
                    {
                        const data = JSON.parse(body);
                        const inserted = await db_client.InsertDataIntoTable(endpoint_table_map.get(req.url), data);

                        res.statusCode = inserted.error ? 400 : 200;
                        res.setHeader("Content-Type", "application/json; charset=utf-8");
                        res.end(JSON.stringify(inserted));
                    }
                    catch(exception)
                    {
                        res.statusCode = 400;
                        res.setHeader("Content-Type", "application/json; charset=utf-8");
                        res.end(JSON.stringify({ error: exception.message }));
                    }
                });
            }
            else
            {
                res.statusCode = 404;
                res.setHeader('Content-Type', 'text/plain; charset=utf-8');
                res.end("Page Not Found");
            }
            break;
        }
        case "PUT":
        {
            if (endpoint_table_map.has(req.url))
            {
                let body = "";

                req.on("data", (chunk) => {
                    body += chunk.toString();
                });

                req.on("end", async () => {
                    try
                    {
                        const data = JSON.parse(body);
                        const updated = await db_client.UpdateDataIntoTable(endpoint_table_map.get(req.url), data);

                        res.statusCode = updated.error ? 400 : 200;
                        res.setHeader("Content-Type", "application/json; charset=utf-8");
                        res.end(JSON.stringify(updated));
                    }
                    catch(exception)
                    {
                        res.statusCode = 400;
                        res.setHeader("Content-Type", "application/json; charset=utf-8");
                        res.end(JSON.stringify({ error: exception.message }));
                    }
                });
            }
            else
            {
                res.statusCode = 404;
                res.setHeader("Content-Type", "text/plain; charset=utf-8");
                res.end("Page Not Found");
            }
            break;
        }
        case "DELETE":
        {
            const parsed_url = new URL(req.url, `http://${req.headers.host}`);
            const last_slash = parsed_url.pathname.lastIndexOf("/");
            const base_endpoint = parsed_url.pathname.slice(0, last_slash);
            const raw_id = parsed_url.pathname.slice(last_slash + 1);

            if (endpoint_table_map.has(base_endpoint))
            {
                try
                {
                    const id = decodeURIComponent(raw_id);
                    const deleted = await db_client.DeleteDataFromTable(endpoint_table_map.get(base_endpoint), id);

                    res.statusCode = deleted.error ? 400 : 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(deleted));
                }
                catch(exception)
                {
                    res.statusCode = 400;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify({ error: exception.message }));
                }
            }
            else
            {
                res.statusCode = 404;
                res.setHeader("Content-Type", "text/plain; charset=utf-8");
                res.end("Page Not Found");
            }
            break;
        }
        default:
        {
            res.statusCode = 405;
            res.setHeader('Content-Type', 'text/plain; charset=utf-8');
            res.end("Method not allowed");
        }
    }
});


async function StartServer()
{
    await db_client.CreatePool();

    server.listen(PORT, () => {
        console.log(`Сервер запушен и работает по адресу: http://localhost:${PORT}`);
    });
}

StartServer().catch(console.error);
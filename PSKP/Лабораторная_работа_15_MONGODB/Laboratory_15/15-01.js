const http = require("http");
const DbClient = require("./dbClient");


const connection_config = {
    uri: "mongodb+srv://student:fitfit123@cluster0.cqh9hjg.mongodb.net/?retryWrites=true&w=majority",
    database: "BSTU"
};


const PORT = 3000;
const db_client = new DbClient(connection_config);
const endpoint_collection_map = new Map([
    ["/api/faculties", "faculty"],
    ["/api/pulpits", "pulpit"]
]);


function SendJson(res, status_code, payload)
{
    res.statusCode = status_code;
    res.setHeader("Content-Type", "application/json; charset=utf-8");
    res.end(JSON.stringify(payload));
}


const server = http.createServer(async (req, res) => {
    const parsed_url = new URL(req.url, `http://${req.headers.host || `localhost:${PORT}`}`);
    const pathname = parsed_url.pathname;

    switch (req.method)
    {
        case "GET":
        {
            const last_slash = pathname.lastIndexOf("/");
            const base_endpoint = pathname.slice(0, last_slash);
            const raw_id = pathname.slice(last_slash + 1);

            if (endpoint_collection_map.has(pathname))
            {
                try
                {
                    const request_result = await db_client.GetDataFromCollection(endpoint_collection_map.get(pathname));
                    SendJson(res, request_result.error ? 404 : 200, request_result);
                }
                catch (exception)
                {
                    SendJson(res, 500, { error: exception.message });
                }
            }
            else if (endpoint_collection_map.has(base_endpoint) && raw_id)
            {
                try
                {
                    const id = decodeURIComponent(raw_id);
                    const record = await db_client.GetDataById(endpoint_collection_map.get(base_endpoint), id);
                    SendJson(res, record.error ? 404 : 200, record);
                }
                catch (exception)
                {
                    SendJson(res, 400, { error: exception.message });
                }
            }
            else
            {
                SendJson(res, 404, { error: "Page Not Found" });
            }
            break;
        }
        case "POST":
        {
            if (endpoint_collection_map.has(pathname))
            {
                let body = "";

                req.on("data", (chunk) => {
                    body += chunk.toString();
                });

                req.on("end", async () => {
                    try
                    {
                        const data = JSON.parse(body);
                        const inserted = await db_client.InsertDataIntoCollection(endpoint_collection_map.get(pathname), data);
                        SendJson(res, inserted.error ? 400 : 200, inserted);
                    }
                    catch (exception)
                    {
                        SendJson(res, 400, { error: exception.message });
                    }
                });
            }
            else
            {
                SendJson(res, 404, { error: "Page Not Found" });
            }
            break;
        }
        case "PUT":
        {
            if (endpoint_collection_map.has(pathname))
            {
                let body = "";

                req.on("data", (chunk) => {
                    body += chunk.toString();
                });

                req.on("end", async () => {
                    try
                    {
                        const data = JSON.parse(body);
                        const updated = await db_client.UpdateDataInCollection(endpoint_collection_map.get(pathname), data);
                        const status_code = updated.error === "Data not found" ? 404 : (updated.error ? 400 : 200);
                        SendJson(res, status_code, updated);
                    }
                    catch (exception)
                    {
                        SendJson(res, 400, { error: exception.message });
                    }
                });
            }
            else
            {
                SendJson(res, 404, { error: "Page Not Found" });
            }
            break;
        }
        case "DELETE":
        {
            const last_slash = pathname.lastIndexOf("/");
            const base_endpoint = pathname.slice(0, last_slash);
            const raw_id = pathname.slice(last_slash + 1);

            if (endpoint_collection_map.has(base_endpoint) && raw_id)
            {
                try
                {
                    const id = decodeURIComponent(raw_id);
                    const deleted = await db_client.DeleteDataFromCollection(endpoint_collection_map.get(base_endpoint), id);
                    const status_code = deleted.error === "Data not found" ? 404 : (deleted.error ? 400 : 200);
                    SendJson(res, status_code, deleted);
                }
                catch (exception)
                {
                    SendJson(res, 400, { error: exception.message });
                }
            }
            else
            {
                SendJson(res, 404, { error: "Page Not Found" });
            }
            break;
        }
        default:
        {
            SendJson(res, 405, { error: "Method not allowed" });
        }
    }
});


async function StartServer()
{
    await db_client.Connect();

    server.listen(PORT, () => {
        console.log(`Сервер запущен и работает по адресу: http://localhost:${PORT}`);
    });
}

if (require.main === module) {
    StartServer().catch((error) => {
        console.error(error);
        process.exit(1);
    });
}
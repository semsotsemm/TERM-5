const http = require("http");
const DbClient = require("./DbClient");
const path = require("path");
const fs = require("fs");
const url = require("url");


const connection_config = {
    server: "localhost",
    port: 1433,
    database: "AAR",
    user: "student",
    password : "fitfit",
    pool: {
        max: 10,
        min: 0,
        idleTimeoutMillis:3000,
    },
    options: {
        encrypt: true,
        trustServerCertificate: true
    }
};


const PORT = 3000;
const CURRENT_DIR = __dirname;
const db_client = new DbClient(connection_config);


const server = http.createServer(async (req, res) => {
    switch(req.method)
    {
        case "GET":
        {
            switch (req.url)
            {
                case "/":
                {
                    const file_path = path.join(CURRENT_DIR, "static", "index.html");
                    fs.readFile(file_path, (error, data) => {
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
                    })
                    break;
                }

                case "/api/faculties":
                {
                    const faculties = await db_client.GetDataFromTable("FACULTY");
                    res.statusCode = 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(faculties));
                    break;
                }

                case "/api/pulpits":
                {
                    const faculties = await db_client.GetDataFromTable("PULPIT");
                    res.statusCode = 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(faculties));
                    break;
                }

                case "/api/subjects":
                {
                    const faculties = await db_client.GetDataFromTable("SUBJECT");
                    res.statusCode = 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(faculties));
                    break;
                }

                case "/api/auditoriumstypes":
                {
                    const faculties = await db_client.GetDataFromTable("AUDITORIUM_TYPE");
                    res.statusCode = 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(faculties));
                    break;
                }

                case "/api/auditorims":
                {
                    const faculties = await db_client.GetDataFromTable("AUDITORIUM");
                    res.statusCode = 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(faculties));
                    break;
                }

                case "/api/teachers":
                {
                    const faculties = await db_client.GetDataFromTable("TEACHER");
                    res.statusCode = 200;
                    res.setHeader("Content-Type", "application/json; charset=utf-8");
                    res.end(JSON.stringify(faculties));
                    break;
                }

                default:
                {
                    res.statusCode = 404;
                    res.setHeader('Content-Type', 'text/plain; charset=utf-8');
                    res.end("Page Not Found");
                }
            }
            break;
        }
        case "POST":
        {
            switch (req.url)
            {
                case "/":
                {
                    break;
                }
                case "api/faculties":
                {
                    let body = "";

                    req.on("data", (chunk) => {
                        body += chunk.toString();
                    });

                    req.on("end", (chunk) => {
                        try
                        {
                            const data = JSON.parse(body);
                            db_client.InsertDataIntoTable("FACULTY", data);

                        }
                        catch(exception)
                        {
                        }
                    });

                    on.data();
                    on.data("end", () => {
                        db_client.InsertDataIntoTable("FACULTY", data);
                    });
                    break;
                }

                case "api/pulpits":
                {
                    break;
                }

                case "api/subjects":
                {
                    break;
                }

                case "api/auditoriumstypes":
                {
                    break;
                }

                case "api/auditorims":
                {
                    break;
                }
                default:
                {
                    res.statusCode = 404;
                    res.setHeader('Content-Type', 'text/plain; charset=utf-8');
                    res.end("Page Not Found");
                }
            }
            break;
        }
        case "PUT":
        {
            switch (req.url)
            {
                case "/":
                {
                    break;
                }
                case "api/faculties":
                {
                    break;
                }

                case "api/pulpits":
                {
                    break;
                }

                case "api/subjects":
                {
                    break;
                }

                case "api/auditoriumstypes":
                {
                    break;
                }

                case "api/auditorims":
                {
                    break;
                }
                default:
                {
                    res.statusCode = 404;
                    res.setHeader('Content-Type', 'text/plain; charset=utf-8');
                    res.end("Page Not Found");
                }
            }
            break;
        }
        case "DELETE":
        {
            const parsed_url = new URL(req.url, `http://${req.headers.host}`)
            switch (req.url)
            {
                case "/":
                {
                    let body = "";


                    req.on("data", (chunk) => {
                        body += chunk.toString();
                    });
                    req.on("end", () => {
                        const deleting_data = JSON.parse(body);
                        console.log(deleting_data);
                    });

                    break;
                }
                case "api/faculties":
                {
                    const faculty = decodeURIComponent(parsed_url.pathname.slice("/api/faculties/".length));
                    break;
                }

                case "api/pulpits":
                {
                    const pulpit = decodeURIComponent(parsed_url.pathname.slice("/api/pulpits/".length));
                    break;
                }

                case "api/subjects":
                {
                    const subject = decodeURIComponent(parsed_url.pathname.slice("/api/subjects/".length));
                    break;
                }

                case "api/auditoriumstypes":
                {
                    const auditorium_type = decodeURIComponent(parsed_url.pathname.slice("/api/auditoriumstypes/".length));
                    break;
                }

                case "api/auditorims":
                {
                    const auditorium = decodeURIComponent(parsed_url.pathname.slice("/api/auditorims/".length));
                    break;
                }
                default:
                {
                    res.statusCode = 404;
                    res.setHeader('Content-Type', 'text/plain; charset=utf-8');
                    res.end("Page Not Found");
                }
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
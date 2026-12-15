const http = require("http");
const path = require("path");
const fs = require("fs");
const sql = require('mssql/msnodesqlv8');

const config = {
    connectionString: 'Server=localhost;Database=master;Trusted_Connection=Yes;Driver={ODBC Driver 17 for SQL Server};',
};

const pool = await sql.connect(config);
const url = require("url");


const PORT = 3000;
const CURRENT_DIR = __dirname;


const server = http.createServer((req, res) => {
    switch(req.method)
    {
        case "GET":
        {
            switch (req.url)
            {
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


server.listen(PORT, () => {
    console.log(`Сервер запушен и работает по адресу: http://localhost:${PORT}`);
});
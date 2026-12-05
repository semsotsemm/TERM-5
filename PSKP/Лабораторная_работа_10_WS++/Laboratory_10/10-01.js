const http = require("http");
const ws = require("ws");


const HTTP_PORT = 3000;
const WS_PORT = 4000;


const ws_server = new ws.Server({
    port: WS_PORT,
    host: "localhost",
    path: "/wsserver"
});


const server = http.createServer((req, res) => {
    if (req.url === "/start" && req.method === "GET")
    {
        res.statusCode = 200;
        res.setHeader("Content-Type", "text/html; charset=utf-8");
        res.end(`
            <!DOCTYPE html>
            <html lang="ru">
            <head>
                <meta charset="UTF-8">
                <title>10-01</title>
            </head>
            <body>
                <h1>10-01</h1>
                <button onclick="startWS()">startWS</button>
            
                <script>
                    function startWS() {
                        const socket = new WebSocket("ws://localhost:4000/wsserver");
                        
                        
                        let count_of_iteration = 0;
                        let requests_interval = null;
                        
                        socket.onopen = () => {
                            requests_interval = setInterval(() => {
                                count_of_iteration++;
                                socket.send("10-01-client:" + count_of_iteration);
                            }, 3000);
                            
                            setTimeout(() => {
                                clearInterval(requests_interval);
                                socket.close();
                            }, 25000);
                        };
                        
                        
                        socket.onmessage = (event) => {
                            console.log("Сообщение от сервера: ", event.data);
                        };
                    }
                </script>
            </body>
            </html>
        `);
    }
    else
    {
        res.statusCode = 400;
        res.setHeader("Content-Type", "text/plain; charset=utf-8");
        res.end("Разрешен лишь запрос на end-point /start.");
    }
});


ws_server.on("connection", (client_socket) => {
    let max_message_number = 0;
    client_socket.on("message", (message) => {
        console.log(`Сообщение от клиента: ${message}`);
        max_message_number = message.slice(message.indexOf(":") + 1);
    });


    let message_index = 0;
    const send_interval = setInterval(() => {
        message_index++;
        client_socket.send(`10-01-server: ${max_message_number}->${message_index}`);
    }, 5000);


    client_socket.on("close", () => {
        clearInterval(send_interval);
        console.log("Клиент отключился");
    });


    client_socket.on("error", (error) => {
        console.error("Ошибка сокета:", error);
    });
});


server.listen(HTTP_PORT, () => {
    console.log(`Сервер запущен по адресу: http://localhost:${HTTP_PORT}/start`);
});
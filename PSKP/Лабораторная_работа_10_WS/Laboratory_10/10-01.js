const http = require("http");
const ws = require("ws");


const HTTP_PORT = 3000;
const WS_PORT = 4000;


const ws_server = new WebSocket({
    port: WS_PORT,
    host: "localhost",
    path: "/"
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
                        
                        socket.onopen = () => {
                            console.log("Соединение установленно.");
                            socket.send("Запрос");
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
   client_socket.on("message", (message) => {
        concole.log(`Получено от клиента: ${message}`);
   });

   let message_index = 0;
   const send_interval = setInterval(() => {
       message_index++;
       client_socket.send(`Сервер: получено сообщение ${message_index}`);
   }, 5000);

    client_socket.on("close", () => {
        clearInterval(send_interval);
        console.log("Клиент отключился");
    });
});


server.listen(HTTP_PORT => {
    console.log(`Сервер запущен по адресу: http://localhost:${HTTP_PORT}`);
});
const WebSocket = require("ws");


const WS_PORT = 4000;
const wss = new WebSocket.Server({
    port: WS_PORT,
    host: "localhost"
});


let messageCounter = 0;


wss.on("connection", (ws) => {
    ws.on("message", (data) => {
        try
        {
            const parsed = JSON.parse(data.toString());
            console.log("Получено от клиента:", parsed);

            messageCounter += 1;
            const response = {
                server: messageCounter,
                client: parsed.client,
                timestamp: new Date().toISOString()
            };

            ws.send(JSON.stringify(response));
        }
        catch (err)
        {
            console.error("Ошибка разбора JSON:", err.message);
        }
    });

    ws.on("error", (err) => {
        console.error("Ошибка сокета:", err.message);
    });
});

console.log(`WS-сервер запущен на ws://localhost:${WS_PORT}`);
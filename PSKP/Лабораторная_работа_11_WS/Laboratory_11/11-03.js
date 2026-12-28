const WebSocket = require("ws");


const WS_PORT = 4000;
const wss = new WebSocket.Server({
    port: WS_PORT,
    host: "localhost"
});


let messageCounter = 0;

wss.on("connection", (ws) => {
    ws.isAlive = true;

    ws.on("pong", () => {
        ws.isAlive = true;
    });

    ws.on("error", (err) => {
        console.error("Ошибка клиентского сокета:", err.message);
    });
});


const broadcastInterval = setInterval(() => {
    messageCounter += 1;
    const payload = `11-03-server: ${messageCounter}`;

    for (const client of wss.clients)
    {
        if (client.readyState === WebSocket.OPEN)
        {
            client.send(payload);
        }
    }
}, 15000);


const heartbeatInterval = setInterval(() => {
    let aliveCount = 0;

    for (const client of wss.clients)
    {
        if (client.isAlive === false)
        {
            client.terminate();
            continue;
        }

        aliveCount += 1;
        client.isAlive = false;
        client.ping();
    }

    console.log(`Работоспособных соединений: ${aliveCount}`);
}, 5000);


wss.on("close", () => {
    clearInterval(broadcastInterval);
    clearInterval(heartbeatInterval);
});


console.log(`WS-сервер запущен на ws://localhost:${WS_PORT}`);
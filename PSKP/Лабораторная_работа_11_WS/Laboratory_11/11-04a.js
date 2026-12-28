const WebSocket = require("ws");


const clientName = process.argv[2] || "ClientDefault";
const ws = new WebSocket("ws://localhost:4000");


let sendInterval = null;


ws.on("open", () => {
    const sendMessage = () => {
        const payload = {
            client: clientName,
            timestamp: new Date().toISOString()
        };
        ws.send(JSON.stringify(payload));
    };

    sendMessage();
    sendInterval = setInterval(sendMessage, 5000);
});


ws.on("message", (data) => {
    try
    {
        const parsed = JSON.parse(data.toString());
        console.log("Ответ сервера:", parsed);
    }
    catch (err)
    {
        console.error("Ошибка разбора ответа:", err.message);
    }
});

ws.on("close", () => {
    clearInterval(sendInterval);
    console.log("Соединение закрыто");
});

ws.on("error", (err) => {
    console.error("Ошибка подключения:", err.message);
});
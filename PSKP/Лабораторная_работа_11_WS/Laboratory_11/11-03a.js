const WebSocket = require("ws");


const ws = new WebSocket("ws://localhost:4000");


ws.on("open", () => {
    console.log("[Client] Подключён к серверу");
});

ws.on("message", (data) => {
    console.log(`[Client] Получено: ${data.toString()}`);
});

ws.on("ping", () => {
    console.log("[Client] Получен ping от сервера");
});

ws.on("close", () => {
    console.log("[Client] Соединение закрыто");
});

ws.on("error", (error) => {
    console.error("[Client] Ошибка:", error.message);
});
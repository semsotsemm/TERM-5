const rpcWSC = require("rpc-websockets").Client;

const ws = new rpcWSC("ws://localhost:4000");

ws.on("open", () => {
    ws.subscribe("C");
    console.log("[11-06c] Подключён и подписан на событие C");

    ws.on("C", (data) => {
        console.log("[11-06c] Наступило событие C:", data);
    });
});

ws.on("error", (err) => {
    console.error("[11-06c] Ошибка:", err.message);
});
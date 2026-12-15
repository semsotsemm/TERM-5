const rpcWSC = require("rpc-websockets").Client;

const ws = new rpcWSC("ws://localhost:4000");

ws.on("open", () => {
    ws.subscribe("A");
    console.log("[11-06a] Подключён и подписан на событие A");

    ws.on("A", (data) => {
        console.log("[11-06a] Наступило событие A:", data);
    });
});

ws.on("error", (err) => {
    console.error("[11-06a] Ошибка:", err.message);
});
const rpcWSC = require("rpc-websockets").Client;

const ws = new rpcWSC("ws://localhost:4000");

ws.on("open", () => {
    ws.subscribe("B");
    console.log("[11-06b] Подключён и подписан на событие B");

    ws.on("B", (data) => {
        console.log("[11-06b] Наступило событие B:", data);
    });
});

ws.on("error", (err) => {
    console.error("[11-06b] Ошибка:", err.message);
});
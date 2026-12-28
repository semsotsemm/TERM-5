const rpcWSS = require("rpc-websockets").Server;

const server = new rpcWSS({
    port: 4000,
    host: "localhost"
});


server.register("A", (params) => {
    console.log("Получено уведомление A:", params);
}).public();

server.register("B", (params) => {
    console.log("Получено уведомление B:", params);
}).public();

server.register("C", (params) => {
    console.log("Получено уведомление C:", params);
}).public();


console.log("WS-сервер запущен на ws://localhost:4000");
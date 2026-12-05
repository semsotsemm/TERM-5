const readline = require("readline");
const rpcWSS = require("rpc-websockets").Server;


const server = new rpcWSS({
    port: 4000,
    host: "localhost"
});


server.event("A");
server.event("B");
server.event("C");


const rl = readline.createInterface({
    input: process.stdin,
    output: process.stdout
});


rl.on("line", (input) => {
    const cmd = input.trim().toUpperCase();

    if (cmd === "A" || cmd === "B" || cmd === "C")
    {
        server.emit(cmd, {
            event: cmd,
            timestamp: new Date().toISOString()
        });
        console.log(`Сгенерировано событие: ${cmd}`);
    }
    else
    {
        console.log("Введите A, B или C для генерации события");
    }
});


console.log("WS-сервер запущен на ws://localhost:4000");
console.log("Введите A, B или C в консоль и нажмите Enter:");
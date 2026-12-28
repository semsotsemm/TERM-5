const readline = require("readline");
const rpcWSC = require("rpc-websockets").Client;

const ws = new rpcWSC("ws://localhost:4000");

ws.on("open", () => {
    console.log("Подключено к серверу. Введите A, B или C и нажмите Enter:");

    const rl = readline.createInterface({
        input: process.stdin,
        output: process.stdout
    });

    rl.on("line", (input) => {
        const cmd = input.trim().toUpperCase();

        if (cmd === "A" || cmd === "B" || cmd === "C")
        {
            ws.notify(cmd, {
                notification: cmd,
                timestamp: new Date().toISOString()
            });
            console.log(`Отправлено уведомление: ${cmd}`);
        }
        else
        {
            console.log("Введите A, B или C для отправки уведомления");
        }
    });

    ws.on("close", () => {
        rl.close();
        console.log("Соединение закрыто");
    });
});

ws.on("error", (err) => {
    console.error("Ошибка соединения:", err.message);
});
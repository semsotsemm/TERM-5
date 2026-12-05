const fs = require("fs");
const path = require("path");
const WebSocket = require("ws");


const fileName = path.basename(process.argv[2] || "MyFile.txt");
const savePath = path.join(__dirname, fileName);


const ws = new WebSocket(`ws://localhost:4000/?filename=${encodeURIComponent(fileName)}`);


ws.on("open", () => {
    const duplex = WebSocket.createWebSocketStream(ws);
    const writeStream = fs.createWriteStream(savePath);
    duplex.pipe(writeStream);


    writeStream.on("finish", () => {
        console.log(`Файл скачан и сохранён: ${savePath}`);
    });

    writeStream.on("error", (err) => {
        console.error("Ошибка записи файла:", err.message);
    });

    duplex.on("error", (err) => {
        console.error("Ошибка WS-потока:", err.message);
    });
});


ws.on("close", (code, reason) => {
    if (code === 1008) {
        console.error(`Сервер отклонил запрос: ${reason.toString()}`);
    }
});


ws.on("error", (err) => {
    console.error("Ошибка подключения:", err.message);
});
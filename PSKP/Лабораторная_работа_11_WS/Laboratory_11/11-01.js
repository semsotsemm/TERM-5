const fs = require("fs");
const path = require("path");
const WebSocket = require("ws");


const WS_PORT = 4000;
const UPLOAD_DIR = path.join(__dirname, "upload");


fs.mkdirSync(UPLOAD_DIR, { recursive: true });


const ws_server = new WebSocket.Server({
    port: WS_PORT,
    host: "localhost"
});


let fileCounter = 0;


ws_server.on("connection", (ws, req) => {
    const url = new URL(req.url, `http://${req.headers.host}`);
    const rawName = url.searchParams.get("filename") || `file_${++fileCounter}.txt`;
    const fileName = path.basename(rawName);
    const filePath = path.join(UPLOAD_DIR, fileName);


    const duplex = WebSocket.createWebSocketStream(ws);
    const writeStream = fs.createWriteStream(filePath);
    duplex.pipe(writeStream);


    writeStream.on("finish", () => {
        console.log(`Файл сохранён: ${filePath}`);
    });

    writeStream.on("error", (err) => {
        console.error("Ошибка записи файла:", err.message);
    });

    duplex.on("error", (err) => {
        console.error("Ошибка WS-потока:", err.message);
    });
});

console.log(`WS-сервер запущен на ws://localhost:${WS_PORT}`);
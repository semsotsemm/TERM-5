const fs = require("fs");
const path = require("path");
const WebSocket = require("ws");


const WS_PORT = 4000;
const DOWNLOAD_DIR = path.join(__dirname, "download");


fs.mkdirSync(DOWNLOAD_DIR, { recursive: true });


const wss = new WebSocket.Server({
    port: WS_PORT,
    host: "localhost"
});


wss.on("connection", (ws, req) => {
    const url = new URL(req.url, `http://${req.headers.host}`);
    const rawName = url.searchParams.get("filename") || "MyFile.txt";
    const fileName = path.basename(rawName);
    const filePath = path.join(DOWNLOAD_DIR, fileName);

    if (!fs.existsSync(filePath))
    {
        console.error(`Файл не найден: ${filePath}`);
        ws.close(1008, "File not found");
        return;
    }


    const duplex = WebSocket.createWebSocketStream(ws);
    const readStream = fs.createReadStream(filePath);
    readStream.pipe(duplex);


    readStream.on("end", () => {
        console.log(`Файл отправлен клиенту: ${fileName}`);
    });

    readStream.on("error", (err) => {
        console.error("Ошибка чтения файла:", err.message);
    });

    duplex.on("error", (err) => {
        console.error("Ошибка WS-потока:", err.message);
    });
});

console.log(`WS-сервер запущен на ws://localhost:${WS_PORT}`);
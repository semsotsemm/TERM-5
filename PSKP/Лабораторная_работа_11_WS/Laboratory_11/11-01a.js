const fs = require("fs");
const path = require("path");
const WebSocket = require("ws");


const filePath = process.argv[2] || path.join(__dirname, "MyFile.txt");
if (!fs.existsSync(filePath))
{
    console.error(`Файл не найден: ${filePath}`);
    process.exit(1);
}


const fileName = path.basename(filePath);
const ws = new WebSocket(`ws://localhost:4000/?filename=${encodeURIComponent(fileName)}`);


ws.on("open", () => {
    const duplex = WebSocket.createWebSocketStream(ws);
    const readStream = fs.createReadStream(filePath);


    readStream.pipe(duplex);


    readStream.on("end", () => {
        console.log(`Файл отправлен: ${fileName}`);
    });

    readStream.on("error", (err) => {
        console.error("Ошибка чтения файла:", err.message);
    });

    duplex.on("error", (err) => {
        console.error("Ошибка WS-потока:", err.message);
    });
});


ws.on("error", (err) => {
    console.error("Ошибка подключения:", err.message);
});
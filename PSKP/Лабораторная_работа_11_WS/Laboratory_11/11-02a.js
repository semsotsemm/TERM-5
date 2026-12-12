const ws = require("ws");
const fs = require("fs");
const path = require("path");

const PORT = 4000;
const client = new ws(`ws://127.0.0.1:${PORT}`);
const getTime = () => new Date().toLocaleTimeString("ru-RU");

client.on("open", () => {
    console.log(`[${getTime()}] Client: Соединение установлено.`);
});

client.on("message", (data) => {
    const save_path = path.join(__dirname, `downloaded_${Date.now()}.txt`);
    fs.writeFile(save_path, data, (err) => {
        if (err)
        {
            console.error(`[${getTime()}] Client: Ошибка записи: ${err.message}`);
        }
        else
        {
            console.log(`[${getTime()}] Client: Файл получен и сохранен: ${save_path}`);
        }
        client.close();
    });
});

client.on("error", (err) => {
    console.error(`[${getTime()}] Client: Ошибка:`, err);
});
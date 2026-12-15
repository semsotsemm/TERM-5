const ws = require("ws");
const fs = require("fs");
const path = require("path");


const PORT = 4000;
const ROOT_DIR = __dirname;
const getTime = () => {
    return new Date().toLocaleTimeString("ru-RU");
};
const server = new ws.Server({
    port: PORT,
    host: "127.0.0.1",
    path: "/"
});

console.log(`[${getTime()}] Server: Сервер запущен.`);


server.on("connection", (client_socket) => {
    fs.mkdirSync(path.join(ROOT_DIR, "upload"), {recursive: true});

    client_socket.on("message", (data) => {
        console.log(`[${getTime()}] Server: Поступил новый запрос от клиента.`);

        let file_path = path.join(ROOT_DIR, "upload", `file_${Date.now()}.txt`);

        fs.writeFile(file_path, data, (error) => {
            if (error)
            {
                console.log(`[${getTime()}] Server: Ошибка при сохранении файла: ${error.message}.`);
            }
            else
            {
                console.log(`[${getTime()}] Server: Файл успешно сохранен.`);
                client_socket.send("Файл сохранен");
                console.log(`[${getTime()}] Server: Клиент успешно обработан.`);
            }
        });
    });

    client_socket.on("error", (error) => {
        console.error(`О[${getTime()}] Server: Ошибка: ${error.message}.`);
    });
});
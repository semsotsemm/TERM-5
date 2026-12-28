const ws = require("ws");
const path = require("path");
const fs = require("fs");


const PORT = 4000;
const ROOT_DIR = __dirname;
const argv = process.argv.slice(2);
const getTime = () => {
    return new Date().toLocaleTimeString("ru-RU");
};
const server = new ws.Server({
    port: PORT,
    host: "127.0.0.1",
    path: "/"
});
console.log(`[${getTime()}] Server: Сервер создан.`);



server.on("connection", (client_socket) => {
    console.log(`[${getTime()}] Server: Клиент подключен.`);
    let file_name;

    if (!argv[0])
    {
        console.log(`[${getTime()}] Server: В качестве имени файла выбрано случайное имя файла.`);
        const files = fs.readdirSync("download");
        if (files.length === 0)
        {
            console.log(`[${getTime()}] Server: Директория download пуста.`);
            client_socket.send(`Директория download пуста.`);
            client_socket.close();
            return;
        }
        else
        {
            file_name = path.join(ROOT_DIR, "download",  files[0]);
        }
    }
    else
    {
        console.log(`[${getTime()}] Server: Имя файла получено из аргументов командной строки.`);
        file_name = path.join(ROOT_DIR, "download", argv[0]);
    }

    fs.readFile(file_name, (err, data) => {
        if (err)
        {
            console.log(`[${getTime()}] Server: Ошибка при чтении файла: ${err}.`);
        }
        else
        {
            client_socket.send(data);
        }
    });

    client_socket.on("error", (err) => {
        console.log(`[${getTime()}] Server: Клиент оборвал соединение, ошибка: ${err}.`);
    })
});

server.on("error", (err) => {
    console.log(`[${getTime()}] Server: Ошибка: ${err}.`);
});
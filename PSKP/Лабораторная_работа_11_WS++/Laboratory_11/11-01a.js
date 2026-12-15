const fs = require("fs");
const ws = require("ws");
const path = require("path");


const PORT = 4000;
const argv = process.argv.slice(2);
const ROOT_DIR = __dirname;
const getTime = () => {
    return new Date().toLocaleTimeString("ru-RU");
};
const client = new ws(`ws://127.0.0.1:${PORT}`);
console.log(`[${getTime()}] Client: Клиент успешно создан.`);


client.on("open", () => {
    let file_name;

    if (!argv[0])
    {
        file_name = fs.readdirSync(path.join(ROOT_DIR, "files"))[0];
        console.log(`[${getTime()}] Client: Получено случайное имя файла.`);
    }
    else
    {
        console.log(`[${getTime()}] Client: Получено имя файла.`);
        file_name = argv[0];
    }
    const file_path = path.join(ROOT_DIR, "files", file_name);

    fs.readFile(file_path,  (err, data) => {
        if (err)
        {
            console.error(`Ошибка чтения: ${err}`);
        }
        else
        {
            client.send(data);
            console.log(`[${getTime()}] Client: Файл отправлен на сервер.`);
        }
    });
});

client.on("message", (msg) => {
    console.log(`[${getTime()}] Client: Получен ответ сервера: ${msg}.`);
    client.close();
});
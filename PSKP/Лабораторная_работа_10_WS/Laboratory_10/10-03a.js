const WebSocket = require("ws");

const socket = new WebSocket("ws://localhost:4000/wsserver");


socket.onopen = () => {
    const requests_interval = setInterval(() => {
        socket.send("Запрос");
    }, 3000);

    setTimeout(() => {
        clearInterval(requests_interval);
        socket.close();
    }, 25000);
};

socket.onmessage = (event) => {
    console.log("Сообщение от сервера: ", event.data);
};

socket.onerror = (err) => {
    console.error("Ошибка:", err.message);
};
const WebSocket = require("ws");

const socket = new WebSocket("ws://localhost:4000/wsserver");


let count_of_iteration = 0;
let requests_interval = null;


socket.onopen = () => {
    requests_interval = setInterval(() => {
        count_of_iteration++;
        socket.send("10-01-client:" + count_of_iteration);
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
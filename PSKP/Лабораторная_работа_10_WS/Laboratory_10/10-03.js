const ws = require("ws");

const ws_server = new ws.Server({
    port: 4000,
    host: "localhost",
    path: "/wsserver"
});


let list_of_clients = new Map();
let client_id_counter = 0;


ws_server.on("connection", client_socket => {
    client_id_counter += 1;
    const client_id = client_id_counter;
    list_of_clients.set(client_socket, client_id);


    client_socket.on("message", (message) => {
        console.log(`Клиент ${client_id}: ${message}`);
        for (const [socket] of list_of_clients)
        {
            if (socket.readyState === ws.OPEN)
            {
                socket.send(`Клиент ${client_id}: ${message}`);
            }
        }
    });


    client_socket.on("close", () => {
        list_of_clients.delete(client_socket);
        console.log(`Клиент ${client_id} отключился.`)
    });


    client_socket.on("error", (error) => {
        console.error("Ошибка сокета:", error);
    });
});
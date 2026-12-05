const rpcWSC = require("rpc-websockets").Client;


const ws = new rpcWSC("ws://localhost:4000");


ws.on("open", async () => {
    try {
        console.log("square(3) =", await ws.call("square", [3]));
        console.log("square(5, 4) =", await ws.call("square", [5, 4]));

        console.log("sum(2) =", await ws.call("sum", [2]));
        console.log("sum(2, 4, 6, 8, 10) =", await ws.call("sum", [2, 4, 6, 8, 10]));

        console.log("mul(3) =", await ws.call("mul", [3]));
        console.log("mul(3, 5, 7, 9, 11, 13) =", await ws.call("mul", [3, 5, 7, 9, 11, 13]));

        const loggedIn = await ws.login({ login: "admin", password: "1234" });
        if (!loggedIn)
        {
            throw new Error("Ошибка авторизации");
        }

        console.log("fib(1) =", await ws.call("fib", [1]));
        console.log("fib(2) =", await ws.call("fib", [2]));
        console.log("fib(7) =", await ws.call("fib", [7]));

        console.log("fact(0) =", await ws.call("fact", [0]));
        console.log("fact(5) =", await ws.call("fact", [5]));
        console.log("fact(10) =", await ws.call("fact", [10]));
    }
    catch (err)
    {
        console.error("Ошибка RPC:", err.message || err);
    }
    finally
    {
        ws.close();
    }
});

ws.on("error", (err) => {
    console.error("Ошибка соединения:", err.message);
});
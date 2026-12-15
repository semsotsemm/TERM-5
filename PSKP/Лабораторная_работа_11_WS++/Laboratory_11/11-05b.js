const async = require("async");
const rpcWSC = require("rpc-websockets").Client;


const ws = new rpcWSC("ws://localhost:4000");


ws.on("open", async () => {
    try {
        const loggedIn = await ws.login({ login: "admin", password: "1234" });

        if (!loggedIn)
        {
            throw new Error("Ошибка авторизации");
        }

        async.parallel(
            {
                "square(3)": (cb) => ws.call("square", [3]).then((r) => cb(null, r), cb),
                "square(5, 4)": (cb) => ws.call("square", [5, 4]).then((r) => cb(null, r), cb),
                "sum(2)": (cb) => ws.call("sum", [2]).then((r) => cb(null, r), cb),
                "sum(2, 4, 6, 8, 10)": (cb) => ws.call("sum", [2, 4, 6, 8, 10]).then((r) => cb(null, r), cb),
                "mul(3)": (cb) => ws.call("mul", [3]).then((r) => cb(null, r), cb),
                "mul(3, 5, 7, 9, 11, 13)": (cb) => ws.call("mul", [3, 5, 7, 9, 11, 13]).then((r) => cb(null, r), cb),
                "fib(1)": (cb) => ws.call("fib", [1]).then((r) => cb(null, r), cb),
                "fib(2)": (cb) => ws.call("fib", [2]).then((r) => cb(null, r), cb),
                "fib(7)": (cb) => ws.call("fib", [7]).then((r) => cb(null, r), cb),
                "fact(0)": (cb) => ws.call("fact", [0]).then((r) => cb(null, r), cb),
                "fact(5)": (cb) => ws.call("fact", [5]).then((r) => cb(null, r), cb),
                "fact(10)": (cb) => ws.call("fact", [10]).then((r) => cb(null, r), cb)
            },
            (err, results) => {
                if (err)
                {
                    console.error("Ошибка RPC:", err.message || err);
                }
                else
                {
                    for (const [key, value] of Object.entries(results))
                    {
                        console.log(`${key} =`, value);
                    }
                }
                ws.close();
            }
        );
    }
    catch (err)
    {
        console.error("Ошибка авторизации:", err.message || err);
        ws.close();
    }
});

ws.on("error", (err) => {
    console.error("Ошибка соединения:", err.message);
});
const rpcWSC = require("rpc-websockets").Client;


const ws = new rpcWSC("ws://localhost:4000");


ws.on("open", async () => {
    try {
        const loggedIn = await ws.login({ login: "admin", password: "1234" });
        if (!loggedIn)
        {
            throw new Error("Ошибка авторизации");
        }

        const [sq1, sq2, mul1, fibArr, mul2] = await Promise.all([
            ws.call("square", [3]),
            ws.call("square", [5, 4]),
            ws.call("mul", [3, 5, 7, 9, 11, 13]),
            ws.call("fib", [7]),
            ws.call("mul", [2, 4, 6])
        ]);

        const fib7 = fibArr[fibArr.length - 1];

        const leftPart = await ws.call("sum", [sq1, sq2, mul1]);
        const rightPart = await ws.call("mul", [fib7, mul2]);
        const total = await ws.call("sum", [leftPart, rightPart]);

        console.log("sum(square(3), square(5, 4), mul(3, 5, 7, 9, 11, 13)) =", leftPart);
        console.log("fib(7) массив =", fibArr, "-> 7-й элемент =", fib7);
        console.log("fib(7) * mul(2, 4, 6) =", rightPart);
        console.log("Итоговый результат =", total);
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
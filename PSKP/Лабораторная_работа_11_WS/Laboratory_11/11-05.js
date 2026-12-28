const rpcWSS = require("rpc-websockets").Server;


const server = new rpcWSS({
    port: 4000,
    host: "localhost"
});


server.setAuth((credentials) => {
    return credentials.login === "admin" && credentials.password === "1234";
});


server.register("square", (params) => {
    if (params.length === 1)
    {
        const [r] = params;
        return Math.PI * r * r;
    }
    if (params.length === 2)
    {
        const [a, b] = params;
        return a * b;
    }
    throw new Error("square принимает 1 или 2 параметра");
}).public();

server.register("sum", (params) => {
    return params.reduce((acc, val) => acc + Number(val), 0);
}).public();

server.register("mul", (params) => {
    return params.reduce((acc, val) => acc * Number(val), 1);
}).public();



server.register("fib", (params) => {
    const n = Number(params[0]);
    if (!Number.isInteger(n) || n < 0)
    {
        throw new Error("n должно быть целым неотрицательным числом");
    }
    if (n === 0)
    {
        return [];
    }
    if (n === 1)
    {
        return [0];
    }

    const result = [0, 1];
    for (let i = 2; i < n; i++)
    {
        result.push(result[i - 1] + result[i - 2]);
    }
    return result;
}).protected();


server.register("fact", (params) => {
    const n = Number(params[0]);
    if (!Number.isInteger(n) || n < 0)
    {
        throw new Error("n должно быть целым неотрицательным числом");
    }
    let result = 1;
    for (let i = 2; i <= n; i++)
    {
        result *= i;
    }
    return result;
}).protected();


console.log("WS RPC-сервер запущен на ws://localhost:4000");
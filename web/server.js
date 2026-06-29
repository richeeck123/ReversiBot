const express = require("express")
const { spawn } = require("child_process")
const fs = require("fs")
const path = require("path")

const app = express()

app.use(express.json())
app.use(express.static(__dirname))

app.post("/ai-move",(req,res)=>{

    const board = req.body.board
    const player = req.body.player
    const algorithm = req.body.algorithm !== undefined ? req.body.algorithm : 0;
    const heuristic = req.body.heuristic !== undefined ? req.body.heuristic : 7;

    if (!isValidBoard(board) || ![1, -1].includes(player)) {
        res.status(400).json({ error: "Invalid board or player" })
        return
    }

    if (![0, 1].includes(algorithm) || heuristic < 0 || heuristic > 7) {
        res.status(400).json({ error: "Invalid algorithm or heuristic" })
        return
    }

    const enginePath = path.join(__dirname,"../build/othello.exe")

    if (!fs.existsSync(enginePath)) {
        res.status(500).json({
            error: "Engine executable not found. Build it with the README command first."
        })
        return
    }

    const engine = spawn(enginePath)
    let responded = false

    let input=""

    for(let r=0;r<8;r++)
    for(let c=0;c<8;c++)
        input += board[r][c] + " "

    input += player + " "
    input += algorithm + " "
    input += heuristic + " "

    engine.stdin.write(input)
    engine.stdin.end()

    let output = "";
    let errorOutput = "";

    engine.stdout.on("data", (data) => {
        output += data.toString();
    });

    engine.stderr.on("data", (data) => {
        errorOutput += data.toString();
    });

    engine.on("error", (err) => {
        if (responded) return
        responded = true
        res.status(500).json({ error: `Failed to start engine: ${err.message}` });
    });

    engine.on("close", (code) => {
        if (responded) return
        responded = true

        if (code !== 0) {
            res.status(500).json({
                error: "Engine exited with an error",
                details: errorOutput.trim()
            });
            return;
        }

        const lines = output.trim().split("\n");
        if (lines.length === 0 || lines[0].trim() === "") {
            res.status(500).json({ error: "Empty response from engine" });
            return;
        }

        const move = lines[0].trim().split(/\s+/);
        const row = parseInt(move[0], 10);
        const col = parseInt(move[1], 10);

        if (move.length < 2 || Number.isNaN(row) || Number.isNaN(col)) {
            res.status(500).json({ error: "Malformed move from engine", output: output.trim() });
            return;
        }

        let stats = null;
        if (lines.length > 1) {
            const parts = lines[1].trim().split(/\s+/);
            if (parts.length >= 4) {
                stats = {
                    nodes: parseInt(parts[0], 10),
                    depth: parseInt(parts[1], 10),
                    score: parseFloat(parts[2]),
                    time: parseInt(parts[3], 10)
                };
            }
        }
        res.json({
            row,
            col,
            stats: stats
        });
    });

})

function isValidBoard(board) {
    return Array.isArray(board) &&
        board.length === 8 &&
        board.every(row =>
            Array.isArray(row) &&
            row.length === 8 &&
            row.every(cell => [-1, 0, 1].includes(cell))
        )
}

app.listen(8080,()=>{
    console.log("Server running http://localhost:8080")
})

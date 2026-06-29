const SIZE = 8;

let board = [];
let currentPlayer = 1;
let humanPlayer = 1;

function initBoard() {
    document.getElementById("board").innerHTML = "";

    board = Array(SIZE).fill().map(() => Array(SIZE).fill(0));

    board[3][3] = -1;
    board[4][4] = -1;
    board[3][4] = 1;
    board[4][3] = 1;

    humanPlayer = document.getElementById("playerColor").value === "black" ? 1 : -1;
    currentPlayer = 1;

    document.getElementById("metricNodes").innerText = "0";
    document.getElementById("metricDepth").innerText = "0";
    document.getElementById("metricScore").innerText = "0.00";
    document.getElementById("metricTime").innerText = "0 ms";
    document.getElementById("metricSpeed").innerText = "0 n/s";

    drawBoard();
    updateScore();
    highlightMoves();

    if (humanPlayer === -1) {
        setTimeout(botMove, 600);
    }
}

function drawBoard() {
    const boardDiv = document.getElementById("board");
    
    if (boardDiv.children.length === 0) {
        for (let r = 0; r < SIZE; r++) {
            for (let c = 0; c < SIZE; c++) {
                const cell = document.createElement("div");
                cell.className = "cell";
                cell.dataset.row = r;
                cell.dataset.col = c;
                cell.onclick = () => handleMove(r, c);
                boardDiv.appendChild(cell);
            }
        }
    }

    for (let r = 0; r < SIZE; r++) {
        for (let c = 0; c < SIZE; c++) {
            const cell = boardDiv.children[r * SIZE + c];
            const val = board[r][c];
            let piece = cell.querySelector(".piece");

            if (val === 0) {
                if (piece) {
                    cell.removeChild(piece);
                }
            } else {
                if (!piece) {
                    piece = document.createElement("div");
                    piece.className = "piece " + (val === 1 ? "black" : "white");
                    cell.appendChild(piece);
                } else {
                    const targetClass = "piece " + (val === 1 ? "black" : "white");
                    if (piece.className !== targetClass) {
                        piece.className = targetClass;
                    }
                }
            }
        }
    }
}

function handleMove(r, c) {
    if (currentPlayer !== humanPlayer) return;

    let legal = getLegalMoves(currentPlayer);

    if (!legal.some(m => m[0] === r && m[1] === c))
        return;

    applyMove(r, c, currentPlayer);

    drawBoard();
    updateScore();

    currentPlayer *= -1;

    highlightMoves();

    if (getLegalMoves(currentPlayer).length > 0) {
        setTimeout(botMove, 400);
    }
}

function getLegalMoves(p) {
    let moves = [];

    for (let r = 0; r < 8; r++) {
        for (let c = 0; c < 8; c++) {
            if (board[r][c] == 0 && validMove(r, c, p))
                moves.push([r, c]);
        }
    }

    return moves;
}

function validMove(r, c, p) {
    if (r < 0 || r >= SIZE || c < 0 || c >= SIZE || board[r][c] !== 0) {
        return false;
    }

    const dirs = [
        [1, 0], [-1, 0], [0, 1], [0, -1],
        [1, 1], [1, -1], [-1, 1], [-1, -1]
    ];

    for (let d of dirs) {
        let x = r + d[0];
        let y = c + d[1];
        let seen = false;

        while (x >= 0 && x < 8 && y >= 0 && y < 8) {
            if (board[x][y] == -p) {
                seen = true;
            } else if (board[x][y] == p && seen) {
                return true;
            } else {
                break;
            }

            x += d[0];
            y += d[1];
        }
    }

    return false;
}

function applyMove(r, c, p) {
    board[r][c] = p;

    const dirs = [
        [1, 0], [-1, 0], [0, 1], [0, -1],
        [1, 1], [1, -1], [-1, 1], [-1, -1]
    ];

    for (let d of dirs) {
        let flips = [];
        let x = r + d[0];
        let y = c + d[1];

        while (x >= 0 && x < 8 && y >= 0 && y < 8) {
            if (board[x][y] == -p) {
                flips.push([x, y]);
            } else if (board[x][y] == p) {
                for (let f of flips) {
                    board[f[0]][f[1]] = p;
                }
                break;
            } else {
                break;
            }

            x += d[0];
            y += d[1];
        }
    }
}

function highlightMoves() {
    const cells = document.querySelectorAll(".cell");
    cells.forEach(c => c.classList.remove("highlight"));

    const humanLegal = getLegalMoves(humanPlayer);
    const botLegal = getLegalMoves(-humanPlayer);

    const statusText = document.getElementById("statusText");

    if (currentPlayer === humanPlayer) {
        if (humanLegal.length === 0) {
            if (botLegal.length === 0) {
                checkGameOver();
                return;
            }
            statusText.innerText = "No moves! Passing...";
            setTimeout(() => {
                currentPlayer = -humanPlayer;
                highlightMoves();
                setTimeout(botMove, 600);
            }, 1200);
        } else {
            statusText.innerText = "Your Turn";
            for (let m of humanLegal) {
                let index = m[0] * 8 + m[1];
                cells[index].classList.add("highlight");
            }
        }
    } else {
        if (botLegal.length === 0) {
            if (humanLegal.length === 0) {
                checkGameOver();
                return;
            }
            statusText.innerText = "Bot passed. Your turn.";
            setTimeout(() => {
                currentPlayer = humanPlayer;
                highlightMoves();
            }, 1200);
        } else {
            statusText.innerText = "Bot is thinking...";
        }
    }
}

function updateScore() {
    let black = 0;
    let white = 0;

    for (let r = 0; r < 8; r++) {
        for (let c = 0; c < 8; c++) {
            if (board[r][c] == 1) black++;
            if (board[r][c] == -1) white++;
        }
    }

    document.getElementById("blackScore").innerText = black;
    document.getElementById("whiteScore").innerText = white;
}

function checkGameOver() {
    let black = 0;
    let white = 0;

    for (let r = 0; r < SIZE; r++) {
        for (let c = 0; c < SIZE; c++) {
            if (board[r][c] === 1) black++;
            if (board[r][c] === -1) white++;
        }
    }

    const statusText = document.getElementById("statusText");
    if (black === white) {
        statusText.innerText = `Game Over - Draw! (${black} - ${white})`;
    } else {
        const winner = black > white ? "Black" : "White";
        statusText.innerText = `Game Over - ${winner} Wins! (${black} - ${white})`;
    }
}

function restartGame() {
    initBoard();
}

document.getElementById("playerColor").addEventListener("change", () => {
    initBoard();
});

initBoard();

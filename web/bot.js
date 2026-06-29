const HEURISTIC_EXPLANATIONS = {
    "0": "Coin Parity: Evaluates the difference in the number of discs. A classic greedy approach that focuses purely on material advantage.",
    "1": "Corner Occupancy: Prioritizes capturing corners, which are permanent and cannot be flipped back by the opponent.",
    "2": "Corner Closeness: Penalizes placing discs in the X and C squares adjacent to corners when those corners are empty, preventing easy corner captures.",
    "3": "Mobility: Evaluates the difference in the number of legal moves. High mobility keeps your options open while restricting the opponent's moves.",
    "4": "Stability: Evaluates the number of stable discs (which can never be flipped) minus unstable discs (which are vulnerable to immediate flip).",
    "5": "Frontier Disks: Minimizes the number of discs that border empty cells, which helps keep your pieces sheltered and avoids exposing targets.",
    "6": "Static Weight Matrix: Uses a fixed value grid where corners have high value, cells adjacent to corners have negative value, and edges have medium value.",
    "7": "Dynamic Phase Weights: Dynamically weights parity, mobility, corner score, and stability based on the current stage (opening, midgame, endgame) of the play."
};

document.getElementById("evalHeuristic").addEventListener("change", (e) => {
    const val = e.target.value;
    const explanation = HEURISTIC_EXPLANATIONS[val] || HEURISTIC_EXPLANATIONS["7"];
    document.getElementById("heuristicExplanation").innerText = explanation;
});

async function botMove() {
    if (currentPlayer === humanPlayer) return;

    const statusText = document.getElementById("statusText");
    statusText.innerText = "Bot is thinking...";
    statusText.classList.add("thinking");

    const algorithm = parseInt(document.getElementById("searchAlgorithm").value);
    const heuristic = parseInt(document.getElementById("evalHeuristic").value);

    try {
        const response = await fetch("/ai-move", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({
                board: board,
                player: currentPlayer,
                algorithm: algorithm,
                heuristic: heuristic
            })
        });

        const data = await response.json();

        let r = data.row;
        let c = data.col;

        if (!validMove(r, c, currentPlayer)) {
            let moves = getLegalMoves(currentPlayer);
            if (moves.length === 0) {
                currentPlayer *= -1;
                statusText.innerText = "Bot passed. Your turn.";
                statusText.classList.remove("thinking");
                highlightMoves();
                checkGameOver();
                return;
            }
            r = moves[0][0];
            c = moves[0][1];
        }

        applyMove(r, c, currentPlayer);
        drawBoard();
        updateScore();

        if (data.stats) {
            document.getElementById("metricNodes").innerText = data.stats.nodes.toLocaleString();
            document.getElementById("metricDepth").innerText = data.stats.depth;
            document.getElementById("metricScore").innerText = data.stats.score.toFixed(2);
            document.getElementById("metricTime").innerText = data.stats.time + " ms";
            
            const speed = data.stats.time > 0 ? Math.round(data.stats.nodes / (data.stats.time / 1000)) : data.stats.nodes;
            document.getElementById("metricSpeed").innerText = speed.toLocaleString() + " n/s";
        }

        currentPlayer *= -1;
        statusText.classList.remove("thinking");

        highlightMoves();
        checkGameOver();

    } catch (err) {
        console.error("Bot move request failed:", err);
        statusText.innerText = "Bot error.";
        statusText.classList.remove("thinking");
    }
}

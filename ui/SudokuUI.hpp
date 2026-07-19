#pragma once    

#include <string>

const std::string sudokuHTML = R"html(<!DOCTYPE html>
<html>
<head>
<style>
*, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }
:root {
    --ink:        #0d0f14;
    --paper:      #f5f0e8;
    --sepia:      #e8dfc8;
    --ruled:      #c8bfa8;
    --accent:     #c0392b;
    --accent-dim: rgba(192,57,43,.15);
    --blue:       #2980b9;
    --green:      #27ae60;
    --prefill:    var(--ink);
    --user-ink:   var(--blue);
    --pencil:     var(--green);
    --error-bg:   rgba(192,57,43,.18);
    --sel-bg:     rgba(192,57,43,.35);
    --same-bg:    rgba(192,57,43,.07);
    --font-mono:  'DM Mono', monospace;
    --font-disp:  'Playfair Display', serif;
}

html {
    background: var(--paper);
    min-height: 100vh;
}

body {
    min-height: 100vh;
    background: var(--paper);
    color: var(--ink);
    font-family: var(--font-mono);
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: space-between;
    padding: 28px 16px 16px;
    background-image: repeating-linear-gradient(transparent, transparent 31px,
                                                var(--ruled) 31px, var(--ruled) 32px);
    background-attachment: fixed;
    background-size: 100% 100vh;
    box-sizing: border-box;
}

/* ── Header ── */
.page-header {
    width: 100%;
    max-width: 520px;
    display: flex;
    justify-content: space-between;
    align-items: flex-end;
    margin-bottom: 20px;
    border-bottom: 2px solid var(--ink);
    padding-bottom: 10px;
}
h1 { font-family: var(--font-disp); font-size: 3rem; line-height: 1; letter-spacing: -1px; }
.meta {
    display: flex;
    flex-direction: column;
    align-items: flex-end;
    gap: 3px;
    font-size: 0.7rem;
    opacity: .65;
    text-transform: uppercase;
    letter-spacing: 1.5px;
}

/* ── Difficulty bar ── */
.difficulty-bar {
    display: flex;
    margin-bottom: 16px;
    border: 1.5px solid var(--ink);
    border-radius: 4px;
    overflow: hidden;
    width: 100%;
    max-width: 520px;
}
.diff-btn {
    flex: 1;
    padding: 9px 0;
    background: transparent;
    border: none;
    border-right: 1.5px solid var(--ink);
    font-family: var(--font-mono);
    font-size: 0.75rem;
    font-weight: 500;
    text-transform: uppercase;
    letter-spacing: 1px;
    cursor: pointer;
    color: var(--ink);
    opacity: .6;
    transition: background .15s, opacity .15s;
}
.diff-btn:last-child { border-right: none; }
.diff-btn:hover { background: var(--sepia); opacity: .85; }
.diff-btn.active { background: var(--ink); color: var(--paper); opacity: 1; }

/* ── Start overlay difficulty bar ── */
.start-diff-bar {
    display: flex;
    flex-direction: column;
    gap: 4px;
    margin-bottom: 24px;
    border: none;
    border-radius: 0;
    width: 100%;
    max-width: 300px;
}
.start-diff-bar .diff-btn {
    flex: none;
    border: 2px solid var(--ink);
    border-radius: 4px;
    background: var(--paper);
    color: var(--ink);
    opacity: 1;
    box-shadow: 2px 2px 0 var(--ink);
    text-align: left;
    padding: 12px 24px;
    font-size: 0.85rem;
}
.start-diff-bar .diff-btn:hover {
    background: var(--sepia);
    transform: translate(-1px, -1px);
    box-shadow: 3px 3px 0 var(--ink);
}
.start-diff-bar .diff-btn.active {
    background: var(--ink);
    color: var(--paper);
    border-color: var(--accent);
    box-shadow: 0 0 0 2px var(--accent-dim);
}

/* ── Board ── */
.board-wrap {
    width: 100%;
    max-width: 520px;
}
.sudoku-board {
    display: grid;
    grid-template-columns: repeat(9, 1fr);
    grid-template-rows: repeat(9, 1fr);
    width: 100%;
    aspect-ratio: 1 / 1;
    border: 2.5px solid var(--ink);
    background: var(--paper);
    box-shadow: 4px 4px 0 var(--ink);
}

/* ── Cells ── */
.cell {
    position: relative;
    display: flex;
    justify-content: center;
    align-items: center;
    font-family: var(--font-mono);
    font-size: clamp(14px, 2.8vw, 24px);
    font-weight: 500;
    cursor: pointer;
    border: .5px solid var(--ruled);
    transition: background .1s;
    color: var(--prefill);
    user-select: none;
    aspect-ratio: 1 / 1;
    min-width: 0;
    min-height: 0;
}
.cell.b-r { border-right: 2px solid var(--ink); }
.cell.b-b { border-bottom: 2px solid var(--ink); }
.cell.user-entry { color: var(--user-ink); }
.cell.selected { background: var(--sel-bg) !important; }
.cell.same-num { background: var(--same-bg); }
.cell.error { background: var(--error-bg); color: var(--accent); }
.cell:not(.prefilled):hover { background: var(--sepia); }


/* ── Pencil marks & values ── */
.pencil-marks, .prefill-val, .user-val {
    pointer-events: none;
    text-align: center;
    line-height: 1;
}
.pencil-marks {
    font-size: clamp(10px, 1.5vw, 12px);
    color: var(--pencil);
    opacity: .85;
    font-weight: bold;
}
.prefill-val, .user-val {
    font-size: clamp(14px, 2.8vw, 24px);
    opacity: 1;
}
.prefill-val { color: var(--prefill); }
.user-val { color: var(--user-ink); }

/* ── Numpad ── */
.numpad {
    display: grid;
    grid-template-columns: repeat(9, 1fr);
    gap: 5px;
    width: 100%;
    max-width: 520px;
    margin-top: 14px;
}
.num-btn {
    aspect-ratio: 1 / 1;
    background: var(--paper);
    border: 1.5px solid var(--ink);
    border-radius: 3px;
    font-family: var(--font-mono);
    font-size: clamp(14px, 2.5vw, 22px);
    font-weight: 500;
    cursor: pointer;
    color: var(--ink);
    transition: background-color 0.15s ease, transform 0.1s ease, box-shadow 0.1s ease;
    box-shadow: 2px 2px 0 var(--ink);
    display: flex;
    align-items: center;
    justify-content: center;
    width: 100%;
}
.num-btn:hover { background: var(--sepia); transform: translate(-1px,-1px); box-shadow: 3px 3px 0 var(--ink); }
.num-btn:active { transform: translate(1px,1px); box-shadow: 1px 1px 0 var(--ink); background: var(--ruled); }
.num-btn.exhausted { opacity: .2; pointer-events: none; }

/* ── Action buttons ── */
.actions {
    display: flex;
    gap: 8px;
    margin-top: 10px;
    width: 100%;
    max-width: 520px;
}
.action-btn {
    flex: 1;
    padding: 10px 4px;
    background: var(--paper);
    border: 1.5px solid var(--ink);
    border-radius: 3px;
    font-family: var(--font-mono);
    font-size: 0.7rem;
    font-weight: 500;
    text-transform: uppercase;
    letter-spacing: 1px;
    cursor: pointer;
    color: var(--ink);   /* explicit color → typerino renders emoji as monochrome */
    /* NOTE: no explicit color here → emoji/icons keep their native colors.
       Only .danger and .pencil-active override color, which tints emoji. */
    box-shadow: 2px 2px 0 var(--ink);
    transition: background-color 0.15s ease, transform 0.1s ease, box-shadow 0.1s ease, border-color 0.15s ease;
    white-space: nowrap;
}
.action-btn:hover { background: var(--sepia); transform: translate(-1px,-1px); box-shadow: 3px 3px 0 var(--ink); }
.action-btn:active { transform: translate(1px,1px); box-shadow: 1px 1px 0 var(--ink); background: var(--ruled); }
.action-btn.pencil-active { background: var(--ink); color: var(--paper); }
.action-btn.danger { border-color: var(--accent); color: var(--accent); }
.action-btn.danger:hover { background: var(--accent-dim); }
.action-btn.danger:active { background: var(--accent); color: var(--paper); }

/* ── Footer hint ── */
.footer-hint { 
    position: fixed; 
    bottom: 8px; 
    font-size: 0.7rem; 
    color: var(--ink); 
    opacity: 0.6; 
    text-transform: uppercase; 
    letter-spacing: 1.5px; 
    z-index: 10; 
    pointer-events: none; 
    display: flex;
    justify-content: center;
    align-items: center;
    gap: 4px;
    width: 100%; 
}

/* ── Button animations ── */
@keyframes btn-pulse {
    0%, 100% { box-shadow: 2px 2px 0 var(--ink); }
    50% { box-shadow: 4px 4px 0 var(--accent); }
}
@keyframes btn-glow {
    0%, 100% { border-color: var(--ink); }
    50% { border-color: var(--accent); box-shadow: 0 0 8px var(--accent-dim); }
}
.btn-hint { animation: btn-pulse 2s ease-in-out infinite; }
.btn-hint:hover { animation: none; }

/* ── Start overlay button styles ── */
.start-overlay .start-btn {
    padding: 14px 48px;
    background: var(--ink);
    color: var(--paper);
    border: none;
    font-family: var(--font-mono);
    font-size: 0.9rem;
    font-weight: 700;
    text-transform: uppercase;
    letter-spacing: 2px;
    cursor: pointer;
    box-shadow: 4px 4px 0 var(--accent);
    transition: background-color 0.2s ease, transform 0.15s ease, box-shadow 0.15s ease;
}
.start-overlay .start-btn:hover {
    background: var(--accent);
    transform: translate(-2px, -2px);
    box-shadow: 6px 6px 0 var(--ink);
}
.start-overlay .start-btn:active {
    transform: translate(2px, 2px);
    box-shadow: 2px 2px 0 var(--ink);
}
.start-overlay .diff-btn {
    margin: 4px 0;
    padding: 12px 24px;
    font-size: 0.85rem;
    width: 100%;
    text-align: left;
    border-radius: 4px;
    border: 2px solid var(--ink);
    background: var(--paper);
    color: var(--ink);
    box-shadow: 2px 2px 0 var(--ink);
    transition: background-color 0.15s ease, transform 0.1s ease, box-shadow 0.1s ease, border-color 0.15s ease;
}
.start-overlay .diff-btn:hover {
    background: var(--sepia);
    transform: translate(-1px, -1px);
    box-shadow: 3px 3px 0 var(--ink);
}
.start-overlay .diff-btn.active {
    background: var(--ink);
    color: var(--paper);
    border-color: var(--accent);
    box-shadow: 0 0 0 2px var(--accent-dim);
}

/* ── Numpad overlay buttons ── */
.np-btn {
    aspect-ratio: 1 / 1;
    background: var(--paper);
    border: 2px solid var(--ink);
    font-family: var(--font-mono);
    font-size: 2rem;
    font-weight: 500;
    cursor: pointer;
    color: var(--ink);
    box-shadow: 4px 4px 0 var(--ink);
    transition: background-color 0.15s ease, transform 0.1s ease, box-shadow 0.1s ease;
    display: flex;
    align-items: center;
    justify-content: center;
    width: 64px;
}
.np-btn:hover { background: var(--sepia); transform: translate(-1px,-1px); box-shadow: 6px 6px 0 var(--ink); }
.np-btn:active { transform: translate(1px,1px); box-shadow: 2px 2px 0 var(--ink); background: var(--ruled); }

.numpad-actions { margin-top: 24px; display: flex; flex-direction: row; gap: 12px; }
.numpad-actions button {
    flex: 1;
    padding: 12px;
    background: var(--paper);
    border: 2px solid var(--ink);
    font-family: var(--font-mono);
    font-size: 0.9rem;
    font-weight: 700;
    text-transform: uppercase;
    cursor: pointer;
    color: var(--ink);
    box-shadow: 4px 4px 0 var(--ink);
    transition: background-color 0.15s ease, transform 0.1s ease, box-shadow 0.1s ease, border-color 0.15s ease;
}
.numpad-actions button:hover { background: var(--sepia); transform: translate(-1px,-1px); box-shadow: 6px 6px 0 var(--ink); }
.numpad-actions button:active { transform: translate(1px,1px); box-shadow: 2px 2px 0 var(--ink); background: var(--ruled); }
.numpad-actions .danger { border-color: var(--accent); color: var(--accent); box-shadow: 4px 4px 0 var(--accent); }
.numpad-actions .danger:hover { background: var(--accent-dim); }
.numpad-actions .danger:active { background: var(--accent); color: var(--paper); }

/* ── Overlays ── */
.overlay { 
    position: fixed; 
     top: 0; left: 0; width: 100%; height: 100%;
    background: rgba(43, 40, 36, 0.4); 
    backdrop-filter: blur(12px); 
    align-items: center; 
    justify-content: center; 
}
.win-overlay { 
    display:flex; 
    z-index: 1000; 
}
.numpad-overlay { 
    display:flex;
    z-index: 900; 
}
.start-overlay { 
    display:flex;
    z-index: 1100; 
}

.display-none { display: none !important; }

.win-card, .numpad-card, .start-card { 
    background: var(--paper); 
    border: 3px solid var(--ink); 
    box-shadow: 12px 12px 0 var(--ink); 
    padding: 64px 48px; 
    text-align: center; 
    max-width: 400px;
    border-radius: 4px;
}
.numpad-card { padding: 32px; }
.start-card { padding: 48px 40px; }
.win-card h2, .start-card h2 { font-family: var(--font-disp); font-size: 4rem; color: var(--ink); margin-bottom: 12px; font-style: italic; }
.numpad-card h2 { font-family: var(--font-disp); font-size: 2rem; color: var(--ink); margin-bottom: 24px; font-weight: bold; }
.start-card .start-subtitle { font-size: 1rem; text-transform: uppercase; letter-spacing: 2px; opacity: 0.6; margin-bottom: 24px; }
.win-card p { font-size: 0.8rem; text-transform: uppercase; letter-spacing: 3px; opacity: 0.6; margin-bottom: 8px; }
.win-card .time-count { margin-top: 4px; margin-bottom: 24px; }
.win-card button { 
    padding: 14px 48px; 
    background: var(--ink); 
    color: var(--paper); 
    border: none; 
    font-family: var(--font-mono); 
    font-size: 0.9rem; 
    font-weight: 700; 
    text-transform: uppercase; 
    letter-spacing: 2px; 
    cursor: pointer; 
    box-shadow: 4px 4px 0 var(--accent); 
    transition: background-color 0.2s ease, transform 0.15s ease, box-shadow 0.15s ease;
}
.win-card button:hover { background: var(--accent); transform: translate(-2px,-2px); box-shadow: 6px 6px 0 var(--ink); }
.win-card button:active { transform: translate(2px,2px); box-shadow: 2px 2px 0 var(--ink); }
.hide-btn { 
    position: fixed; 
    top: 20px; 
    right: 20px; 
    cursor: pointer; 
    font-size: 2rem; 
    z-index: 2000; 
    opacity: 0.6; 
    display: flex; 
    align-items: center; 
    justify-content: center; 
    transition: opacity 0.2s ease, transform 0.2s ease;
    color: var(--ink);   /* explicit color → monochrome emoji */
}
.hide-btn:hover { 
    opacity: 1; 
    transform: scale(1.1); 
}

.numpad-grid {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 12px;
}
</style>
</head>
)html"

R"html(<body>
<header class="page-header">
    <h1>Sudoku</h1>
    <div class="meta">
        <span id="difficulty-label"></span>
        <div id="mistakes-label" style="display: inline-flex; align-items: center; gap: 6px;">
            <span>Mistakes:</span>
            <span id="mistakes-count" style="font-weight: 700;"></span>
        </div>
        <div id="timer-label" style="display: inline-flex; align-items: center; gap: 6px; margin-top: 4px;">
            <span>Time:</span>
            <span id="timer-display" style="font-weight: 700; font-family: var(--font-mono);"></span>
        </div>
    </div>
</header>
<div class="difficulty-bar">
    <button class="diff-btn diff-easy">Easy</button>
    <button class="diff-btn diff-medium">Medium</button>
    <button class="diff-btn diff-hard">Hard</button>
    <button class="diff-btn diff-expert">Expert</button>
</div>
<div class="board-wrap">
    <div class="sudoku-board"></div>
</div>
<div class="actions">
    <button class="action-btn btn-undo">↩ Undo</button>
    <button id="pencil-btn" class="action-btn btn-pencil">✏ Pencil</button>
    <button id="hint-btn" class="action-btn btn-hint">💡 Hint</button>
    <button class="action-btn danger btn-erase">⌫ Erase</button>
    <button class="action-btn danger btn-new">⟳ New</button>
</div>
<div id="win-overlay" class="overlay win-overlay display-none">
    <div class="win-card">
        <h2>Solved!</h2>
        <p id="mistakes-final" class="mistakes-count">Mistakes: <span id="mistakes-final-count"></span></p>
        <p id="time-final" class="time-count">Time: <span id="win-time"></span></p>
        <button class="btn-new">Play Again</button>
    </div>
</div>
<span id="hide-win-overlay" class="hide-btn display-none">👁️</span>
<div id="numpad-overlay" class="overlay numpad-overlay display-none">
    <div class="numpad-card">
        <h2>Select Number</h2>
        <div class="numpad-grid"></div>
        <div class="numpad-actions">
            <button class="danger btn-erase">Erase</button>
            <button class="btn-close">Close</button>
        </div>
    </div>
</div>
<div id="start-overlay" class="overlay start-overlay">
    <div class="start-card">
        <h2>Sudoku</h2>
        <p class="start-subtitle">Select Difficulty</p>
        <div class="difficulty-bar start-diff-bar">
            <button class="diff-btn diff-easy start-diff active" data-diff="easy">Easy</button>
            <button class="diff-btn diff-medium start-diff" data-diff="medium">Medium</button>
            <button class="diff-btn diff-hard start-diff" data-diff="hard">Hard</button>
            <button class="diff-btn diff-expert start-diff" data-diff="expert">Expert</button>
        </div>
        <button class="start-btn btn-start">Start Game</button>
    </div>
</div>
<div class="footer-hint">use the keyboard for inserting the numbers in the cells</div>
</body>
</html>)html";
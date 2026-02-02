class MoveNode {
    constructor(id, fen, san, parent = null, moveColor = null, turnNum = 0) {
        this.id = id;
        this.fen = fen;
        this.san = san;
        this.parent = parent;
        this.children = [];
        this.color = moveColor;
        this.turnNum = turnNum;
        this.lastChild = null;
    }
}

class ChessApp {
    constructor() {
        this.START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
        this.rootNode = new MoveNode(0, this.START_FEN, "Start");
        this.currentNode = this.rootNode;
        this.nodeCounter = 1;
        this.selectedSquare = null;
        this.isWhiteTurn = true;
        this.currentPieceSet = "icpieces";
        this.currentExt = "svg";

        // DOM Elements
        this.boardEl = document.getElementById('board');
        this.fenInput = document.getElementById('fen-input');

        this.init();
    }

    init() {
        const savedBoard = localStorage.getItem('boardTheme');
        const savedPiece = localStorage.getItem('pieceTheme');
        if (savedBoard) this.changeBoardTheme(savedBoard);
        if (savedPiece) this.changePieceTheme(savedPiece);

        this.createGrid();
        this.updateLayout();
        window.addEventListener('resize', () => this.updateLayout());
        this.renderTree();

        document.addEventListener('click', () => document.getElementById('context-menu').style.display = 'none');

        // Keyboard Navigation
        document.addEventListener('keydown', (e) => {
            if (e.target.id === 'fen-input') return;
            if (e.key === 'ArrowLeft') this.navPrev();
            if (e.key === 'ArrowRight') this.navNext();
            if (e.key === 'ArrowUp') this.navStart();
            if (e.key === 'ArrowDown') this.navEnd();
        });

        // FEN Input Listener
        if (this.fenInput) {
            this.fenInput.addEventListener('keydown', (e) => {
                if (e.key === 'Enter') {
                    const newFen = e.target.value;
                    if (newFen) {
                        this.renderFen(newFen);
                        this.sendCmd("SET_FEN:" + newFen);
                    }
                    e.target.blur();
                }
            });
        }

        // Webview Communication
        if (window.chrome && window.chrome.webview) {
            window.chrome.webview.postMessage("GET_FEN");
            window.chrome.webview.addEventListener('message', event => this.handleMessage(event));
        }

        // AI 开关监听
        const toggle = document.getElementById('ai-toggle');
        if (toggle) {
            toggle.addEventListener('change', (e) => {
                const isAnalysing = e.target.checked;
                const text = document.getElementById('best-move-text');
                if (isAnalysing) {
                    text.innerText = "Calculating...";
                    this.sendCmd("TOGGLE_ANALYSIS:ON");
                } else {
                    text.innerText = "Disabled";
                    document.getElementById('evaluation-score').innerText = "";
                    this.sendCmd("TOGGLE_ANALYSIS:OFF");
                }
            });
        }
    }

    createGrid() {
        this.boardEl.innerHTML = '';
        for (let y = 0; y < 8; y++) {
            for (let x = 0; x < 8; x++) {
                const sq = document.createElement('div');
                sq.className = `square ${(x + y) % 2 === 0 ? 'light' : 'dark'}`;
                sq.dataset.x = x;
                sq.dataset.y = y;
                sq.onclick = () => this.onSquareClick(x, y);
                sq.oncontextmenu = (e) => { e.preventDefault(); };
                this.boardEl.appendChild(sq);
            }
        }
    }

    handleMessage(event) {
        const msg = event.data;
        if (msg.type === 'MOVE_SUCCESS') {
            const parts = msg.payload.split('|');
            this.addMoveToTree(parts[0], parts[1]);
            this.renderFen(parts[1]);
            this.clearSelection();
        }
        else if (msg.type === 'UPDATE_FEN') { this.renderFen(msg.payload); }
        else if (msg.type === 'VALID_MOVES') {
            if (!msg.payload) return;
            const moves = msg.payload.split(';');
            moves.forEach(m => {
                if (!m) return;
                const [mx, my] = m.split(',');
                const targetSq = document.querySelector(`.square[data-x="${mx}"][data-y="${my}"]`);
                if (targetSq) {
                    targetSq.classList.add('valid-move');
                    if (targetSq.querySelector('.piece')) targetSq.classList.add('capture');
                }
            });
        }
        else if (msg.type === 'PLAY_SOUND') this.playSound(msg.payload);
        else if (msg.type === 'HIGHLIGHT_CHECK') {
            const f = "abcdefgh"; const x = f.indexOf(msg.payload[0]); const y = 8 - parseInt(msg.payload[1]);
            const s = document.querySelector(`.square[data-x="${x}"][data-y="${y}"]`);
            if (s) s.classList.add('check-highlight');
        }
        else if (msg.type === 'GAME_OVER') {
            document.getElementById('game-over').style.display = 'block';
            document.getElementById('game-over').innerText = msg.payload;
        }
        else if (msg.type === 'PROMOTION_REQUIRED') this.showPromotionModal();
        else if (msg.type === 'INVALID') this.clearSelection();

        // [新增] 处理最佳走法显示
        if (msg.type === 'BEST_MOVE') {
            const moveText = msg.payload;
            const textBox = document.getElementById('best-move-text');
            if (document.getElementById('ai-toggle').checked) {
                // 如果后端发来 "Move: e2e4", 我们显示 "建议: e2e4"
                textBox.innerText = "Best Move: " + moveText;
                // 这里可以扩展显示评分，如果C++传回来的话
            }
        }
    }

    playSound(name) {
        let filename = "Move.mp3";
        switch (name) {
            case "Move": filename = "Move.mp3"; break;
            case "Capture": filename = "Capture.mp3"; break;
            case "Check": filename = "Check.mp3"; break;
            case "Checkmate": filename = "Checkmate.mp3"; break;
            case "Draw": filename = "LowTime.mp3"; break;
            case "Error": filename = "Error.mp3"; break;
            default: filename = "Move.mp3";
        }
        const path = "source/sound/standard/" + filename;
        const audio = new Audio(path);
        audio.play().catch(e => console.log("Sound error: " + path, e));
    }

    addMoveToTree(san, fen) {
        let existingChild = this.currentNode.children.find(c => c.san === san);
        if (existingChild) {
            if (this.currentNode) this.currentNode.lastChild = existingChild;
            this.currentNode = existingChild;
        } else {
            let turn = this.currentNode.turnNum;
            let color = this.currentNode.color === 'w' ? 'b' : 'w';
            if (color === 'w') turn++;
            let newNode = new MoveNode(this.nodeCounter++, fen, san, this.currentNode, color, turn);
            this.currentNode.children.push(newNode);
            this.currentNode.lastChild = newNode;
            this.currentNode = newNode;
        }
        this.renderTree();
    }

    jumpToNode(node) {
        this.currentNode = node;
        this.sendCmd("SET_FEN:" + node.fen);
        this.renderTree();
    }

    renderTree() {
        const moveListEl = document.getElementById('move-list');
        const variationsEl = document.getElementById('variations-box');
        moveListEl.innerHTML = '';
        variationsEl.innerHTML = '';

        let mainLinePath = [];
        let ptr = this.rootNode;
        while (ptr.children.length > 0) {
            ptr = ptr.children[0];
            mainLinePath.push(ptr);
        }

        let activePath = [];
        let temp = this.currentNode;
        while (temp !== this.rootNode) {
            activePath.unshift(temp);
            temp = temp.parent;
        }

        let divergenceIndex = -1;
        let onMainLine = true;

        const len = Math.min(activePath.length, mainLinePath.length);
        for (let i = 0; i < len; i++) {
            if (activePath[i] !== mainLinePath[i]) {
                onMainLine = false;
                divergenceIndex = i;
                break;
            }
        }

        if (onMainLine && activePath.length > mainLinePath.length) {
            onMainLine = false;
            divergenceIndex = mainLinePath.length;
        }

        let rowEl = null;
        mainLinePath.forEach((node, index) => {
            if (node.color === 'w') {
                rowEl = document.createElement('div');
                rowEl.className = 'move-row';
                const idxEl = document.createElement('div');
                idxEl.className = 'move-index';
                idxEl.innerText = node.turnNum + ".";
                rowEl.appendChild(idxEl);

                let isActive = (node === this.currentNode);
                let isInActivePath = activePath.includes(node);

                rowEl.appendChild(this.createMainLineMove(node, isActive, isInActivePath && !onMainLine && node === activePath[activePath.length - 1]));

                const placeholder = document.createElement('div');
                rowEl.appendChild(placeholder);
                moveListEl.appendChild(rowEl);
            } else {
                if (rowEl) {
                    let isActive = (node === this.currentNode);
                    let isInActivePath = activePath.includes(node);
                    rowEl.lastChild.replaceWith(this.createMainLineMove(node, isActive, isInActivePath && !onMainLine && node === activePath[activePath.length - 1]));
                }
            }
        });

        let displayNodes = [];
        let showVariationPanel = false;

        if (!onMainLine) {
            showVariationPanel = true;
            if (divergenceIndex !== -1) {
                for (let i = divergenceIndex; i < activePath.length; i++) {
                    displayNodes.push(activePath[i]);
                }
            }
        }

        let branchExtPtr = this.currentNode;
        while (branchExtPtr.children.length > 0) {
            let next = branchExtPtr.lastChild;
            if (!next || !branchExtPtr.children.includes(next)) {
                next = branchExtPtr.children[0];
            }
            branchExtPtr = next;
            displayNodes.push(branchExtPtr);
        }

        if (onMainLine) {
            if (displayNodes.length > 0) {
                let hasDeviation = displayNodes.some(n => !mainLinePath.includes(n));
                if (hasDeviation) {
                    showVariationPanel = true;
                }
            }
        }

        if (showVariationPanel && displayNodes.length > 0) {
            const info = document.createElement('div');
            info.style.marginBottom = '5px';
            info.style.color = '#666';
            info.innerText = "Variation History:";
            variationsEl.appendChild(info);

            for (let i = 0; i < displayNodes.length; i++) {
                const node = displayNodes[i];

                if (node.color === 'w' || i === 0) {
                    const idxSpan = document.createElement('span');
                    idxSpan.className = 'branch-index';
                    if (node.color === 'w') idxSpan.innerText = node.turnNum + ".";
                    else idxSpan.innerText = node.turnNum + "...";
                    variationsEl.appendChild(idxSpan);
                }

                const moveSpan = document.createElement('span');
                moveSpan.className = 'branch-text-move' + (node === this.currentNode ? ' active' : '');
                moveSpan.innerText = node.san;
                moveSpan.onclick = () => this.jumpToNode(node);
                moveSpan.oncontextmenu = (e) => this.showCtxMenu(e, node, node.parent, node.parent.children.indexOf(node));

                const mateTag = this.getMateTag(node);

                variationsEl.appendChild(moveSpan);
                if (mateTag) variationsEl.appendChild(mateTag);
            }
            variationsEl.scrollTop = variationsEl.scrollHeight;
        } else {
            variationsEl.innerText = "";
        }
    }

    createMainLineMove(node, isActive, isDeviationPoint) {
        const el = document.createElement('div');
        el.className = 'move-san';
        if (isActive) el.classList.add('active');
        if (isDeviationPoint) el.classList.add('deviation');

        el.innerText = node.san;
        const mateTag = this.getMateTag(node);
        if (mateTag) el.appendChild(mateTag);

        el.onclick = () => this.jumpToNode(node);
        el.oncontextmenu = (e) => this.showCtxMenu(e, node, node.parent, node.parent.children.indexOf(node));
        return el;
    }

    getMateTag(node) {
        if (node.san.includes('#')) {
            const tag = document.createElement('span');
            tag.className = 'mate-tag';
            if (node.color === 'w') tag.innerText = "WCM";
            else tag.innerText = "BCM";
            return tag;
        }
        return null;
    }

    showCtxMenu(e, node, parent, childIndex) {
        e.preventDefault();
        const menu = document.getElementById('context-menu');
        menu.style.display = 'block';
        menu.style.left = e.pageX + 'px';
        menu.style.top = e.pageY + 'px';
        menu.innerHTML = '';

        this.addCtxItem(menu, "Force variation (Play new move)", () => {
            if (parent) this.jumpToNode(parent);
        });

        this.addCtxItem(menu, "Delete from here", () => {
            if (parent) {
                parent.children.splice(childIndex, 1);
                if (parent.lastChild === node) parent.lastChild = null;
                if (this.isDescendant(node, this.currentNode) || this.currentNode === node) this.jumpToNode(parent);
                else this.renderTree();
            }
        });

        if (childIndex !== 0) {
            this.addCtxItem(menu, "Promote to Main Line", () => {
                parent.children = [node];
                parent.lastChild = node;
                this.renderTree();
            });
        }
    }

    addCtxItem(menu, text, action) {
        const div = document.createElement('div');
        div.className = 'ctx-item';
        div.innerText = text;
        div.onclick = () => { action(); menu.style.display = 'none'; };
        menu.appendChild(div);
    }

    isDescendant(ancestor, node) {
        while (node.parent) {
            if (node.parent === ancestor) return true;
            node = node.parent;
        }
        return false;
    }

    navStart() { this.jumpToNode(this.rootNode); }

    navPrev() {
        if (this.currentNode.parent) {
            let isMainLineChild = (this.currentNode.parent.children[0] === this.currentNode);
            if (!isMainLineChild) {
                this.currentNode.parent.lastChild = this.currentNode;
            }
            this.jumpToNode(this.currentNode.parent);
        }
    }

    navNext() {
        if (this.currentNode.lastChild && this.currentNode.children.includes(this.currentNode.lastChild)) {
            this.jumpToNode(this.currentNode.lastChild);
        } else if (this.currentNode.children.length > 0) {
            this.jumpToNode(this.currentNode.children[0]);
        }
    }

    navEnd() {
        let ptr = this.currentNode;
        while (ptr.children.length > 0) {
            if (ptr.lastChild && ptr.children.includes(ptr.lastChild)) ptr = ptr.lastChild;
            else ptr = ptr.children[0];
        }
        this.jumpToNode(ptr);
    }

    onSquareClick(x, y) {
        const sq = document.querySelector(`.square[data-x="${x}"][data-y="${y}"]`);
        const files = ['a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'];

        if (sq.classList.contains('valid-move')) {
            const fromX = this.selectedSquare.dataset.x;
            const fromY = this.selectedSquare.dataset.y;
            this.sendCmd(`MOVE:${files[fromX]}${8 - fromY}${files[x]}${8 - y}`);
            this.clearSelection();
            return;
        }
        if (this.selectedSquare && this.selectedSquare.dataset.x == x && this.selectedSquare.dataset.y == y) {
            this.clearSelection(); return;
        }
        if (sq.querySelector('.piece')) {
            this.clearSelection();
            this.selectedSquare = sq;
            sq.classList.add('selected');
            this.sendCmd(`GET_MOVES:${files[x]}${8 - y}`);
        } else {
            this.clearSelection();
        }
    }

    clearSelection() {
        if (this.selectedSquare) this.selectedSquare.classList.remove('selected');
        this.selectedSquare = null;
        document.querySelectorAll('.valid-move').forEach(el => { el.classList.remove('valid-move'); el.classList.remove('capture'); });
    }

    renderFen(fen) {
        if (this.fenInput) this.fenInput.value = fen;

        document.querySelectorAll('.piece').forEach(e => e.remove());
        document.querySelectorAll('.check-highlight').forEach(e => e.classList.remove('check-highlight'));
        document.getElementById('game-over').style.display = 'none';

        const [position, turn] = fen.split(' ');
        this.isWhiteTurn = (turn === 'w');

        const rows = position.split('/');
        for (let y = 0; y < 8; y++) {
            let x = 0;
            for (let char of rows[y]) {
                if (/\d/.test(char)) x += parseInt(char);
                else {
                    const pDiv = document.createElement('div');
                    pDiv.className = 'piece';
                    const color = (char === char.toUpperCase()) ? 'w' : 'b';
                    const type = char.toUpperCase();
                    pDiv.style.backgroundImage = `url('source/piece/${this.currentPieceSet}/${color}${type}.${this.currentExt}')`;
                    const sq = document.querySelector(`.square[data-x="${x}"][data-y="${y}"]`);
                    if (sq) sq.appendChild(pDiv);
                    x++;
                }
            }
        }
    }

    updateLayout() {
        const sidebarWidth = 320;
        // 增加底部留白，确保 FEN 输入框不被切断
        const vPadding = 120;
        const size = Math.min(window.innerHeight - vPadding, window.innerWidth - sidebarWidth - 60);
        const finalSize = Math.max(300, size);
        this.boardEl.style.width = finalSize + 'px';
        this.boardEl.style.height = finalSize + 'px';

        if (this.fenInput) this.fenInput.style.width = finalSize + 'px';
    }

    sendCmd(cmd) { if (window.chrome && window.chrome.webview) window.chrome.webview.postMessage(cmd); }

    resetBoard() {
        this.rootNode = new MoveNode(0, this.START_FEN, "Start");
        this.currentNode = this.rootNode;
        this.nodeCounter = 1;
        this.sendCmd("SET_FEN:" + this.START_FEN);
        this.renderTree();
    }

    showPromotionModal() {
        const modal = document.getElementById('promotion-modal');
        modal.innerHTML = '';
        ['q', 'r', 'b', 'n'].forEach(p => {
            const div = document.createElement('div');
            div.className = 'promo-option';
            const color = this.isWhiteTurn ? 'w' : 'b';
            div.style.backgroundImage = `url('source/piece/${this.currentPieceSet}/${color}${p.toUpperCase()}.${this.currentExt}')`;
            div.onclick = () => { this.sendCmd(`PROMOTE:${p}`); modal.style.display = 'none'; };
            modal.appendChild(div);
        });
        modal.style.display = 'block';
    }

    changeBoardTheme(t) { this.boardEl.className = 'theme-' + t; localStorage.setItem('boardTheme', t); }
    changePieceTheme(s) { this.currentPieceSet = s; this.currentExt = (s === 'icpieces') ? 'svg' : 'png'; localStorage.setItem('pieceTheme', s); this.renderFen(this.currentNode.fen); }
}

// 初始化应用
const chessApp = new ChessApp();
// 暴露给全局以便 HTML onclick 调用
window.chessApp = chessApp;
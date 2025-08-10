const Zobrist = require('./zobrist').Zobrist
const zobrist = new Zobrist()

//====== 以下 server/private/javascripts/game/turnBased/go.jsからコピー
//====== ただし、positionToBoardだけ改変

// B:1
// W:2

const dy = [1, 0, -1, 0]
const dx = [0, 1, 0, -1]

const memo = new Array(19)
const clearMemo = function(size) {
    for (let i = 0; i < size; i++)
        memo[i] = 0
}

// [color(0/1), tx, ty]
const moveToNotation = function(move) {
    const color = move[0] == 0 ? 'B' : 'W'
    return color + '[' + (move[1] == 'pass' ? '' : String.fromCharCode(97 + move[1], 97 + move[2])) + ']'
}

const passToNotation = function(teban) {
    const color = teban == 0 ? 'B' : 'W'
    return color + '[' + ']'
}

const isPass = function(move) {
    return move && move.slice(1, 3) == '[]'
}

const notationGetTo = function(move) {
    return [move.charCodeAt(2) - 97, move.charCodeAt(3) - 97]
}

const initBoard = function(size, handicap) {
    const res = []
    for (let y = 0; y < size; y++) {
        const t = []
        for (let x = 0; x < size; x++) {
            t.push(0)
        }
        res.push(t)
    }
    
    // cg;gc
    if (handicap) {
        const points = handicap.split(';')
        for (let i = 0; i < points.length; i++) {
            const xx = notationToNumber(points[i][0])
            const yy = notationToNumber(points[i][1])
            res[yy][xx] = 1
        }
    }
    
    return res
}

// SGF形式を仮定
// B[cd] W[df] ..
const positionToBoard = function(position, checkRepetition) {
    const size = position.size
    const board = initBoard(size, position.handicap)
    const age = [0, 0]
    const moves = position.moves || []
    const depth = moves.length
    let ko = null
    let finishStatus = null
    let zhash = 0
    let  zhist = []
    let passNum = [0, 0]
    
    for (let i = 0; i < depth; i++) {
        const move = moves[i].m
        
        if (checkRepetition) {
            // 30手を超えた繰り返し手順はないだろう
            if (depth - i <= 30) {
                zhist.push([zhash, age[0] - age[1]])
            }
        }
        
        if (isPass(move)) {
            passNum[i&1] += 1
            continue
        }
        
        if (move) {
            if (move.length != 5)
                throw 'Wrong format:' + move
            const color = move[0] == 'B' ? 1 : 2
            const x = notationToNumber(move[2])
            const y = notationToNumber(move[3])
            board[y][x] = color
            
            const picked = boardPickupStonesFromXY(board, age, color, x, y)
            
            // 最終手についてはこうの候補となるかチェック
            // １石取り＆置いた石の周りに同色の石がないという条件
            if (i == moves.length - 1) {
                if (picked == 1) {
                    let ok = true
                    for (let d = 0; d < 4; d++) {
                        const xx = x + dx[d], yy = y + dy[d]
                        if (0 <= xx && xx < size && 0 <= yy && yy < size && board[yy][xx] == color) {
                            ok = false
                            break
                        }
                    }
                    if (ok) {
                        ko = [x, y]
                    }
                }
            }
            
            if (checkRepetition) {
                if (picked > 0) {
                    // 再計算
                    zhash = 0
                    for (let yy = 0; yy < size; yy++) {
                        for (let xx = 0; xx < size; xx++) {
                            const s = board[yy][xx]
                            if (s > 0)
                                zhash ^= zobrist.get(xx, yy, s-1)
                        }
                    }
                }
                else {
                    zhash ^= zobrist.get(x, y, color-1)
                }
            }
        }
        
        if (moves[i].s) {
            finishStatus = moves[i].s
            break
        }
    }
    
    let rep = 0 // 単純反復:1 黒無限利益:+2 白無限利益:-2
    
    if (zhash != 0) {
        // 一番単純な2子捨てて1子取り返しで手番は変わるが3手反復の形をチェック
        // いきなりだと問題になりそうなので2度目(≒8手以上)で
        for (let i = 8; i < zhist.length; i += 2) {
            if (zhash == zhist[zhist.length-i][0]) {
                const pa = zhist[zhist.length-i][1]
                if (pa < age[0] - age[1]) {
                    rep = 2
                }
                else if (pa > age[0] - age[1]) {
                    rep = -2
                }
                break
            }
        }
        if (rep == 0) {
            // 囲碁の最短繰り返しは4手(長生)
            // これもあえて8手からチェック
            for (let i = 8; i < zhist.length; i += 2) {
                if (zhash == zhist[zhist.length-i][0] && zhist[zhist.length-i][1] == age[0] - age[1]) {
                    rep = 1
                    break
                }
            }
        }
    }
    
    const res = {
        t: moves.length & 1, b: board, depth: moves.length, agehama: age, size: size, ko: ko, finishStatus: finishStatus,
        passNum:passNum
    }
    if (rep) {
        res.rep = rep
    }
    return res
}

const positionToBoardPartial = function(position, board, depthStart, depthMax) {
    const size = position.size
    
    if (!board)
        board = initBoard(size, position.handicap)
    const age = [0, 0]
    const moves = position.moves || []
    if (depthMax > moves.length)
        depthMax = moves.length
    let ko = null
    let finishStatus = null
    
    for (let i = depthStart; i < depthMax; i++) {
        const move = moves[i].m
        
        if (isPass(move))
            continue
        
        if (move) {
            if (move.length != 5)
                throw 'Wrong format'
            const color = move[0] == 'B' ? 1 : 2
            const x = notationToNumber(move[2])
            const y = notationToNumber(move[3])
            board[y][x] = color
            
            const picked = boardPickupStonesFromXY(board, age, color, x, y)
            
            // 最終手についてはこうの候補となるかチェック
            // １石取り＆置いた石の周りに同色の石がないという条件
            if (i == moves.length - 1) {
                if (picked == 1) {
                    let ok = true
                    for (let d = 0; d < 4; d++) {
                        const xx = x + dx[d], yy = y + dy[d]
                        if (0 <= xx && xx < size && 0 <= yy && yy < size && board[yy][xx] == color) {
                            ok = false
                            break
                        }
                    }
                    if (ok) {
                        ko = [x, y]
                    }
                }
            }
        }
        
        if (moves[i].s) {
            finishStatus = moves[i].s
            break
        }
    }
    
    const rep = 0 // 単純反復:1 黒無限利益:+2 白無限利益:-2
    
    const res = {t: moves.length & 1, b: board, depth: moves.length, agehama: age, size: size, ko: ko, finishStatus: finishStatus}
    if (rep) {
        res.rep = rep
    }
    return res
}

// board[y][x]がcolorにとって死んでいるか(3-colorで囲まれているか)
// ただし取り返しは考えない
const boardIsDeadPointShallow = function(b, x, y, color) {
    const size = b.length
    
    if (memo[y] & 1<<x)
        return 1
    
    if (b[y][x] == 0)
        return 0
    
    if (b[y][x] == 3 - color)
        return 1
    
    memo[y] |= 1<<x
    
    for (let d = 0; d < 4; d++) {
        const yy = y + dy[d]
        const xx = x + dx[d]
        if (0 <= yy && yy < size && 0 <= xx && xx < size && boardIsDeadPointShallow(b, xx, yy, color) == 0) {
            return 0
        }
    }
    
    return 1
}

// colorによる(x,y)打ちが自殺手か
const boardIsSuicide = function(b, x, y, color) {
    // assert b[y][x] == 0
    if (b[y][x] != 0) return 0
    
    let res = 0
    const size = b.length
    
    b[y][x] = color
    clearMemo(size)
    res = boardIsDeadPointShallow(b, x, y, color)
    if (res) {
        // (x,y)の近傍で逆に取り返される石があるかどうかチェック
        for (let d = 0; d < 4; d++) {
            const xx = x + dx[d]
            const yy = y + dy[d]
            if (0 <= yy && yy < size && 0 <= xx && xx < size && b[yy][xx] == 3 - color) {
                clearMemo(size)
                if (boardIsDeadPointShallow(b, xx, yy, 3 - color)) {
                    res = 0
                    break
                }
            }
        }
    }
    b[y][x] = 0
    return res
}

// (fx,fy)にcolorを置くことにより取れる石を取り上げる
// 幅優先探索で
const boardPickupStonesFromXY = function(b, age, color, fx, fy) {
    const size = b.length
    const org = b[fy][fx]
    let res = 0
    b[fy][fx] = color
    for (let d = 0; d < 4; d++) {
        const xx = fx + dx[d], yy = fy + dy[d]
        if (0 <= xx && xx < size && 0 <= yy && yy < size && b[yy][xx] == 3 - color) {
            clearMemo(size)
            res += boardPickupStonesConnectedToXY(b, age, color, xx, yy)
        }
    }
    b[fy][fx] = org
    return res
}

// colorにより取り上げられる(fx,fy)に連結する一連の石を取り上げる(fx,fy)==3-color
const boardPickupStonesConnectedToXY = function(b, age, color, fx, fy) {
    const size = b.length
    let q = []
    let dead = []
    
    q.push(fy * 32 + fx)
    memo[fy] |= 1<<fx
    
    while (q.length > 0) {
        const xy = q.pop()
        const y = xy >> 5
        const x = xy & 31
        // assert(b[y][x] == 3 - color)
        
        dead.push(xy)
        
        let finished = false
        
        for (let d = 0; d < 4; d++) {
            const xx = x + dx[d], yy = y + dy[d]
            if (0 <= xx && xx < size && 0 <= yy && yy < size) {
                if (b[yy][xx] == 0) {
                    dead = []
                    finished = true
                    break
                }
                if (b[yy][xx] == color)
                    continue
                if (memo[yy] & 1<<xx)
                    continue
                
                q.push(yy * 32 + xx)
                memo[yy] |= 1<<xx
            }
        }
        
        if (finished) break
    }
    
    for (let i = 0; i < dead.length; i++) {
        const y = dead[i] >>> 5
        const x = dead[i] & 31
        b[y][x] = 0
    }
    age[color-1] += dead.length
    return dead.length
}

// (kx, ky)がこう候補でcolorを(x, y)に置く手がこうの取り返しか
const boardIsKoRecapture = function(b, kx, ky, color, x, y) {
    const size = b.length
    if (Math.abs(kx - x) + Math.abs(ky - y) != 1) return false
    for (let d = 0; d < 4; d++) {
        const xx = kx + dx[d], yy = ky + dy[d]
        if (0 <= xx && xx < size && 0 <= yy && yy < size) {
            if (!(xx == x && yy == y) && b[yy][xx] != color)
                return false
        }
    }
    return true
}

// misc
const notationToNumber = function(notation) {
    return notation.charCodeAt(0) - 97
}

//====== ここまでコピー

// B[]とか
const notationIsPass = function(move) {
    if (move.match(/[BW]\[\]/))
        return true
    return false
}


// 超適当に(x,y)の位置にcolor(1/2)を置く価値を算出
const boardValueOfPoint = function(b, color, x, y) {
    const size = b.length
    let base = 100
    if (x == 0 || x == size - 1 || y == 0 || y == size - 1)
        base = 1
    else if (x == 1 || x == size - 2 || y == 0 || y == size - 2)
        base = 4
    
    let me = 0
    let opp = 0
    for (let yy = y - 1; yy <= y + 1; yy++) {
        if (yy < 0 || yy >= size) continue
        for (let xx = x - 1; xx <= x + 1; xx++) {
            if (xx < 0 || xx >= size) continue
            if (xx == x && yy == y) continue
            if (b[yy][xx] == color) me++
            if (b[yy][xx] == 3 - color) opp++
        }
    }
    
    // だんごっぽい
    if (me >= 2 && opp == 0) {
        return -1
    }
    
    // 自殺手っぽい
    if (opp >= 3 && me <= 1) {
        return -1
    }
    
    // 8近傍の相手の石の数
    // 0, 1 => good
    // 3以上 => やばそう
    if (opp >= 3)
        base /= 2
    
    // 8近傍の自分の石の数
    // 2以上 => 多すぎ
    // 4以上 => 最悪
    if (me >= 2) {
        base /= 2
        if (me >= 3)
            base /= 16
    }
    
    return base
}

const positionIsLegalMove = function(position, move) {
    if (!move || isPass(move)) return true
    let color
    if (move[0] == 'B')
        color = 1
    else if (move[0] == 'W')
        color = 2
    else
        return false
    
    if (((position.moves || []).length & 1) + 1 != color)
        return false
    
    const board = positionToBoard(position, false)
    const b = board.b
    const x = notationToNumber(move[2])
    const y = notationToNumber(move[3])
    if (b[y][x] != 0)
        return false
    if (boardIsSuicide(b, x, y, color))
        return false
    if (board.ko && boardIsKoRecapture(b, board.ko[0], board.ko[1], color, x, y))
        return false
    return true
}

// genRandomMove
// trial回randomに位置を決めて見つからなかったらあきらめる
const genRandomMove = function(position, teban, trial) {
    const board = positionToBoard(position, false)
    const b = board.b
    const size = position.size
    while (trial -- > 0) {
        let s = 0
        let cand = []
        
        for (let y = 0; y < size; y++)
            for (let x = 0; x < size; x++) {
                if (b[y][x] == 0) {
                    const v = boardValueOfPoint(b, teban + 1, x, y)
                    if (v <= 0)
                        continue
                    if (boardIsSuicide(b, x, y, teban + 1))
                        continue
                    if (board.ko && boardIsKoRecapture(b, board.ko[0], board.ko[1], teban + 1, x, y))
                        continue
                
                    s += v
                    cand.push([x, y, v])
                }
            }
        let r = Math.random() * s
        for (let i = 0; i < cand.length; i++) {
            const x = cand[i][0], y = cand[i][1], w = cand[i][2]
            r -= w
            if (r < 1e-9) {
                return moveToNotation([teban, x, y])
            }
        }
    }
    return null
}

// 一方が全滅に近くなったらTKO
// 黒勝ち:+1, 白勝ち:-1
// 同型:+2
// 無限損同型:黒勝ち+3, 白勝ち-3
// その他:0
// パスの数を石の数に数える
const isTKOorRepetition = function(position) {
    const size = position.size
    const length = position.moves.length
    let bc = 0, wc = 0
    
    if (length * 5 < size * size)
        return 0
    
    const board = positionToBoard(position, true)
    if (board.rep == 1)
        return 2
    if (board.rep == 2)
        return 3
    if (board.rep == -2)
        return -3
    
    // 効率の悪い石(=8方自分の石)は数えない
    for (let y = 0; y < size; y++)
        for (let x = 0; x < size; x++) {
            let bad
            const color = board.b[y][x]
            if (color == 1 || color == 2) {
                bad = true
                for (let yy = y-1; yy <= y+1; yy++) {
                    if (yy < 0) continue
                    if (yy >= size) break
                    for (let xx = x-1; xx <= x+1; xx++) {
                        if (xx < 0) continue
                        if (xx >= size) break
                        if (board.b[yy][xx] != color) {
                            bad = false
                            break
                        }
                    }
                }
                if (!bad) {
                    if (color == 1) bc++
                    else wc++
                }
            }
        }
    
    // さらに一方が連続パス、他方が無意味な自陣打ちというケース対策で、
    // passの数を石数に加える
    bc += board.passNum[0]
    wc += board.passNum[1]
    
    if (wc == 0 && bc * 10 >= size * size) return +1
    if (bc == 0 && wc * 10 >= size * size) return -1
    
    // 4:1, [9x9]15:4 [13x13]33:8 [19x19]72:18
    if (wc * 20 <= size * size && bc * 5 >= size * size) return +1
    if (bc * 20 <= size * size && wc * 5 >= size * size) return -1
    
    // 3:1, [9x9]27:9 [13x13]56:18 [19x19]120:41
    if (wc * 9 <= size * size && bc * 3 >= size * size) return +1
    if (bc * 9 <= size * size && wc * 3 >= size * size) return -1
    
    // 2:1, [9x9]40:20 [13x13]84:42 [19x19]180:90
    if (wc *  4 <= size * size && bc * 2 >= size * size) return +1
    if (bc *  4 <= size * size && wc * 2 >= size * size) return -1
    
    return 0
}

// 例)C8
// x方向はA,B,C,...,G,H,J (Iは飛ばす)
// y方向は9,8,7,...1
const gtpToX = function(gtp) {
    let x = (gtp.charCodeAt(0) | 32) - 97
    if (x >= 8) x--
    return x
}

const gtpToY = function(gtp, size) {
    let y = gtp.charCodeAt(1) - 48
    if (gtp.length == 3)
        y = y * 10 + (gtp.charCodeAt(2) - 48)
    return size - y
}

// 死石情報を元に勢力図を計算
// deads:['D9', 'C8']
// (x,y) => y*32+x
// {score:+8.5, b:[xy1, xy2, ..], w:[]}
const calcFinalStatusFromDeads = function(position, komi, deads) {
    const size = position.size
    let orgV, newV
    const tbl = Array(size)
    for (let y = 0; y < size; y++) {
        tbl[y] = Array(size)
        for (let x = 0; x < size; x++)
            tbl[y][x] = 0
    }
    const board = positionToBoard(position, false)
    const b = board.b
    let changed
    
    if (deads) {
        // 死石は反対色の石がある状態と同じとしてよい
        for (let i = 0; i < deads.length; i++) {
            const dead = deads[i].trim()
            if (dead.length < 2) continue
            const x = gtpToX(dead)
            const y = gtpToY(dead, size)
            if (b[y][x] != 0)
                b[y][x] = 3 - b[y][x]
        }
    }
    
    for (let y = 0; y < size; y++) {
        for (let x = 0; x < size; x++) {
            tbl[y][x] = b[y][x]
        }
    }
    
    do {
        changed = false
        for (let y = 0; y < size; y++) {
            for (let x = 0; x < size; x++) {
                if (tbl[y][x] != 0) {
                    for (let d = 0; d < 4; d++) {
                        const xx = x + dx[d]
                        const yy = y + dy[d]
                        if (0 <= xx && xx < size && 0 <= yy && yy < size) {
                            if (b[yy][xx] == 0) {
                                orgV = tbl[yy][xx]
                                newV = orgV | tbl[y][x]
                                if (newV != orgV) {
                                    changed = true
                                    tbl[yy][xx] = newV
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    while (changed)
    
    let score = -komi
    let black = []
    let white = []
    for (let y = 0; y < size; y++) {
        for (let x = 0; x < size; x++) {
            if (tbl[y][x] == 1) {
                black.push(y * 32 + x)
                score += 1
            }
            else if (tbl[y][x] == 2) {
                white.push(y * 32 + x)
                score -= 1
            }
        }
    }
    
    return {score: score, b: black, w: white}
}

//
// renju
//
function MOVE_X(move) {return (move)&31}
function MOVE_Y(move) {return (move)>>5}
function MOVE(x, y) { return ((y)<<5) + (x)}

const _transpose = function(trans, x, y) {
    const S = 15
    if (trans == 0) {
        return [x, y]
    }
    else if (trans == 1) {
        return [x, S-1-y]
    }
    else if (trans == 2) {
        return [S-1-x, y]
    }
    else if (trans == 3) {
        return [S-1-x, S-1-y]
    }
    else if (trans == 4) {
        return [y, x]
    }
    else if (trans == 5) {
        return [S-1-y, x]
    }
    else if (trans == 6) {
        return [y, S-1-x]
    }
    else {
        return [S-1-y, S-1-x]
    }
}

const openingDef = {
    // 間接打ち
    // 1I (長星)
    'o_1I': [MOVE(7,7), MOVE(8,6), MOVE(9,5)],
    // 2I (峡月)
    'o_2I': [MOVE(7,7), MOVE(8,6), MOVE(9,6)],
    // 3I (恒星)
    'o_3I': [MOVE(7,7), MOVE(8,6), MOVE(9,7)],
    // 4I (水月)
    'o_4I': [MOVE(7,7), MOVE(8,6), MOVE(9,8)],
    // 5I (流星)
    'o_5I': [MOVE(7,7), MOVE(8,6), MOVE(9,9)],
    // 6I (雲月)
    'o_6I': [MOVE(7,7), MOVE(8,6), MOVE(8,7)],
    // 7I (浦月)
    'o_7I': [MOVE(7,7), MOVE(8,6), MOVE(8,8)],
    // 8I (嵐月)
    'o_8I': [MOVE(7,7), MOVE(8,6), MOVE(8,9)],
    // 9I (銀月)
    'o_9I': [MOVE(7,7), MOVE(8,6), MOVE(7,8)],
    // 10I (明星)
    'o_10I': [MOVE(7,7), MOVE(8,6), MOVE(7,9)],
    // 11I (斜月)
    'o_11I': [MOVE(7,7), MOVE(8,6), MOVE(6,8)],
    // 12I (名月)
    'o_12I': [MOVE(7,7), MOVE(8,6), MOVE(6,9)],
    // 13I (彗星)
    'o_13I': [MOVE(7,7), MOVE(8,6), MOVE(5,9)],
    
    // 直接打ち
    // 1D (寒星)
    'o_1D': [MOVE(7,7), MOVE(7,6), MOVE(7,5)],
    // 2D (渓月)
    'o_2D': [MOVE(7,7), MOVE(7,6), MOVE(8,5)],
    // 3D (疎星)
    'o_3D': [MOVE(7,7), MOVE(7,6), MOVE(9,5)],
    // 4D (花月)
    'o_4D': [MOVE(7,7), MOVE(7,6), MOVE(8,6)],
    // 5D (残月)
    'o_5D': [MOVE(7,7), MOVE(7,6), MOVE(9,6)],
    // 6D (雨月)
    'o_6D': [MOVE(7,7), MOVE(7,6), MOVE(8,7)],
    // 7D (金星)
    'o_7D': [MOVE(7,7), MOVE(7,6), MOVE(9,7)],
    // 8D (松月)
    'o_8D': [MOVE(7,7), MOVE(7,6), MOVE(7,8)],
    // 9D (丘月)
    'o_9D': [MOVE(7,7), MOVE(7,6), MOVE(8,8)],
    // 10D (新月)
    'o_10D': [MOVE(7,7), MOVE(7,6), MOVE(9,8)],
    // 11D (瑞星)
    'o_11D': [MOVE(7,7), MOVE(7,6), MOVE(7,9)],
    // 12D (山月)
    'o_12D': [MOVE(7,7), MOVE(7,6), MOVE(8,9)],
    // 13D (遊星)
    'o_13D': [MOVE(7,7), MOVE(7,6), MOVE(9,9)],
    
}

// 最初のn手の珠型をチェック
const _getRenjuOpeningSub = function(moves, n) {
    const board = []
    const board2 = []
    for (let i = 0; i < 15; i++) {
        board.push(0)
        board2.push(0)
    }
    
    const depth = moves.length
    if (depth >= n) {
        for (let i = 0; i < n; i++) {
            const move = moves[i]
            if (move.length != 5)
                return ''
            const x = notationToNumber(move[2])
            const y = notationToNumber(move[3])
            board[y] |= 1 << (2 * x + (i&1))
        }
        for (let opening in openingDef) {
            const moves = openingDef[opening]
            if (moves.length != n) continue
            for (let trans = 0; trans < 8; trans++) {
                for (let j = 0; j < 15; j++)
                    board2[j] = 0
                for (let i = 0; i < moves.length; i++) {
                    const x = MOVE_X(moves[i])
                    const y = MOVE_Y(moves[i])
                    const tmp = _transpose(trans, x, y)
                    const xx = tmp[0], yy = tmp[1]
                    board2[yy] |= 1 << (2 * xx + (i&1))
                }
                let ok = true
                for (let i = 0; i < 15; i++)
                    if (board[i] != board2[i]) {
                        ok = false; break
                    }
                if (ok)
                    return opening
            }
        }
    }
    return ''
}

// positionからmoveを打った後で判断
// 通常は、
// 2手打たれた状態 -> moveで珠形決定
// 3手打たれた状態 -> vs珠形
// 交代打ち
// 1手で珠形決定して、2手目で黒を取るか白を取るかでvsかどうかが決まる
const getRenjuOpening = function(position, move) {
    if (!position.moves || position.moves.length >= 4)
        return ''
    const moves = []
    // 1手目 提示
    // 2手目 QSLB -> 2手目打つ人が黒 3手目打つ人がvs-..
    // 2手目 QSLW -> 2手目打つ人がvs- 3手目打つ人が黒
    if (position.rule == 'SWAP1') {
        if (position.moves.length == 0 || position.moves.length > 2) {
            return ''
        }
        let prefix = ''
        if (position.moves.length == 1) {
            if (move.startsWith('QSLW')) {
                prefix = 'vs-'
            }
        }
        else {
            // assert length == 2
            if (position.moves[1].m.startsWith('QSLB')) {
                prefix = 'vs-'
            }
        }
        // QPR[aa,bb,cc]
        let tb = 0
        let t = ''
        let start = false
        const propose = position.moves[0].m
        for (let i = 0; i < propose.length; i++) {
            const c = propose[i]
            if (c == '[') {
                start = true
            }
            else if (c == ',' || c == ']') {
                moves.push((tb == 0 ? 'B' : 'W') + '[' + t + ']')
                t = ''
                tb ^= 1
            }
            else {
                if (start) {
                    t += c
                }
            }
        }
        const opening = _getRenjuOpeningSub(moves, 3)
        if (opening != '') {
            return prefix + opening
        }
    }
    else {
        const moves = position.moves.map(x => x.m)
        moves.push(move)
        const depth = moves.length
        if (depth == 3) {
            return _getRenjuOpeningSub(moves, 3)
        }
        else if (depth == 4) {
            // 3手目までの珠型に対してvs-..
            const opening = _getRenjuOpeningSub(moves, 3)
            if (opening != '') {
                return 'vs-' + opening
            }
        }
    }
    return ''
}

// 100手の判断
// スワップ等を考慮して100手Drawに到達しているか
const DRAW_THRES = 100
const renjuIsDraw = function(position) {
    if (!position.moves || position.moves.length < DRAW_THRES - 10)
        return false
    let length = position.moves.length + 1
    // 0手目で3手進み、1手目で黒選択の場合は-1
    if (position.rule == 'SWAP1') {
        length += 2
        if (position.moves[1].m.startsWith('QSLB')) {
            length --
        }
    }
    // タラニコフではスワップするたびに1手遅れる
    else if (position.rule == 'TANAKOV') {
        for (let i = 1; i <= 10; i++) {
            if (position.moves[i].m.startsWith('QSL')) {
                length --
            }
        }
    }
    return length >= DRAW_THRES
}

//
// 回転鏡像系
//
function makeMatrix_(a00, a01, a10, a11) {
    let res = []
    res.push([a00, a01])
    res.push([a10, a11])
    return res
}

// 逆行列
function reverseMatrix_(M) {
    const a = M[0][0]
    const b = M[0][1]
    const c = M[1][0]
    const d = M[1][1]
    const D = a * d - b * c
    return [[d/D, -b/D], [-c/D, a/D]]
}

function multiplyMatrices_(A, B) {
    let res = []
    for (let i = 0; i < 2; i++) {
        res.push(Array(2))
        for (let j = 0; j < 2; j++) {
            let s = 0
            for (let k = 0; k < 2; k++) {
                s += A[i][k] * B[k][j]
            }
            res[i][j] = s
        }
    }
    return res
}

function multiplyMatrixVector_(M, x) {
    let res = Array(2)
    for (let i = 0; i < 2; i++) {
        let s = 0
        for (let j = 0; j < 2; j++) {
            s += M[i][j] * x[j]
        }
        res[i] = s
    }
    return res
}

// boardに対してMが恒等変換であるか
// size=9の場合0..8 → -4..4
function checkMatrixIsIdentityTransform_(board, size, M) {
    let res = true
    let center = Math.floor(size / 2)
    for (let y = 0; y < size; y++) {
        const y0 = y - center
        for (let x = 0; x < size; x++) {
            if (board[y][x] == 0)
                continue
            const x0 = x - center
            const [xx, yy] = multiplyMatrixVector_(M, [x0, y0])
            if (xx != x0 || yy != y0) {
                res = false
                break
            }
        }
    }
    return res
}

// B[ee]みたいなのにMを適用する
function multiplyMatrixMove(M, move, size) {
    if (move.length != 5) {
        return 'error'
    }

    const x = notationToNumber(move[2])
    const y = notationToNumber(move[3])
    const center = Math.floor(size / 2)
    const x0 = x - center
    const y0 = y - center
    const [x1, y1] = multiplyMatrixVector_(M, [x0, y0])
    return move[0] + '[' + String.fromCharCode(97 + (x1 + center), 97 + (y1 + center)) + ']'
}

function multiplyMatrixBoard_(M, board, size) {
    const center = Math.floor(size / 2)
    let res = Array(size)
    for (let y = 0; y < size; y++)
        res[y] = Array(9)
    for (let y = 0; y < size; y++) {
        for (let x = 0; x < size; x++) {
            const [xx, yy] = multiplyMatrixVector_(M, [x - center, y - center])
            const x1 = xx + center
            const y1 = yy + center
            res[y1][x1] = board[y][x]
        }
    }
    return res
}

// board==nullが渡された場合は、8行列すべてを返す
function getMatrices_(board, size) {
    let res = []

    // 座標は天元を(0,0)に変換したものとする
    // 折返し (x,y) => (-x, y)
    // |-1, 0|
    // | 0, 1|
    // と回転
    // |cosx, -sinx|
    // |sinx,  cosx|
    // の組み合わせ

    // 0,90,180,270
    const cosx=[1, 0,-1, 0]
    const sinx=[0, 1, 0,-1]

    const mirror = makeMatrix_(
        -1, 0,
        0, 1
    )

    for (let j = 0; j < 2; j++) {
        for (let i = 0; i < 4; i++) {
            const rotate = makeMatrix_(
                cosx[i], -sinx[i],
                sinx[i], cosx[i]
            )
            const M = j == 0 ? rotate : multiplyMatrices_(rotate, mirror)
            if (!board || checkMatrixIsIdentityTransform_(board, size, M)) {
                res.push(M)
            }
        }
    }

    return res
}

// 初手B[ce]のようなものを回転鏡像を考慮して辞書順で一番小さい同値なものに変換する
function normalizeMove(board, size, move) {
    const matrices = getMatrices_(board, size)
    let res = move
    matrices.forEach(M => {
        const converted = multiplyMatrixMove(M, move, size)
        if (converted < res) {
            res = converted
        }
    })
    return res
}

// 2つの盤面を比較する operator<のようなもの
// 1 : A < B
// 0 : A = B
// -1 : A > B
function compareBoard(A, B, size) {
    for (let y = 0; y < size; y++) {
        for (let x = 0; x < size; x++) {
            if (A[y][x] < B[y][x])
                return 1
            if (A[y][x] > B[y][x])
                return -1
        }
    }
    return 0
}

// 辞書順で一番若い同一盤面を返す。合わせてmoveも変換
// move自体をnormalize出来る場合はそれも行う
// 定石検索の時にnormalizeBoardして得た着手を元に戻す必要があるため、逆行列が必要になる
// return {board, move, reverse}
function normalizeBoard(board, size, move) {
    const matrices = getMatrices_()
    let res = board
    let resMove = null
    let reverse = makeMatrix_(1, 0, 0, 1)
    matrices.forEach(M => {
        const newBoard = multiplyMatrixBoard_(M, board, size)
        if (!res || compareBoard(newBoard, board, size) == 1) {
            res = newBoard
            resMove = !move ? null : multiplyMatrixMove(M, move, size)
            reverse = reverseMatrix_(M)
        }
    })
    return {board:res, move:!move ? null : normalizeMove(res, size, resMove), reverse}
}

// Mを適用した盤に対してgfenを作成する
function boardToGfen(board, size, teban) {
    let gfen = ''
    const komaChar = 'sbw'
    for (let y = 0; y < size; y++) {
        if (y > 0)
            gfen += '/'
        let counts = [0, 0, 0]
        for (let x = 0; x <= size; x++) {
            const k = x == size ? -1 : board[y][x]
            if (k >= 0)
                counts[k]++
            for (let i = 0; i < 3; i++) {
                if (i != k) {
                    if (counts[i] > 0) {
                        if (counts[i] > 1)
                            gfen += counts[i]
                        gfen += komaChar[i]
                        counts[i] = 0
                    }
                }
            }
        }
    }

    gfen += ' ' + (teban == 0 ? 'b' : 'w')

    return gfen
}

module.exports = {
    positionToBoard,
    positionToBoardPartial,
    passToNotation,
    notationToNumber,
    notationIsPass,
    genRandomMove,
    positionIsLegalMove,
    isTKOorRepetition,
    calcFinalStatusFromDeads,
    getRenjuOpening,
    renjuIsDraw,
    normalizeMove,
    normalizeBoard,
    boardToGfen,
    multiplyMatrixMove,
}

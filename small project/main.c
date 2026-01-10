#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "rlutil.h"

// --- [ 全域變數與結構 ] ---
#define MAX_SIZE 15
#define T_W 10
#define T_H 20
char board[MAX_SIZE][MAX_SIZE];
int cursorX, cursorY, lastX = -1, lastY = -1;
int tetrisBoard[T_H][T_W], tetrisColor[T_H][T_W];
int t_score, px, py, currentColor, currentPiece[4][2];
int shapes[7][4][2] = {{{0,0},{1,0},{0,1},{1,1}}, {{0,-1},{0,0},{0,1},{0,2}}, {{0,0},{-1,0},{1,0},{0,1}}, {{0,0},{-1,0},{0,-1},{1,-1}}, {{0,0},{1,0},{0,-1},{-1,-1}}, {{0,-1},{0,0},{0,1},{1,1}}, {{0,-1},{0,0},{0,1},{-1,1}}};
int pColors[7] = {14, 11, 13, 10, 12, 6, 9};

// --- [ 介面渲染工具 ] ---
void printUIBox(const char* title, const char* content, const char* footer) {
    cls(); locate(1, 1); setColor(11); 
    printf("╔════════════════════════════════════════════╗\n");
    printf("║ %-42s ║\n", title);
    printf("╠════════════════════════════════════════════╣\n");
    setColor(15); printf("%s", content); setColor(11);
    printf("╚════════════════════════════════════════════╝\n");
    if(footer) { setColor(15); printf("\n  %s", footer); }
}

// --- [ AI 權重：更聰明更拼命 ] ---
int getCount(int y, int x, int dy, int dx, char c, int size) {
    int cnt = 1;
    for(int d=1; d<5; d++) { int ny=y+dy*d, nx=x+dx*d; if(ny>=0 && ny<size && nx>=0 && nx<size && board[ny][nx]==c) cnt++; else break; }
    for(int d=1; d<5; d++) { int ny=y-dy*d, nx=x-dx*d; if(ny>=0 && ny<size && nx>=0 && nx<size && board[ny][nx]==c) cnt++; else break; }
    return cnt;
}

long evaluateSpot(int y, int x, int size, int target) {
    long score = 0;
    int dirs[4][2] = {{0,1},{1,0},{1,1},{1,-1}};
    for(int i=0; i<4; i++) {
        int aiC = getCount(y, x, dirs[i][0], dirs[i][1], 'O', size);
        int huC = getCount(y, x, dirs[i][0], dirs[i][1], 'X', size);
        if (aiC >= target) return 5000000; 
        if (huC >= target) score += 2000000; 
        score += (long)aiC * aiC * aiC * 500; 
        if (huC >= target - 1) score += 100000;
        score += (long)huC * huC * huC * 150;
    }
    return score;
}

void aiMove(int size, int target) {
    int bx = -1, by = -1; long bestS = -1;
    for(int i=0; i<size; i++) for(int j=0; j<size; j++) if(board[i][j] == '+') {
        long s = evaluateSpot(i, j, size, target);
        if(s > bestS) { bestS = s; by = i; bx = j; }
    }
    if(bx != -1) { board[by][bx] = 'O'; lastX = bx; lastY = by; }
}

// --- [ 渲染棋盤 ] ---
void drawChess(int size, int p, const char* name) {
    hidecursor(); locate(1, 1); setColor(11);
    printf("┌───────────────────────────────────────────┐╗\n");
    setColor(15); printf("  遊戲: %-10s | 下一步: %-12s ║\n", name, (p==1?"玩家(X)":"電腦(O)"));
    setColor(11); printf("└───────────────────────────────────────────┘╣\n");
    setColor(14); printf("    "); for(int i=0; i<size; i++) printf("%c ", 'A'+i); printf("\n");
    for(int i=0; i<size; i++){
        setColor(14); printf("%2d ", i+1);
        for(int j=0; j<size; j++){
            if(i==cursorY && j==cursorX) setBackgroundColor(7);
            else if(i==lastY && j==lastX) setBackgroundColor(8);
            if(board[i][j]=='X'){ if(size==3) {setColor(12); printf("X ");} else {setColor(15); printf("● ");} }
            else if(board[i][j]=='O'){ if(size==3) {setColor(11); printf("O ");} else {setColor(9); printf("● ");} }
            else { setColor(8); printf("+ "); }
            setBackgroundColor(0);
        }
        printf("\n");
    }
}

// --- [ 棋類遊戲核心：包含隨機先手提示與平局 ] ---
void chessLoop(int size, int target, const char* name, int isPVE) {
    cls(); for(int i=0; i<size; i++) for(int j=0; j<size; j++) board[i][j]='+';
    int pTurn = 1; cursorX = size/2; cursorY = size/2; lastX = -1; lastY = -1; int moves = 0;

    // 隨機決定先後手
    if (isPVE) {
        pTurn = (rand() % 2) + 1;
        // 先手畫面說明
        locate(1, size + 6); setColor(14);
        if(pTurn == 1) printf(">> 抽籤結果：玩家先行！ <<\n");
        else printf(">> 抽籤結果：電腦先行！ <<\n");
        msleep(1000); // 暫停一秒讓玩家看清楚誰先手
    }

    while(1) {
        drawChess(size, pTurn, name);
        if (moves >= size * size) { setColor(14); printf("\n>> 平局！按任意鍵返回 <<\n"); getch(); break; }

        if(isPVE && pTurn == 2) {
            msleep(600); aiMove(size, target); moves++;
            int win=0; int ds[4][2]={{0,1},{1,0},{1,1},{1,-1}};
            for(int i=0; i<4; i++) if(getCount(lastY, lastX, ds[i][0], ds[i][1], 'O', size)>=target) win=1;
            if(win){ drawChess(size, 2, name); setColor(12); printf("\n>> 電腦獲勝！按任意鍵返回 <<\n"); getch(); break; }
            pTurn = 1; continue;
        }

        if(kbhit()){
            char k = getch();
            if(k=='w'||k=='W') { if(cursorY>0) cursorY--; }
            else if(k=='s'||k=='S') { if(cursorY<size-1) cursorY++; }
            else if(k=='a'||k=='A') { if(cursorX>0) cursorX--; }
            else if(k=='d'||k=='D') { if(cursorX<size-1) cursorX++; }
            else if(k==27) break;
            else if(k==13 && board[cursorY][cursorX] == '+'){
                board[cursorY][cursorX] = 'X'; lastX = cursorX; lastY = cursorY; moves++;
                int win=0; int ds[4][2]={{0,1},{1,0},{1,1},{1,-1}};
                for(int i=0; i<4; i++) if(getCount(cursorY, cursorX, ds[i][0], ds[i][1], 'X', size)>=target) win=1;
                if(win){ drawChess(size, 1, name); setColor(10); printf("\n>> 你贏了！按任意鍵返回 <<\n"); getch(); break; }
                pTurn = 2;
            }
        }
    }
}

// --- [ 俄羅斯方塊模組 ] ---
int t_Collision(int nx, int ny, int piece[4][2]) {
    for(int i=0; i<4; i++) {
        int gx = nx + piece[i][0], gy = ny + piece[i][1];
        if(gx < 0 || gx >= T_W || gy >= T_H) return 1;
        if(gy >= 0 && tetrisBoard[gy][gx]) return 1;
    }
    return 0;
}
void t_Spawn() {
    int s = rand() % 7; currentColor = pColors[s]; px = T_W / 2 - 1; py = 1;
    for(int i=0; i<4; i++) { currentPiece[i][0] = shapes[s][i][0]; currentPiece[i][1] = shapes[s][i][1]; }
}
void tetrisDraw() {
    hidecursor(); locate(1, 1); setColor(11);
    printf("┌──────────────────────┬──────────────────┐╗\n");
    printf("│      TETRIS GAME     │      STATUS      │║\n");
    printf("├──────────────────────┼──────────────────┤╣\n");
    for (int i = 0; i < T_H; i++) {
        printf("│ "); for (int j = 0; j < T_W; j++) {
            int isP = 0; for (int k = 0; k < 4; k++) if (px+currentPiece[k][0]==j && py+currentPiece[k][1]==i) isP=1;
            if (isP) { setColor(currentColor); printf("■ "); }
            else if (tetrisBoard[i][j]) { setColor(tetrisColor[i][j]); printf("■ "); }
            else { setColor(8); printf(". "); } 
        }
        setColor(11); printf("│"); setColor(15);
        if (i == 1) printf("  SCORE: %-10d ", t_score);
        else if (i == 4) printf("  [W] 旋轉方塊     ");
        else if (i == 5) printf("  [A] 向左移動     ");
        else if (i == 6) printf("  [D] 向右移動     ");
        else if (i == 7) printf("  [S] 加速下落     ");
        else if (i == 9) printf("  [ESC] 退出遊戲   ");
        else printf("                   ");
        setColor(11); printf("│║\n");
    }
    printf("└──────────────────────┴──────────────────┘╝\n");
}
void tetrisLoop() {
    cls(); memset(tetrisBoard, 0, sizeof(tetrisBoard)); t_score = 0; int frame = 0; t_Spawn();
    while(1) {
        tetrisDraw();
        if(kbhit()){
            char k = getch(); if(k == 27) break;
            if((k=='a'||k=='A') && !t_Collision(px-1, py, currentPiece)) px--;
            if((k=='d'||k=='D') && !t_Collision(px+1, py, currentPiece)) px++;
            if((k=='s'||k=='S') && !t_Collision(px, py+1, currentPiece)) py++;
            if(k=='w'||k=='W'){
                int next[4][2]; for(int i=0; i<4; i++){ next[i][0]=-currentPiece[i][1]; next[i][1]=currentPiece[i][0]; }
                if(!t_Collision(px, py, next)) memcpy(currentPiece, next, sizeof(next));
            }
        }
        if(frame % 5 == 0){
            if(!t_Collision(px, py+1, currentPiece)) py++;
            else {
                for(int i=0; i<4; i++) { int gx=px+currentPiece[i][0], gy=py+currentPiece[i][1]; if(gy>=0){tetrisBoard[gy][gx]=1; tetrisColor[gy][gx]=currentColor;} }
                for(int i=T_H-1; i>=0; i--){
                    int full=1; for(int j=0; j<T_W; j++) if(!tetrisBoard[i][j]) full=0;
                    if(full){ t_score+=100; for(int k=i; k>0; k--) memcpy(tetrisBoard[k], tetrisBoard[k-1], sizeof(int)*T_W); i++; }
                }
                t_Spawn(); if(t_Collision(px, py, currentPiece)) break;
            }
        }
        frame++; msleep(50);
    }
}

// --- [ 主程式 ] ---
int main() {
    system("chcp 65001 > nul"); srand(time(NULL));
    while(1) {
        cls(); locate(1, 1); setColor(11);
        printf("╔════════════════════════════════════════════╗\n");
        printf("║   首頁       請選擇以下遊戲：              ║\n");
        printf("╠════════════════════════════════════════════╣\n");
        setColor(15); printf("   1. 井字遊戲\n   2. 五子棋\n   3. 俄羅斯方塊\n\n   [ESC] 退出系統\n");
        setColor(11); printf("╚════════════════════════════════════════════╝\n");
        char c = getch(); if(c == 27) break;
        if(c == '1' || c == '2') {
            const char* name = (c == '1' ? "井字遊戲" : "五子棋");
            int target = (c == '1' ? 3 : 5);
            char rule[500];
            sprintf(rule, "  【獲勝條件】\n  - 目標：連成一線\n  - 條件：橫向、縱向或斜向連續「%s」即獲勝\n\n  【按鍵說明】\n  - [W]上 [S]下 [A]左 [D]預測移動\n  - [Enter] 落子 [ESC] 退出\n", (c=='1'?"三子":"五子"));
            printUIBox("規則說明", rule, "[ 按任意鍵繼續... ]"); getch();
            printUIBox("選擇模式", "  1. 玩家 VS 玩家 (PVP)\n  2. 玩家 VS 電腦 (PVE)\n", "請按數字鍵選擇：");
            char m = getch(); chessLoop((c == '1' ? 3 : 15), target, name, (m == '2'));
        } else if(c == '3') {
            printUIBox("規則說明", "  【獲勝條件】\n  - 目標：消除橫行獲得分數\n  - 失敗：堆疊到頂端無法生成時結束\n", "[ 按任意鍵開始挑戰... ]");
            getch(); tetrisLoop();
        }
    }
    return 0;
}
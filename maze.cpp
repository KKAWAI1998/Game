#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <algorithm>
#include <ctime>
#include <iostream>
#include <locale>
#include <random>
#include <vector>
#include <windows.h>

using namespace std;

int WIDTH, HEIGHT; // 奇数で指定
const int WINDOW_WIDTH = 960;
const int WINDOW_HEIGHT = 720;
int tileSize = 20; // 初期値（あとで再計算）
vector<vector<char>> maze;

void generateMaze(int w, int h) {
    WIDTH = w | 1;
    HEIGHT = h | 1;

    // ★ ここで tileSize をウィンドウに収まるように再計算
    tileSize = min(WINDOW_WIDTH / WIDTH, WINDOW_HEIGHT / HEIGHT);

    maze = vector<vector<char>>(HEIGHT, vector<char>(WIDTH, '#'));

    random_device rd;
    mt19937 mt(rd());

    auto dfs = [&](int y, int x, auto &&dfs_ref) -> void {
        maze[y][x] = '.';
        vector<pair<int, int>> dirs = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}};
        shuffle(dirs.begin(), dirs.end(), mt);
        for (auto [dy, dx] : dirs) {
            int ny = y + dy, nx = x + dx;
            if (ny < 1 || ny >= HEIGHT - 1 || nx < 1 || nx >= WIDTH - 1)
                continue;
            if (maze[ny][nx] == '#') {
                maze[y + dy / 2][x + dx / 2] = '.';
                dfs_ref(ny, nx, dfs_ref);
            }
        }
    };

    dfs(1, 1, dfs);
    maze[1][1] = 'S';
    maze[HEIGHT - 2][WIDTH - 2] = 'G';
}

void drawMaze(SDL_Renderer *renderer, int playerX, int playerY) {
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            SDL_Rect rect = {x * tileSize, y * tileSize, tileSize, tileSize};
            if (maze[y][x] == '#')
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            else if (maze[y][x] == 'G')
                SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
            else
                SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
            SDL_RenderFillRect(renderer, &rect);
        }
    }

    SDL_Rect player = {playerX * tileSize, playerY * tileSize, tileSize, tileSize};
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_RenderFillRect(renderer, &player);
}

int main() {
    SetConsoleOutputCP(65001);
    std::wcout << L"こんにちは、迷路ゲームへようこそ！" << endl;

    int w, h;
    cout << u8"迷路の幅 (奇数) を入力: ";
    cin >> w;
    cout << u8"迷路の高さ(奇数) を入力: ";
    cin >> h;

    generateMaze(w, h);

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("迷路", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    int playerX = 1, playerY = 1;
    bool running = true;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                running = false;
            if (e.type == SDL_KEYDOWN) {
                int nx = playerX, ny = playerY;
                if (e.key.keysym.sym == SDLK_UP) ny--;
                if (e.key.keysym.sym == SDLK_DOWN) ny++;
                if (e.key.keysym.sym == SDLK_LEFT) nx--;
                if (e.key.keysym.sym == SDLK_RIGHT) nx++;
                if (maze[ny][nx] != '#') {
                    playerX = nx;
                    playerY = ny;
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);
        drawMaze(renderer, playerX, playerY);
        SDL_RenderPresent(renderer);

        if (maze[playerY][playerX] == 'G') {
            std::wcout << L" ゴールしました！" << endl;
            SDL_Delay(1000);
            running = false;
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

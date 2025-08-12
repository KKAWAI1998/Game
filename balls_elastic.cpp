// balls_elastic.cpp
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

struct Ball {
    float x, y;
    float vx, vy;
    float r;
};

static void drawFilledCircle(SDL_Renderer *ren, int cx, int cy, int r) {
    for (int dy = -r; dy <= r; ++dy) {
        int span = (int)std::sqrt((double)r * r - dy * dy);
        SDL_RenderDrawLine(ren, cx - span, cy + dy, cx + span, cy + dy);
    }
}

int main(int argc, char **argv) {
    int W = 400;
    int H = 400;
    const char *TITLE = "Elastic Balls - SDL2"; 
    const bool RESIZABLE = true;                

    int N = 250;         
    float R = 2.5f;       
    float SPEED = 240.0f; 

    if (argc >= 2) {
        try {
            N = std::max(1, std::stoi(argv[1]));
        } catch (...) {
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
        return 1;
    }

    Uint32 flags = 0;
    if (RESIZABLE)
        flags |= SDL_WINDOW_RESIZABLE;

    SDL_Window *win =
        SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, flags);
    SDL_Renderer *ren =
        SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!win || !ren) {
        std::cerr << "SDL create failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> ux(R + 1.0f, W - R - 1.0f);
    std::uniform_real_distribution<float> uy(R + 1.0f, H - R - 1.0f);
    std::uniform_real_distribution<float> utheta(0.0f, 2.0f * (float)M_PI);

    std::vector<Ball> balls;
    balls.reserve(N);
    int attemptsLimit = 5000;
    for (int i = 0; i < N; ++i) {
        int attempts = 0;
        Ball b{};
        b.r = R;
        while (true) {
            b.x = ux(rng);
            b.y = uy(rng);
            float th = utheta(rng);
            b.vx = std::cos(th) * SPEED;
            b.vy = std::sin(th) * SPEED;

            bool overlap = false;
            for (auto &o : balls) {
                float dx = b.x - o.x, dy = b.y - o.y;
                float mind = b.r + o.r;
                if (dx * dx + dy * dy < mind * mind) {
                    overlap = true;
                    break;
                }
            }
            if (!overlap)
                break;
            if (++attempts > attemptsLimit)
                break; 
        }
        balls.push_back(b);
    }

    bool running = true;
    Uint64 prev = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                running = false;
            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE)
                    running = false;
                if (ev.key.keysym.sym == SDLK_f) {
                    Uint32 st = SDL_GetWindowFlags(win);
                    if (st & SDL_WINDOW_FULLSCREEN_DESKTOP)
                        SDL_SetWindowFullscreen(win, 0);
                    else
                        SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP);
                }
            }
            if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                W = ev.window.data1;
                H = ev.window.data2;
            }
        }

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = float((now - prev) / freq);
        prev = now;
        if (dt > 0.05f)
            dt = 0.05f; 

        for (auto &b : balls) {
            b.x += b.vx * dt;
            b.y += b.vy * dt;

            if (b.x - b.r < 0.0f) {
                b.x = b.r;
                b.vx = -b.vx;
            } else if (b.x + b.r > (float)W) {
                b.x = (float)W - b.r;
                b.vx = -b.vx;
            }
            if (b.y - b.r < 0.0f) {
                b.y = b.r;
                b.vy = -b.vy;
            } else if (b.y + b.r > (float)H) {
                b.y = (float)H - b.r;
                b.vy = -b.vy;
            }
        }

        for (int i = 0; i < (int)balls.size(); ++i) {
            for (int j = i + 1; j < (int)balls.size(); ++j) {
                Ball &a = balls[i];
                Ball &b = balls[j];
                float dx = b.x - a.x;
                float dy = b.y - a.y;
                float dist2 = dx * dx + dy * dy;
                float rSum = a.r + b.r;
                if (dist2 == 0.0f)
                    continue;

                if (dist2 < rSum * rSum) {
                    float dist = std::sqrt(dist2);
                    
                    float nx = dx / dist;
                    float ny = dy / dist;

                    float penetration = rSum - dist;
                    float corr = penetration * 0.5f;
                    a.x -= nx * corr;
                    a.y -= ny * corr;
                    b.x += nx * corr;
                    b.y += ny * corr;

                    float rvx = b.vx - a.vx;
                    float rvy = b.vy - a.vy;
                    float velAlongNormal = rvx * nx + rvy * ny;

                    if (velAlongNormal > 0.0f)
                        continue;

                    float J = -velAlongNormal; 

                    a.vx -= J * nx;
                    a.vy -= J * ny;
                    b.vx += J * nx;
                    b.vy += J * ny;

                }
            }
        }

        SDL_SetRenderDrawColor(ren, 16, 16, 20, 255);
        SDL_RenderClear(ren);

        SDL_Rect rect{0, 0, W, H};
        SDL_SetRenderDrawColor(ren, 200, 200, 200, 255);
        SDL_RenderDrawRect(ren, &rect);

        SDL_SetRenderDrawColor(ren, 80, 190, 255, 255);
        for (auto &b : balls) {
            drawFilledCircle(ren, (int)std::lround(b.x), (int)std::lround(b.y),
                             (int)std::lround(b.r));
        }

        SDL_RenderPresent(ren);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

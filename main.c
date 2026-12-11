#include <stdio.h>
#include <raylib.h>

#define COUNT_X 8
#define COUNT_Y 8
#define CELL_SIZE 48
#define SCREEN_WIDTH 960
#define SCREEN_HEIGHT CELL_SIZE *(COUNT_Y + 2)

int devMode = 1;

typedef enum
{
    GAME_BEGIN,
    GAME_PLAYING,
    GAME_PAUSE,
    GAME_OVER
} GameStates;

typedef struct
{
    int zeminTipi;     // 0: Ekilebilir Toprak, 1: Tas/Engel, 2: Su Kanali
    int bitkiTuru;     // 0: Bos, 1: Bugday, 2: Misir, 3: Domates, 4: Patates, 5: cilek
    int buyumeAsamasi; // 0: Tohum, 1: Filiz, 2: Olgun (Hasat edilebilir)
    bool sulandiMi;
} Parsel;

typedef struct
{
    int bitkiTuru;
    char urunAdi[20];
    int miktar;
    int birimAlisFiyati;
    int birimSatisFiyati;
    int toplamDeger; // miktar * birimSatisFiyati
} AmbarUrunu;

Parsel yer[COUNT_Y][COUNT_X] = {
    {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}},
    {{0}, {0}, {2}, {1}, {0}, {1}, {0}, {0}},
    {{0}, {0}, {0}, {0}, {0}, {1}, {0}, {0}},
    {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}},
    {{0}, {0}, {0}, {2}, {0}, {0}, {0}, {0}},
    {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}},
    {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}},
    {{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}}};

AmbarUrunu ambar[5] = {
    {1, "Bugday", 0, 10, 25, 0},
    {2, "Misir", 0, 20, 50, 0},
    {3, "Domates", 0, 30, 75, 0},
    {4, "Patates", 0, 15, 40, 0},
    {5, "Cilek", 0, 50, 130, 0}};

Color bitkiRenkleri[5] = {
    (Color){245, 200, 50, 255},  // 1: Bugday (Altin Sarisi)
    (Color){255, 120, 20, 255},  // 2: Arpa / Misir (Turuncu)
    (Color){225, 45, 55, 255},   // 3: Pancar / Domates (Kirmizi)
    (Color){235, 215, 175, 255}, // 4: Patates (Acik Krem)
    (Color){255, 65, 165, 255}   // 5: Cilek (Pembe/Fusya)
};

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Deneme");
    SetExitKey(KEY_NULL);
    SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));

    GameStates currentState = GAME_BEGIN;

    int posX = 0, posY = 0;
    int day = 1;
    int energy = 10;
    int balance = 100;
    int selectedItem = 0;
    int isMarketplaceOpen = 0;
    int gameOver = 0;

    for (int i = 1; i <= COUNT_X; i++)
    {
        for (int j = 1; j <= COUNT_Y; j++)
        {
            int cell = yer[j - 1][i - 1].zeminTipi;
            switch (cell)
            {
            case 0:
                yer[j - 1][i - 1].zeminTipi = 0;
                yer[j - 1][i - 1].bitkiTuru = 0;
                yer[j - 1][i - 1].buyumeAsamasi = 0;
                break;
            case 1:
                yer[j - 1][i - 1].zeminTipi = 1;
                yer[j - 1][i - 1].bitkiTuru = 0;
                yer[j - 1][i - 1].buyumeAsamasi = 0;
                break;
            case 2:
                yer[j - 1][i - 1].zeminTipi = 2;
                yer[j - 1][i - 1].bitkiTuru = 0;
                yer[j - 1][i - 1].buyumeAsamasi = 0;
                break;

            default:
                break;
            }
        }
    }

    Rectangle mainMenu = {SCREEN_WIDTH / 24, SCREEN_HEIGHT / 24, SCREEN_WIDTH - (SCREEN_WIDTH / 12), SCREEN_HEIGHT - (SCREEN_HEIGHT / 12)};
    Rectangle pauseScreen = {SCREEN_WIDTH / 24, SCREEN_HEIGHT / 24, SCREEN_WIDTH - (SCREEN_WIDTH / 12), SCREEN_HEIGHT - (SCREEN_HEIGHT / 12)};
    Rectangle gameOverScreen = {SCREEN_WIDTH / 24, SCREEN_HEIGHT / 24, SCREEN_WIDTH - (SCREEN_WIDTH / 12), SCREEN_HEIGHT - (SCREEN_HEIGHT / 12)};

    Rectangle marketplace = {SCREEN_WIDTH / 24, SCREEN_HEIGHT / 24, SCREEN_WIDTH - (SCREEN_WIDTH / 12), SCREEN_HEIGHT - (SCREEN_HEIGHT / 12)};

    if (devMode)
        TraceLog(LOG_INFO, "Gun - %d", (day));

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground((Color){0, 100, 0, 255});
        if (devMode)
            DrawText(TextFormat("%d", GetFPS()), 0, 0, 36, GREEN);

        switch (currentState)
        {
        case GAME_BEGIN:
            DrawRectangleRec(mainMenu, BROWN);
            DrawRectangleLinesEx(mainMenu, 16.0f, DARKBROWN);
            DrawText("Akilli Tarla ve Pazar Simulasyonu", (SCREEN_WIDTH - MeasureText("Akilli Tarla ve Pazar Simulasyonu", 36)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.2f), 36, DARKBROWN);

            DrawText("Topragini ek, bitkilerini sula ve gunleri ilerleterek hasat et.", (SCREEN_WIDTH - MeasureText("Topragini ek, bitkilerini sula ve gunleri ilerleterek hasat et.", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.4f), 24, RAYWHITE);
            DrawText("Kazandigin urunleri pazarda satarak sermayeni katla!", (SCREEN_WIDTH - MeasureText("Kazandigin urunleri pazarda satarak ciftligini buyut", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.5f), 24, RAYWHITE);

            DrawText("Gelistirenler", (SCREEN_WIDTH - MeasureText("Gelistirenler", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.0f), 24, RAYWHITE);
            DrawText("26253601 - Ismail Serhan Ari", (SCREEN_WIDTH - MeasureText("26253601 - Ismail Serhan Ari", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.25f), 24, RAYWHITE);
            DrawText("26253601 - Ahmet Bilal Kurt", (SCREEN_WIDTH - MeasureText("26253601 - Ahmet Bilal Kurt", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.5f), 24, RAYWHITE);

            DrawText("Oyuna baslamak icin ENTER'i tusla!", (SCREEN_WIDTH - MeasureText("Oyuna baslamak icin ENTER'i tusla!", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 4.0f), 24, YELLOW);

            if (IsKeyPressed(KEY_ENTER))
            {
                currentState = GAME_PLAYING;
            }

            break;
        case GAME_PLAYING:
            for (int i = 1; i <= COUNT_X; i++)
            {
                for (int j = 1; j <= COUNT_Y; j++)
                {
                    switch (yer[j - 1][i - 1].zeminTipi)
                    {
                    case 0:
                        DrawRectangle(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, BROWN);
                        DrawRectangleLines(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, (yer[j - 1][i - 1].buyumeAsamasi == 2 && yer[j - 1][i - 1].bitkiTuru > 0 ? bitkiRenkleri[yer[j - 1][i - 1].bitkiTuru - 1] : BLACK));
                        DrawRectangleLines(i * CELL_SIZE + 1, j * CELL_SIZE + 1, CELL_SIZE - 1, CELL_SIZE - 1, (yer[j - 1][i - 1].sulandiMi ? BLUE : BLANK));
                        break;

                    case 1:
                        DrawRectangle(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, DARKGRAY);
                        DrawRectangleLines(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                        break;

                    case 2:
                        DrawRectangle(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, BLUE);
                        DrawRectangleLines(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                        break;

                    default:
                        break;
                    }

                    if (yer[j - 1][i - 1].bitkiTuru)
                    {
                        if (yer[j - 1][i - 1].buyumeAsamasi == 0)
                            DrawCircle(i * CELL_SIZE + CELL_SIZE / 2, j * CELL_SIZE + CELL_SIZE / 2, 4, bitkiRenkleri[yer[j - 1][i - 1].bitkiTuru - 1]);
                        if (yer[j - 1][i - 1].buyumeAsamasi == 1)
                            DrawCircle(i * CELL_SIZE + CELL_SIZE / 2, j * CELL_SIZE + CELL_SIZE / 2, 8, bitkiRenkleri[yer[j - 1][i - 1].bitkiTuru - 1]);
                        if (yer[j - 1][i - 1].buyumeAsamasi == 2)
                            DrawCircle(i * CELL_SIZE + CELL_SIZE / 2, j * CELL_SIZE + CELL_SIZE / 2, 12, bitkiRenkleri[yer[j - 1][i - 1].bitkiTuru - 1]);
                    }
                }
            }

            Rectangle menu = {SCREEN_WIDTH / 2, 0, SCREEN_WIDTH / 2, SCREEN_HEIGHT};
            DrawRectangleRec(menu, BROWN);
            DrawRectangleLinesEx(menu, 16.0f, DARKBROWN);

            DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);

            DrawText(TextFormat("Gun - %d", day), (SCREEN_WIDTH / 2) + 24, 24, 36, WHITE);
            DrawText(TextFormat("Enerji: %d", energy), SCREEN_WIDTH - MeasureText("Enerji: 1", 24) * 2, 24, 36, WHITE);

            DrawText(TextFormat("Ekilmis Bitki: %s", yer[posY][posX].bitkiTuru ? ambar[yer[posY][posX].bitkiTuru - 1].urunAdi : "Yok"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 96 * 1.5f, 18, RAYWHITE);
            DrawText(TextFormat("Mevcut Para: %d", balance), SCREEN_WIDTH - MeasureText(TextFormat("Mevcut Para: %d", balance), 28), (SCREEN_HEIGHT / 2) - 98 * 1.5f, 24, RAYWHITE);

            if (yer[posY][posX].bitkiTuru)
            {
                if (yer[posY][posX].buyumeAsamasi == 0)
                    DrawText(TextFormat("Buyume Asamasi: %s", "Tohum"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 84 * 1.5f, 18, RAYWHITE);
                if (yer[posY][posX].buyumeAsamasi == 1)
                    DrawText(TextFormat("Buyume Asamasi: %s", "Filiz"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 84 * 1.5f, 18, RAYWHITE);
                if (yer[posY][posX].buyumeAsamasi == 2)
                    DrawText(TextFormat("Buyume Asamasi: %s", "Olgun"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 84 * 1.5f, 18, RAYWHITE);

                DrawText(TextFormat("Sulama Durumu: %s", yer[posY][posX].sulandiMi ? "Sulandi" : "Sulanmadi"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 72 * 1.5f, 18, RAYWHITE);
            }

            DrawText("Envanter:", (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) + -80, 18, RAYWHITE);

            for (int i = 0; i < 5; i++)
            {
                if (i <= 2)
                {
                    DrawText(TextFormat("%s: %d", ambar[i].urunAdi, ambar[i].miktar), (SCREEN_WIDTH / 2) + 24 + (160 * i), (SCREEN_HEIGHT / 2) - 64, 18, bitkiRenkleri[i]);
                }
                else
                {
                    DrawText(TextFormat("%s: %d", ambar[i].urunAdi, ambar[i].miktar), (SCREEN_WIDTH / 2) + 24 + (160 * (i - 3)), (SCREEN_HEIGHT / 2) - 48, 18, bitkiRenkleri[i]);
                }
            }

            DrawText("Bitkiler:", (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 20, 18, RAYWHITE);

            for (int i = 0; i < 5; i++)
            {
                if (i <= 2)
                {
                    DrawText(TextFormat("%d- %s", ambar[i].bitkiTuru, ambar[i].urunAdi), (SCREEN_WIDTH / 2) + 24 + (160 * i), (SCREEN_HEIGHT / 2) - 4, 18, (selectedItem == ambar[i].bitkiTuru - 1 ? YELLOW : RAYWHITE));
                }
                else
                {
                    DrawText(TextFormat("%d- %s", ambar[i].bitkiTuru, ambar[i].urunAdi), (SCREEN_WIDTH / 2) + 24 + (160 * (i - 3)), (SCREEN_HEIGHT / 2) + 12, 18, (selectedItem == ambar[i].bitkiTuru - 1 ? YELLOW : RAYWHITE));
                }
            }

            DrawText("Nasil Oynanir?", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 132 * 1.5f, 18, DARKBROWN);
            DrawText("Hareket etmek icin yon tuslarini kullan.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 120 * 1.5f, 18, RAYWHITE);
            DrawText("Tohum ekmek için 1-5 tuslariyla tohum sec ve satin \nalmak icin E tusu ile ek.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 108 * 1.5f, 18, RAYWHITE);
            DrawText("Sulamak icin S'ye bas.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 72 * 1.5f, 18, RAYWHITE);
            DrawText("Hasat etmek için E tusuna bas.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 60 * 1.5f, 18, RAYWHITE);
            DrawText("Pazar yerini açmak için P tusuna bas.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 48 * 1.5f, 18, RAYWHITE);

            DrawText("26253601 - Ismail Serhan Ari", 4, SCREEN_HEIGHT - 24 * 1.5f, 18, RAYWHITE);
            DrawText("26253045 - Ahmet Bilal Kurt", 4, SCREEN_HEIGHT - 12 * 1.5f, 18, RAYWHITE);

            if (!energy)
                DrawText("Bu islem icin yeterli enerjin yok. Sonraki gune gec.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 24 * 1.5f, 18, RED);

            if (isMarketplaceOpen)
            {
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.5f));
                DrawRectangleRec(marketplace, BROWN);
                DrawRectangleLinesEx(marketplace, 16.0f, DARKBROWN);

                DrawText("Pazar Yeri", (SCREEN_WIDTH - MeasureText("Pazar Yeri", 36)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.2f), 36, DARKBROWN);
                DrawText("Satmak istedigin bir urunun numarasini tusla.", (SCREEN_WIDTH - MeasureText("Satmak istedigin bir urunun numarasini tusla.", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.35f), 24, RAYWHITE);
                DrawText("Hepsini satmak istiyorsan S tusuna bas.", (SCREEN_WIDTH - MeasureText("Hepsini satmak istiyorsan S tusuna bas.", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.5f), 24, RAYWHITE);

                for (int i = 0; i < 5; i++)
                {
                    DrawText(TextFormat("%d. %s: %d", ambar[i].bitkiTuru, ambar[i].urunAdi, ambar[i].miktar), 144 * (i + 1), SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.0f), 19, RAYWHITE);
                }
                DrawText("Geri Donmek icin P tusuna bas.", (SCREEN_WIDTH - MeasureText("Geri Donmek icin P tusuna bas.", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.5f), 24, YELLOW);
                DrawText(TextFormat("Mevcut Para: %d TL", balance), (SCREEN_WIDTH - MeasureText(TextFormat("Mevcut Para: %d TL", balance), 18)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 3.2f), 18, RAYWHITE);
            }

            if (IsKeyPressed(KEY_UP))
            {
                if (!isMarketplaceOpen)
                {
                    if (posY != 0 && yer[posY - 1][posX].zeminTipi != 1 && yer[posY - 1][posX].zeminTipi != 2)
                    {
                        posY -= 1;
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                        if (devMode)
                            TraceLog(LOG_INFO, "Koordinat: (%d, %d)", posX, posY);
                        if (devMode)
                            TraceLog(LOG_INFO, "Ekilmis Bitki: %s", yer[posY][posX].bitkiTuru ? ambar[yer[posY][posX].bitkiTuru - 1].urunAdi : "Yok");
                        if (devMode && yer[posY][posX].bitkiTuru)
                        {
                            if (yer[posY][posX].buyumeAsamasi == 0)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                            if (yer[posY][posX].buyumeAsamasi == 1)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                            if (yer[posY][posX].buyumeAsamasi == 2)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                            TraceLog(LOG_INFO, "Sulandi mi?: %s", yer[posY][posX].sulandiMi ? "Evet" : "Hayir");
                        }
                    }
                    else
                    {
                        if (devMode)
                            TraceLog(LOG_INFO, "Engele carpildi!");
                    }
                }
            }
            if (IsKeyPressed(KEY_LEFT))
            {
                if (!isMarketplaceOpen)
                {
                    if (posX != 0 && yer[posY][posX - 1].zeminTipi != 1 && yer[posY][posX - 1].zeminTipi != 2)
                    {
                        posX -= 1;
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                        if (devMode)
                            TraceLog(LOG_INFO, "Koordinat: (%d, %d)", posX, posY);
                        if (devMode)
                            TraceLog(LOG_INFO, "Ekilmis Bitki: %s", yer[posY][posX].bitkiTuru ? ambar[yer[posY][posX].bitkiTuru - 1].urunAdi : "Yok");
                        if (devMode && yer[posY][posX].bitkiTuru)
                        {
                            if (yer[posY][posX].buyumeAsamasi == 0)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                            if (yer[posY][posX].buyumeAsamasi == 1)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                            if (yer[posY][posX].buyumeAsamasi == 2)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                            TraceLog(LOG_INFO, "Sulandi mi?: %s", yer[posY][posX].sulandiMi ? "Evet" : "Hayir");
                        }
                    }
                    else
                    {
                        if (devMode)
                            TraceLog(LOG_INFO, "Engele carpildi!");
                    }
                }
            }
            if (IsKeyPressed(KEY_DOWN))
            {
                if (!isMarketplaceOpen)
                {
                    if (posY != 7 && yer[posY + 1][posX].zeminTipi != 1 && yer[posY + 1][posX].zeminTipi != 2)
                    {
                        posY += 1;
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                        if (devMode)
                            TraceLog(LOG_INFO, "Koordinat: (%d, %d)", posX, posY);
                        if (devMode)
                            TraceLog(LOG_INFO, "Ekilmis Bitki: %s", yer[posY][posX].bitkiTuru ? ambar[yer[posY][posX].bitkiTuru - 1].urunAdi : "Yok");
                        if (devMode && yer[posY][posX].bitkiTuru)
                        {
                            if (yer[posY][posX].buyumeAsamasi == 0)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                            if (yer[posY][posX].buyumeAsamasi == 1)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                            if (yer[posY][posX].buyumeAsamasi == 2)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                            TraceLog(LOG_INFO, "Sulandi mi?: %s", yer[posY][posX].sulandiMi ? "Evet" : "Hayir");
                        }
                    }
                    else
                    {
                        if (devMode)
                            TraceLog(LOG_INFO, "Engele carpildi!");
                    }
                }
            }
            if (IsKeyPressed(KEY_RIGHT))
            {
                if (!isMarketplaceOpen)
                {
                    if (posX != 7 && yer[posY][posX + 1].zeminTipi != 1 && yer[posY][posX + 1].zeminTipi != 2)
                    {
                        posX += 1;
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                        DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                        if (devMode)
                            TraceLog(LOG_INFO, "Koordinat: (%d, %d)", posX, posY);
                        if (devMode)
                            TraceLog(LOG_INFO, "Ekilmis Bitki: %s", yer[posY][posX].bitkiTuru ? ambar[yer[posY][posX].bitkiTuru - 1].urunAdi : "Yok");
                        if (devMode && yer[posY][posX].bitkiTuru)
                        {
                            if (yer[posY][posX].buyumeAsamasi == 0)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                            if (yer[posY][posX].buyumeAsamasi == 1)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                            if (yer[posY][posX].buyumeAsamasi == 2)
                                TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                            TraceLog(LOG_INFO, "Sulandi mi?: %s", yer[posY][posX].sulandiMi ? "Evet" : "Hayir");
                        }
                    }
                    else
                    {
                        if (devMode)
                            TraceLog(LOG_INFO, "Engele carpildi!");
                    }
                }
            }

            if (IsKeyPressed(KEY_KP_1) || IsKeyPressed(KEY_ONE))
            {
                selectedItem = 0;
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "%s Secildi", ambar[selectedItem].urunAdi);
                }
                else
                {
                    if (ambar[selectedItem].miktar)
                    {
                        ambar[selectedItem].miktar -= 1;
                        ambar[selectedItem].toplamDeger = ambar[selectedItem].miktar * ambar[selectedItem].birimSatisFiyati;
                        balance += ambar[selectedItem].birimSatisFiyati;
                        if (devMode)
                            TraceLog(LOG_INFO, "1 adet %s satildi.", ambar[selectedItem].urunAdi);
                    }
                }
            }

            if (IsKeyPressed(KEY_KP_2) || IsKeyPressed(KEY_TWO))
            {
                selectedItem = 1;
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "%s Secildi", ambar[selectedItem].urunAdi);
                }
                else
                {
                    if (ambar[selectedItem].miktar)
                    {
                        ambar[selectedItem].miktar -= 1;
                        ambar[selectedItem].toplamDeger = ambar[selectedItem].miktar * ambar[selectedItem].birimSatisFiyati;
                        balance += ambar[selectedItem].birimSatisFiyati;
                        if (devMode)
                            TraceLog(LOG_INFO, "1 adet %s satildi.", ambar[selectedItem].urunAdi);
                    }
                }
            }

            if (IsKeyPressed(KEY_KP_3) || IsKeyPressed(KEY_THREE))
            {
                selectedItem = 2;
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "%s Secildi", ambar[selectedItem].urunAdi);
                }
                else
                {
                    if (ambar[selectedItem].miktar)
                    {
                        ambar[selectedItem].miktar -= 1;
                        ambar[selectedItem].toplamDeger = ambar[selectedItem].miktar * ambar[selectedItem].birimSatisFiyati;
                        balance += ambar[selectedItem].birimSatisFiyati;
                        if (devMode)
                            TraceLog(LOG_INFO, "1 adet %s satildi.", ambar[selectedItem].urunAdi);
                    }
                }
            }

            if (IsKeyPressed(KEY_KP_4) || IsKeyPressed(KEY_FOUR))
            {
                selectedItem = 3;
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "%s Secildi", ambar[selectedItem].urunAdi);
                }
                else
                {
                    if (ambar[selectedItem].miktar)
                    {
                        ambar[selectedItem].miktar -= 1;
                        ambar[selectedItem].toplamDeger = ambar[selectedItem].miktar * ambar[selectedItem].birimSatisFiyati;
                        balance += ambar[selectedItem].birimSatisFiyati;
                        if (devMode)
                            TraceLog(LOG_INFO, "1 adet %s satildi.", ambar[selectedItem].urunAdi);
                    }
                }
            }

            if (IsKeyPressed(KEY_KP_5) || IsKeyPressed(KEY_FIVE))
            {
                selectedItem = 4;
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "%s Secildi", ambar[selectedItem].urunAdi);
                }
                else
                {
                    if (ambar[selectedItem].miktar)
                    {
                        ambar[selectedItem].miktar -= 1;
                        ambar[selectedItem].toplamDeger = ambar[selectedItem].miktar * ambar[selectedItem].birimSatisFiyati;
                        balance += ambar[selectedItem].birimSatisFiyati;
                        if (devMode)
                            TraceLog(LOG_INFO, "1 adet %s satildi.", ambar[selectedItem].urunAdi);
                    }
                }
            }

            if (IsKeyPressed(KEY_E))
            {
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "[%d, %d] koordinatida ekim yapilmaya calisildi.", posX, posY);
                    if (energy)
                    {
                        if (!(yer[posY][posX].bitkiTuru) && yer[posY][posX].buyumeAsamasi != 2 && balance >= ambar[selectedItem].birimAlisFiyati)
                        {
                            yer[posY][posX].bitkiTuru = selectedItem + 1;
                            balance -= ambar[selectedItem].birimAlisFiyati;
                            energy -= 1;
                            if (devMode)
                                TraceLog(LOG_INFO, "%d", yer[posY][posX].bitkiTuru);
                        }
                        else if (yer[posY][posX].buyumeAsamasi == 2)
                        {
                            ambar[yer[posY][posX].bitkiTuru - 1].miktar += 1;
                            ambar[yer[posY][posX].bitkiTuru - 1].toplamDeger = ambar[yer[posY][posX].bitkiTuru - 1].miktar * ambar[yer[posY][posX].bitkiTuru - 1].birimSatisFiyati;

                            yer[posY][posX].bitkiTuru = 0;
                            yer[posY][posX].buyumeAsamasi = 0;
                            yer[posY][posX].sulandiMi = false;

                            energy -= 1;
                        }
                    }
                    else
                    {
                        if (devMode)
                            TraceLog(LOG_INFO, "Ekilemedi, yeterli enerji yok.");
                    }
                }
            }

            if (IsKeyPressed(KEY_S))
            {
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "[%d, %d] koordinati sulanmaya calisildi.", posX, posY);
                    if (energy && yer[posY][posX].bitkiTuru && yer[posY][posX].buyumeAsamasi != 2)
                    {
                        if (!yer[posY][posX].sulandiMi)
                        {
                            yer[posY][posX].sulandiMi = true;
                            energy -= 1;
                            if (devMode)
                                TraceLog(LOG_INFO, "Sulandi!");
                        }
                    }
                    else
                    {
                        if (devMode)
                            TraceLog(LOG_INFO, "Ekilemedi, yeterli enerji yok.");
                    }
                }
                else
                {
                    for (int i = 0; i < 5; i++)
                    {
                        balance += ambar[i].toplamDeger;
                        ambar[i].miktar = 0;
                        ambar[i].toplamDeger = 0;
                        if (devMode)
                            TraceLog(LOG_INFO, "Tum urunler satildi.");
                    }
                }
            }

            if (IsKeyPressed(KEY_SPACE))
            {
                if (!isMarketplaceOpen)
                {
                    day += 1;
                    energy = 10;

                    for (int i = 0; i < COUNT_Y; i++)
                    {
                        for (int j = 0; j < COUNT_X; j++)
                        {
                            if (yer[i][j].bitkiTuru)
                            {
                                if (yer[i][j].sulandiMi && yer[i][j].buyumeAsamasi != 2)
                                {
                                    yer[i][j].buyumeAsamasi += 1;
                                }
                                yer[i][j].sulandiMi = false;
                            }
                        }
                    }

                    if (devMode)
                        TraceLog(LOG_INFO, "Gun - %d", day);
                }
            }

            if (IsKeyPressed(KEY_P))
            {
                if (!isMarketplaceOpen)
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "Pazar Yeri Acildi.");
                    isMarketplaceOpen = 1;
                }
                else
                {
                    if (devMode)
                        TraceLog(LOG_INFO, "Pazar Yeri Kapandi.");
                    isMarketplaceOpen = 0;
                }
            }

            if (IsKeyPressed(KEY_ESCAPE))
            {
                currentState = GAME_PAUSE;
            }

            if (devMode && IsKeyPressed(KEY_O))
            {
                currentState = GAME_OVER;
            }

            if (devMode && IsKeyPressed(KEY_D))
            {
                balance = 0;
            }
            
            int minSeedPrice = ambar[0].birimAlisFiyati;
            for (int i = 1; i < 5; i++)
            {
                if (ambar[i].birimAlisFiyati < minSeedPrice)
                    minSeedPrice = ambar[i].birimAlisFiyati;
            }

            int hasPlantsInLand = 0;
            for (int i = 0; i < COUNT_Y; i++)
            {
                for (int j = 0; j < COUNT_X; j++)
                {
                    if (yer[i][j].bitkiTuru > 0)
                    {
                        hasPlantsInLand = 1;
                        break;
                    }
                }
                if (hasPlantsInLand) break;
            }

            int hasPlantsInInventory = 0;
            for (int i = 0; i < 5; i++)
            {
                if (ambar[i].miktar > 0)
                {
                    hasPlantsInInventory = 1;
                    break;
                }
            }

            if (day > 10 || (balance < minSeedPrice && !hasPlantsInLand && !hasPlantsInInventory))
            {
                currentState = GAME_OVER;
            }

            break;

        case GAME_PAUSE:
            DrawRectangleRec(pauseScreen, BROWN);
            DrawRectangleLinesEx(pauseScreen, 16.0f, DARKBROWN);
            DrawText("Oyun Duraklatildi.", (SCREEN_WIDTH - MeasureText("Oyun Duraklatildi.", 36)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.2f), 36, DARKBROWN);

            DrawText("Oyuna donmek icin tekrar ESC tusuna bas.", (SCREEN_WIDTH - MeasureText("Oyuna donmek icin tekrar ESC tusuna bas.", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.0f), 24, RAYWHITE);
            DrawText("Yeni bir oyuna baslamak icin ENTER'i tusla!", (SCREEN_WIDTH - MeasureText("Yeni bir oyuna baslamak icin ENTER'i tusla!", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.4f), 24, YELLOW);

            if (IsKeyPressed(KEY_ESCAPE))
            {
                currentState = GAME_PLAYING;
            }
            if (IsKeyPressed(KEY_ENTER))
            {
                posX = 0;
                posY = 0;
                day = 1;
                energy = 10;
                balance = 100;
                selectedItem = 0;
                isMarketplaceOpen = 0;

                for (int i = 0; i < 5; i++)
                {
                    ambar[i].miktar = 0;
                    ambar[i].toplamDeger = 0;
                }

                for (int i = 0; i < COUNT_Y; i++)
                {
                    for (int j = 0; j < COUNT_X; j++)
                    {
                        yer[i][j].bitkiTuru = 0;
                        yer[i][j].buyumeAsamasi = 0;
                        yer[i][j].sulandiMi = false;
                    }
                }

                currentState = GAME_PLAYING;
            }
            
            break;

        case GAME_OVER:
            DrawRectangleRec(pauseScreen, BROWN);
            DrawRectangleLinesEx(pauseScreen, 16.0f, DARKBROWN);
            DrawText("Oyun Bitti.", (SCREEN_WIDTH - MeasureText("Oyun Bitti.", 36)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 1.2f), 36, DARKBROWN);

            DrawText("Yeni bir oyuna baslamak icin ENTER'i tusla!", (SCREEN_WIDTH - MeasureText("Yeni bir oyuna baslamak icin ENTER'i tusla!", 24)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.4f), 24, YELLOW);
            if (IsKeyPressed(KEY_ENTER))
            {
                posX = 0;
                posY = 0;
                day = 1;
                energy = 10;
                balance = 100;
                selectedItem = 0;
                isMarketplaceOpen = 0;

                for (int i = 0; i < 5; i++)
                {
                    ambar[i].miktar = 0;
                    ambar[i].toplamDeger = 0;
                }

                for (int i = 0; i < COUNT_Y; i++)
                {
                    for (int j = 0; j < COUNT_X; j++)
                    {
                        yer[i][j].bitkiTuru = 0;
                        yer[i][j].buyumeAsamasi = 0;
                        yer[i][j].sulandiMi = false;
                    }
                }

                currentState = GAME_PLAYING;
            }
            break;

        default:
            break;
        }
        EndDrawing();
    }
    CloseWindow();
}
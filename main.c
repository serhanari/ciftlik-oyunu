#include <raylib.h>

#define COUNT_X 8
#define COUNT_Y 8
#define CELL_SIZE 48
#define SCREEN_WIDTH 960
#define SCREEN_HEIGHT CELL_SIZE *(COUNT_Y + 2)

int devMode = 1;
int showWatermarks = 1;

typedef enum
{
    GAME_BEGIN,
    GAME_PLAYING,
    GAME_PAUSE,
    GAME_OVER
} GameStates;

GameStates currentState = GAME_BEGIN;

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

AmbarUrunu sortedAmbar[5];

Color bitkiRenkleri[5] = {
    (Color){245, 200, 50, 255},  // 1: Bugday (Altin Sarisi)
    (Color){255, 120, 20, 255},  // 2: Arpa / Misir (Turuncu)
    (Color){225, 45, 55, 255},   // 3: Pancar / Domates (Kirmizi)
    (Color){235, 215, 175, 255}, // 4: Patates (Acik Krem)
    (Color){255, 65, 165, 255}   // 5: Cilek (Pembe/Fusya)
};

// Cycle
void newGame(int firstGame, int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem);
void nextDay(int isMarketplaceOpen, int *day, int *energy);
int checkGameOver(int day, int balance);

// Gameplay
void move(int isMarketplaceOpen, int *posX, int *posY, int mX, int mY);
void handleSelectPlant(int isMarketplaceOpen, int *balance, int *selectedItem, int selection);
void buyPlantOrHarvest(int isMarketplaceOpen, int posX, int posY, int selectedItem, int *energy, int *balance);
void waterPlant(int isMarketplaceOpen, Parsel *selectedCell, int *energy, int *balance);
void sellPlant(int selectedItem, int *balance);
void sellAllPlants(int *balance);
void toggleMarketplace(int *isMarketplaceOpen);
void sortAmbar();

// Input
void handleGamingInput(int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem);
void handlePauseInput(int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem);
void handleGameOverInput(int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem);

// Render / UI
void drawCenteredText(const char *text, int fontSize, float height, Color color);
void drawBeginMenu(Rectangle menu);
void drawFarmCells();
void drawStatusMenu(int posX, int posY, int day, int energy, int balance, int selectedItem);
void drawMarketplace(Rectangle menu, int balance);
void drawPauseScreen(Rectangle menu);
void drawGameOverScreen(Rectangle menu);

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Deneme");
    SetExitKey(KEY_NULL);
    SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));

    int posX = 0, posY = 0;
    int day = 1;
    int energy = 10;
    int balance = 100;
    int selectedItem = 0;
    int isMarketplaceOpen = 0;

    newGame(1, &isMarketplaceOpen, &posX, &posY, &day, &energy, &balance, &selectedItem);

    Rectangle blankMenu = {SCREEN_WIDTH / 24, SCREEN_HEIGHT / 24, SCREEN_WIDTH - (SCREEN_WIDTH / 12), SCREEN_HEIGHT - (SCREEN_HEIGHT / 12)};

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
            drawBeginMenu(blankMenu);

            break;
        case GAME_PLAYING:
            // GAME_PLAYING state render
            drawFarmCells();

            drawStatusMenu(posX, posY, day, energy, balance, selectedItem);

            if (isMarketplaceOpen)
                drawMarketplace(blankMenu, balance);

            handleGamingInput(&isMarketplaceOpen, &posX, &posY, &day, &energy, &balance, &selectedItem);

            if (checkGameOver(day, balance))
                currentState = GAME_OVER;

            break;
        case GAME_PAUSE:
            drawPauseScreen(blankMenu);

            handlePauseInput(&isMarketplaceOpen, &posX, &posY, &day, &energy, &balance, &selectedItem);

            break;
        case GAME_OVER:
            drawGameOverScreen(blankMenu);

            handleGameOverInput(&isMarketplaceOpen, &posX, &posY, &day, &energy, &balance, &selectedItem);

            break;
        default:
            break;
        }
        EndDrawing();
    }
    CloseWindow();
}

// Cycle
void newGame(int firstGame, int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem)
{
    *posX = 0;
    *posY = 0;
    *day = 1;
    *energy = 10;
    *balance = 100;
    *selectedItem = 0;
    *isMarketplaceOpen = 0;

    for (int i = 0; i < 5; i++)
    {
        ambar[i].miktar = 0;
        ambar[i].toplamDeger = 0;
        sortedAmbar[i] = ambar[i];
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

    if (firstGame)
        currentState = GAME_BEGIN;
    else
        currentState = GAME_PLAYING;
}
void nextDay(int isMarketplaceOpen, int *day, int *energy)
{
    if (!isMarketplaceOpen)
    {
        *day += 1;
        *energy = 10;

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
            TraceLog(LOG_INFO, "Gun - %d", *day);
    }
}
int checkGameOver(int day, int balance)
{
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
        if (hasPlantsInLand)
            break;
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
        return 1;
    }
    return 0;
}

// Gameplay
void move(int isMarketplaceOpen, int *posX, int *posY, int mX, int mY)
{
    int dX = *posX + mX;
    int dY = *posY + mY;
    if (!isMarketplaceOpen)
    {

        if (mX != 0)
        {
            if (dX >= 0 && dX < COUNT_X && yer[dY][dX].zeminTipi != 1 && yer[dY][dX].zeminTipi != 2)
            {
                *posX = dX;
                *posY = dY;

                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                if (devMode)
                    TraceLog(LOG_INFO, "Koordinat: (%d, %d)", dX, dY);
                if (devMode)
                    TraceLog(LOG_INFO, "Ekilmis Bitki: %s", yer[dY][dX].bitkiTuru ? ambar[yer[dY][dX].bitkiTuru - 1].urunAdi : "Yok");
                if (devMode && yer[dY][dX].bitkiTuru)
                {
                    if (yer[dY][dX].buyumeAsamasi == 0)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                    if (yer[dY][dX].buyumeAsamasi == 1)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                    if (yer[dY][dX].buyumeAsamasi == 2)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                    TraceLog(LOG_INFO, "Sulandi mi?: %s", yer[dY][dX].sulandiMi ? "Evet" : "Hayir");
                }
            }
            else
            {
                if (devMode)
                    TraceLog(LOG_INFO, "Engele carpildi!");
            }
        }
        else if (mY != 0)
        {
            if (dY >= 0 && dY < COUNT_Y && yer[dY][dX].zeminTipi != 1 && yer[dY][dX].zeminTipi != 2)
            {
                *posX = dX;
                *posY = dY;

                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                if (devMode)
                    TraceLog(LOG_INFO, "Koordinat: (%d, %d)", dX, dY);
                if (devMode)
                    TraceLog(LOG_INFO, "Ekilmis Bitki: %s", yer[dY][dX].bitkiTuru ? ambar[yer[dY][dX].bitkiTuru - 1].urunAdi : "Yok");
                if (devMode && yer[dY][dX].bitkiTuru)
                {
                    if (yer[dY][dX].buyumeAsamasi == 0)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                    if (yer[dY][dX].buyumeAsamasi == 1)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                    if (yer[dY][dX].buyumeAsamasi == 2)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                    TraceLog(LOG_INFO, "Sulandi mi?: %s", yer[dY][dX].sulandiMi ? "Evet" : "Hayir");
                }
            }
            else
            {
                if (devMode)
                    TraceLog(LOG_INFO, "Engele carpildi!");
            }
        }
    }
}
void handleSelectPlant(int isMarketplaceOpen, int *balance, int *selectedItem, int selection)
{
    *selectedItem = selection;
    if (!isMarketplaceOpen)
    {
        if (devMode)
            TraceLog(LOG_INFO, "%s Secildi", ambar[*selectedItem].urunAdi);
    }
    else
    {
        sellPlant(*selectedItem, balance);
    }
}
void buyPlantOrHarvest(int isMarketplaceOpen, int posX, int posY, int selectedItem, int *energy, int *balance)
{
    if (!isMarketplaceOpen)
    {
        if (devMode)
            TraceLog(LOG_INFO, "[%d, %d] koordinatida ekim yapilmaya calisildi.", posX, posY);
        if (*energy)
        {
            if (!(yer[posY][posX].bitkiTuru))
            {
                if (ambar[selectedItem].miktar > 0)
                {
                    yer[posY][posX].bitkiTuru = selectedItem + 1;
                    ambar[selectedItem].miktar -= 1;
                    ambar[selectedItem].toplamDeger -= ambar[selectedItem].birimSatisFiyati;
                    *energy -= 1;
                    sortAmbar();

                    if (devMode)
                        TraceLog(LOG_INFO, "%d", yer[posY][posX].bitkiTuru);
                }
                else if (*balance >= ambar[selectedItem].birimAlisFiyati)
                {
                    yer[posY][posX].bitkiTuru = selectedItem + 1;
                    *balance -= ambar[selectedItem].birimAlisFiyati;
                    *energy -= 1;

                    if (devMode)
                        TraceLog(LOG_INFO, "%d", yer[posY][posX].bitkiTuru);
                }
            }
            else if (yer[posY][posX].buyumeAsamasi == 2)
            {
                ambar[yer[posY][posX].bitkiTuru - 1].miktar += 1;
                ambar[yer[posY][posX].bitkiTuru - 1].toplamDeger = ambar[yer[posY][posX].bitkiTuru - 1].miktar * ambar[yer[posY][posX].bitkiTuru - 1].birimSatisFiyati;

                yer[posY][posX].bitkiTuru = 0;
                yer[posY][posX].buyumeAsamasi = 0;
                yer[posY][posX].sulandiMi = false;

                sortAmbar();

                *energy -= 1;
            }
        }
        else
        {
            if (devMode)
                TraceLog(LOG_INFO, "Ekilemedi, yeterli enerji yok.");
        }
    }
}
void waterPlant(int isMarketplaceOpen, Parsel *selectedCell, int *energy, int *balance)
{
    if (!isMarketplaceOpen)
    {
        if (devMode)
            TraceLog(LOG_INFO, "Secili parsel sulanmaya calisildi.");
        if (*energy && selectedCell->bitkiTuru && selectedCell->buyumeAsamasi != 2)
        {
            if (!selectedCell->sulandiMi)
            {
                selectedCell->sulandiMi = true;
                *energy -= 1;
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
        sellAllPlants(balance);
}
void sellPlant(int selectedItem, int *balance)
{
    if (ambar[sortedAmbar[selectedItem].bitkiTuru - 1].miktar)
    {
        ambar[sortedAmbar[selectedItem].bitkiTuru - 1].miktar -= 1;
        ambar[sortedAmbar[selectedItem].bitkiTuru - 1].toplamDeger = sortedAmbar[sortedAmbar[selectedItem].bitkiTuru - 1].miktar * sortedAmbar[sortedAmbar[selectedItem].bitkiTuru - 1].birimSatisFiyati;

        *balance += ambar[sortedAmbar[selectedItem].bitkiTuru - 1].birimSatisFiyati;
        if (devMode)
            TraceLog(LOG_INFO, "1 adet %s satildi.", ambar[sortedAmbar[selectedItem].bitkiTuru - 1].urunAdi);
    }
}
void sellAllPlants(int *balance)
{
    for (int i = 0; i < 5; i++)
    {
        *balance += ambar[i].toplamDeger;
        ambar[i].miktar = 0;
        ambar[i].toplamDeger = 0;
        if (devMode)
            TraceLog(LOG_INFO, "Tum urunler satildi.");
    }
}
void toggleMarketplace(int *isMarketplaceOpen)
{
    if (!*isMarketplaceOpen)
    {
        sortAmbar();
        if (devMode)
            TraceLog(LOG_INFO, "Pazar Yeri Acildi.");
        *isMarketplaceOpen = 1;
    }
    else
    {
        sortAmbar();
        if (devMode)
            TraceLog(LOG_INFO, "Pazar Yeri Kapandi.");
        *isMarketplaceOpen = 0;
    }
}
void sortAmbar()
{
    for (int i = 0; i < 5; i++)
    {
        sortedAmbar[i] = ambar[i];
    }

    for (int i = 0; i < 4; i++)
    {
        int swapped = 0;
        for (int j = 4; j > i; j--)
        {
            if (sortedAmbar[j].miktar > sortedAmbar[j - 1].miktar)
            {
                AmbarUrunu temp = sortedAmbar[j];
                sortedAmbar[j] = sortedAmbar[j - 1];
                sortedAmbar[j - 1] = temp;
                swapped = 1;
            }
        }

        if (!swapped)
            break;
    }
}

// Input
void handleGamingInput(int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem)
{
    if (IsKeyPressed(KEY_UP))
        move(*isMarketplaceOpen, posX, posY, 0, -1);

    if (IsKeyPressed(KEY_LEFT))
        move(*isMarketplaceOpen, posX, posY, -1, 0);

    if (IsKeyPressed(KEY_DOWN))
        move(*isMarketplaceOpen, posX, posY, 0, 1);

    if (IsKeyPressed(KEY_RIGHT))
        move(*isMarketplaceOpen, posX, posY, 1, 0);

    if (IsKeyPressed(KEY_KP_1) || IsKeyPressed(KEY_ONE))
        handleSelectPlant(*isMarketplaceOpen, balance, selectedItem, 0);

    if (IsKeyPressed(KEY_KP_2) || IsKeyPressed(KEY_TWO))
        handleSelectPlant(*isMarketplaceOpen, balance, selectedItem, 1);

    if (IsKeyPressed(KEY_KP_3) || IsKeyPressed(KEY_THREE))
        handleSelectPlant(*isMarketplaceOpen, balance, selectedItem, 2);

    if (IsKeyPressed(KEY_KP_4) || IsKeyPressed(KEY_FOUR))
        handleSelectPlant(*isMarketplaceOpen, balance, selectedItem, 3);

    if (IsKeyPressed(KEY_KP_5) || IsKeyPressed(KEY_FIVE))
        handleSelectPlant(*isMarketplaceOpen, balance, selectedItem, 4);

    if (IsKeyPressed(KEY_E))
        buyPlantOrHarvest(*isMarketplaceOpen, *posX, *posY, *selectedItem, energy, balance);

    if (IsKeyPressed(KEY_S))
        waterPlant(*isMarketplaceOpen, &yer[*posY][*posX], energy, balance);

    if (IsKeyPressed(KEY_SPACE))
        nextDay(*isMarketplaceOpen, day, energy);

    if (IsKeyPressed(KEY_P))
        toggleMarketplace(isMarketplaceOpen);

    if (IsKeyPressed(KEY_ESCAPE))
        currentState = GAME_PAUSE;

    if (devMode && IsKeyPressed(KEY_O))
        currentState = GAME_OVER;

    if (devMode && IsKeyPressed(KEY_D))
        *balance = 0;
}
void handlePauseInput(int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem)
{
    if (IsKeyPressed(KEY_ESCAPE))
        currentState = GAME_PLAYING;
    if (IsKeyPressed(KEY_ENTER))
        newGame(0, isMarketplaceOpen, posX, posY, day, energy, balance, selectedItem);
}
void handleGameOverInput(int *isMarketplaceOpen, int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem)
{
    if (IsKeyPressed(KEY_ENTER))
        newGame(0, isMarketplaceOpen, posX, posY, day, energy, balance, selectedItem);
}

// Render & UI
void drawCenteredText(const char *text, int fontSize, float height, Color color)
{
    DrawText(text, (SCREEN_WIDTH - MeasureText(text, fontSize)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / height), fontSize, color);
}
void drawBeginMenu(Rectangle menu)
{
    DrawRectangleRec(menu, BROWN);
    DrawRectangleLinesEx(menu, 16.0f, DARKBROWN);
    drawCenteredText("Akilli Tarla ve Pazar Simulasyonu", 36, 1.2f, DARKBROWN);

    drawCenteredText("Topragini ek, bitkilerini sula ve gunleri ilerleterek hasat et.", 24, 1.4f, RAYWHITE);
    drawCenteredText("Kazandigin urunleri pazarda satarak sermayeni katla!", 24, 1.5f, RAYWHITE);

    if (showWatermarks)
    {
        drawCenteredText("Gelistirenler", 24, 2.0f, RAYWHITE);
        drawCenteredText("26253601 - Ismail Serhan Ari", 24, 2.25f, RAYWHITE);
        drawCenteredText("26253045 - Ahmet Bilal Kurt", 24, 2.5f, RAYWHITE);
    }

    drawCenteredText("Oyuna baslamak icin ENTER'i tusla!", 24, 4.0f, YELLOW);

    if (IsKeyPressed(KEY_ENTER))
    {
        currentState = GAME_PLAYING;
    }
}
void drawFarmCells()
{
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
}
void drawStatusMenu(int posX, int posY, int day, int energy, int balance, int selectedItem)
{
    Rectangle statusMenu = {SCREEN_WIDTH / 2, 0, SCREEN_WIDTH / 2, SCREEN_HEIGHT};
    DrawRectangleRec(statusMenu, BROWN);
    DrawRectangleLinesEx(statusMenu, 16.0f, DARKBROWN);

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
            DrawText(TextFormat("%s: %d", ambar[sortedAmbar[i].bitkiTuru - 1].urunAdi, ambar[sortedAmbar[i].bitkiTuru - 1].miktar), (SCREEN_WIDTH / 2) + 24 + (160 * i), (SCREEN_HEIGHT / 2) - 64, 18, bitkiRenkleri[sortedAmbar[i].bitkiTuru - 1]);
        }
        else
        {
            DrawText(TextFormat("%s: %d", ambar[sortedAmbar[i].bitkiTuru - 1].urunAdi, ambar[sortedAmbar[i].bitkiTuru - 1].miktar), (SCREEN_WIDTH / 2) + 24 + (160 * (i - 3)), (SCREEN_HEIGHT / 2) - 48, 18, bitkiRenkleri[sortedAmbar[i].bitkiTuru - 1]);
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

    if (showWatermarks)
    {
        DrawText("26253601 - Ismail Serhan Ari", 4, SCREEN_HEIGHT - 24 * 1.5f, 18, RAYWHITE);
        DrawText("26253045 - Ahmet Bilal Kurt", 4, SCREEN_HEIGHT - 12 * 1.5f, 18, RAYWHITE);
    }

    if (!energy)
        DrawText("Bu islem icin yeterli enerjin yok. Sonraki gune gec.", (SCREEN_WIDTH / 2) + 24, SCREEN_HEIGHT - 24 * 1.5f, 18, RED);
}
void drawMarketplace(Rectangle menu, int balance)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.5f));
    DrawRectangleRec(menu, BROWN);
    DrawRectangleLinesEx(menu, 16.0f, DARKBROWN);

    drawCenteredText("Pazar Yeri", 36, 1.2f, DARKBROWN);
    drawCenteredText("Satmak istedigin bir urunun numarasini tusla.", 24, 1.35f, RAYWHITE);
    drawCenteredText("Hepsini satmak istiyorsan S tusuna bas.", 24, 1.5f, RAYWHITE);

    for (int i = 0; i < 5; i++)
    {
        DrawText(TextFormat("%d. %s: %d", i + 1, sortedAmbar[i].urunAdi, ambar[sortedAmbar[i].bitkiTuru - 1].miktar), 144 * (i + 1), SCREEN_HEIGHT - (SCREEN_HEIGHT / 2.0f), 19, RAYWHITE);
    }

    drawCenteredText("Geri Donmek icin P tusuna bas.", 24, 2.5f, YELLOW);
    drawCenteredText(TextFormat("Mevcut Para: %d TL", balance), 18, 3.2f, RAYWHITE);
}
void drawPauseScreen(Rectangle menu)
{
    DrawRectangleRec(menu, BROWN);
    DrawRectangleLinesEx(menu, 16.0f, DARKBROWN);

    drawCenteredText("Oyun Duraklatildi.", 36, 1.2f, DARKBROWN);

    drawCenteredText("Oyuna donmek icin tekrar ESC tusuna bas.", 24, 2.0f, RAYWHITE);
    drawCenteredText("Yeni bir oyuna baslamak icin ENTER'i tusla!", 24, 2.4f, YELLOW);
}
void drawGameOverScreen(Rectangle menu)
{
    DrawRectangleRec(menu, BROWN);
    DrawRectangleLinesEx(menu, 16.0f, DARKBROWN);

    drawCenteredText("Oyun Bitti.", 36, 1.2f, DARKBROWN);

    drawCenteredText("Yeni bir oyuna baslamak icin ENTER'i tusla!", 24, 2.4f, YELLOW);
}
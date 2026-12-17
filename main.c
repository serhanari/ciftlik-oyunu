#include <stdio.h>
#include <string.h>
#include <raylib.h>

#define COUNT_X 8
#define COUNT_Y 8
#define CELL_SIZE 48
#define SCREEN_WIDTH 960
#define SCREEN_HEIGHT CELL_SIZE *(COUNT_Y + 2)

int devMode = 1;
int showWatermarks = 1;

typedef struct
{
    char recordType[50];
    int record;
} Records;

Records records[4];

typedef struct
{
    int UrunID;
    char UrunAdi[20];
    int Miktar;
    int ToplamDeger;
} prevPlantData;

prevPlantData pData[1024];
int dailyWealth[1024];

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

AmbarUrunu ambar[5];

AmbarUrunu sortedAmbar[5];

Color bitkiRenkleri[5] = {
    (Color){245, 200, 50, 255},  // 1: Bugday (Altin Sarisi)
    (Color){255, 120, 20, 255},  // 2: Arpa / Misir (Turuncu)
    (Color){225, 45, 55, 255},   // 3: Pancar / Domates (Kirmizi)
    (Color){235, 215, 175, 255}, // 4: Patates (Acik Krem)
    (Color){255, 65, 165, 255}   // 5: Cilek (Pembe/Fusya)
};

// Cycle
void checkFilesExist();
void mapGeneration();
void mapRead(Parsel place[COUNT_Y][COUNT_X]);
void writeFarmDiary();
void readFarmDiary(int *pIndex, int *dIndex);
void newGame(int firstGame, int enableGeneration, int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex, int *roundStartDIndex);
void nextDay(int isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *day, int *energy, int *balance, int *dIndex);
int checkGameOver(Parsel place[COUNT_Y][COUNT_X], int day, int balance, int *pIndex);

// Gameplay
void move(int isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int mX, int mY);
void handleSelectPlant(int isMarketplaceOpen, int *balance, int *selectedItem, int selection);
void buyPlantOrHarvest(int isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int posX, int posY, int selectedItem, int *energy, int *balance);
void waterPlant(int isMarketplaceOpen, Parsel *selectedCell, int *energy, int *balance);
void sellPlant(int selectedItem, int *balance);
void sellAllPlants(int *balance);
void toggleMarketplace(int *isMarketplaceOpen);
void sortAmbar();

// Input
void handleGamingInput(int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex);
void handlePauseInput(int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex, int *roundStartDIndex);
void handleGameOverInput(int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex, int *roundStartDIndex);

// Render / UI
void drawCenteredText(const char *text, int fontSize, float height, Color color);
void drawBeginMenu(Rectangle menu, Rectangle gameHistoryMenu, int *isGameHistoryMenuOpen, int *historyPagination);
void drawFarmCells(Parsel place[COUNT_Y][COUNT_X]);
void drawStatusMenu(Parsel place[COUNT_Y][COUNT_X], int posX, int posY, int day, int energy, int balance, int selectedItem);
void drawMarketplace(Rectangle menu, int balance);
void drawPauseScreen(Rectangle menu);
void drawGameOverScreen(Rectangle menu);

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Çiftlik Oyunu");
    SetExitKey(KEY_NULL);
    SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));

    int pIndex = 0;
    int dIndex = 0;
    int roundStartDIndex = 0;

    checkFilesExist();
    readFarmDiary(&pIndex, &dIndex);

    int posX, posY;
    int day;
    int energy;
    int balance;
    int selectedItem;
    int isMarketplaceOpen = 0;
    int isGameHistoryMenuOpen = 0;
    int historyPagination = 0;

    Parsel yer[COUNT_Y][COUNT_X];

    newGame(1, 1, &isMarketplaceOpen, yer, &posX, &posY, &day, &energy, &balance, &selectedItem, &dIndex, &roundStartDIndex);

    Rectangle blankMenu = {SCREEN_WIDTH / 24, SCREEN_HEIGHT / 24, SCREEN_WIDTH - (SCREEN_WIDTH / 12), SCREEN_HEIGHT - (SCREEN_HEIGHT / 12)};
    Rectangle altBlankMenu = {SCREEN_WIDTH / 12, SCREEN_HEIGHT / 12, SCREEN_WIDTH - (SCREEN_WIDTH / 6), SCREEN_HEIGHT - (SCREEN_HEIGHT / 6)};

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
            drawBeginMenu(blankMenu, altBlankMenu, &isGameHistoryMenuOpen, &historyPagination);

            break;
        case GAME_PLAYING:
            // GAME_PLAYING state render
            drawFarmCells(yer);

            drawStatusMenu(yer, posX, posY, day, energy, balance, selectedItem);

            if (isMarketplaceOpen)
                drawMarketplace(blankMenu, balance);

            handleGamingInput(&isMarketplaceOpen, yer, &posX, &posY, &day, &energy, &balance, &selectedItem, &dIndex);

            if (checkGameOver(yer, day, balance, &pIndex))
                currentState = GAME_OVER;

            break;
        case GAME_PAUSE:
            drawPauseScreen(blankMenu);

            handlePauseInput(&isMarketplaceOpen, yer, &posX, &posY, &day, &energy, &balance, &selectedItem, &dIndex, &roundStartDIndex);

            break;
        case GAME_OVER:
            drawGameOverScreen(blankMenu);

            handleGameOverInput(&isMarketplaceOpen, yer, &posX, &posY, &day, &energy, &balance, &selectedItem, &dIndex, &roundStartDIndex);

            break;
        default:
            break;
        }
        EndDrawing();
    }

    writeFarmDiary();

    CloseWindow();
}

// Cycle
#include <stdio.h>

void checkFilesExist()
{
    FILE *file = NULL;

    file = fopen("arazi.txt", "r");
    if (file != NULL)
    {
        fclose(file);
    }
    else
    {
        file = fopen("arazi.txt", "w");
        fclose(file);
    }

    file = fopen("fiyatlar.txt", "r");
    if (file != NULL)
    {
        fclose(file);
    }
    else
    {
        file = fopen("fiyatlar.txt", "w");
        fprintf(file,
                "1 Bugday 10 25\n"
                "2 Misir 20 50\n"
                "3 Domates 30 75\n"
                "4 Patates 15 40\n"
                "5 Cilek 50 130\n");
        fclose(file);
    }

    file = fopen("ciftlik_defteri.txt", "r");
    if (file != NULL)
    {
        fclose(file);
    }
    else
    {
        file = fopen("ciftlik_defteri.txt", "w");
        fprintf(file,
                "playedGames 0\n"
                "highestWealth 0\n"
                "lastGameDays 0\n"
                "lastGameWealth 0\n");
        fclose(file);
    }
}

void mapGeneration()
{
    FILE *araziWrite = fopen("arazi.txt", "w");

    for (int i = 0; i < COUNT_Y; i++)
    {
        for (int j = 0; j < COUNT_X; j++)
        {
            if (i == 0 || j == 0 || i % 2 == 0)
            {
                fprintf(araziWrite, "0 ");
            }
            else
            {
                int val = GetRandomValue(1, 100);

                if (val >= 60)
                    fprintf(araziWrite, "0 ");
                else if (30 >= val)
                    fprintf(araziWrite, "1 ");
                else
                    fprintf(araziWrite, "2 ");
            }
        }
        fprintf(araziWrite, "\n");
    }

    fclose(araziWrite);
}
void mapRead(Parsel place[COUNT_Y][COUNT_X])
{
    FILE *araziRead = fopen("arazi.txt", "r");

    for (int i = 0; i < COUNT_Y; i++)
    {

        for (int j = 0; j < COUNT_X; j++)
        {
            fscanf(araziRead, "%d", &place[i][j].zeminTipi);
        }
    }

    fclose(araziRead);

    if (devMode)
    {
        for (int i = 0; i < COUNT_Y; i++)
        {

            for (int j = 0; j < COUNT_X; j++)
            {
                printf("%d ", place[i][j].zeminTipi);
            }
            printf("\n");
        }
    }
}
void writeFarmDiary()
{
    FILE *summaryWrite = fopen("ciftlik_defteri.txt", "w");

    for (int i = 0; i < 4; i++)
    {
        fprintf(summaryWrite, "%s %d\n", records[i].recordType, records[i].record);
    }

    int pIndexW = 0;
    int dIndexW = 0;
    int dayCountW = 1;

    for (int i = 0; i < records[0].record; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            fprintf(summaryWrite, "%d %s %d %d\n", pData[pIndexW].UrunID, pData[pIndexW].UrunAdi, pData[pIndexW].Miktar, pData[pIndexW].ToplamDeger);
            pIndexW += 1;
        }

        for (int j = 0; j < 10; j++)
        {
            fprintf(summaryWrite, "%d %d\n", dayCountW, dailyWealth[dIndexW] ? dailyWealth[dIndexW] : 0);
            dayCountW += 1;
            dIndexW += 1;
        }
        dayCountW = 1;
    }

    fclose(summaryWrite);
}
void readFarmDiary(int *pIndex, int *dIndex)
{
    FILE *summaryRead = fopen("ciftlik_defteri.txt", "r");

    for (int i = 0; i < 4; i++)
    {
        fscanf(summaryRead, "%s %d", records[i].recordType, &records[i].record);
    }

    int pIndexR = 0;
    int dIndexR = 0;

    for (int i = 0; i < records[0].record; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            fscanf(summaryRead, "%d %s %d %d", &pData[pIndexR].UrunID, pData[pIndexR].UrunAdi, &pData[pIndexR].Miktar, &pData[pIndexR].ToplamDeger);
            pIndexR += 1;
        }

        for (int j = 0; j < 10; j++)
        {
            fscanf(summaryRead, "%*d %d", &dailyWealth[dIndexR]);
            dIndexR += 1;
        }
    }

    *pIndex = pIndexR;
    *dIndex = dIndexR;

    for (int i = 0; i < 4; i++)
    {
        printf("%s %d\n", records[i].recordType, records[i].record);
    }

    if (devMode)
    {
        pIndexR = 0;
        dIndexR = 0;
        int dayCount = 1;

        for (int i = 0; i < records[0].record; i++)
        {
            for (int j = 0; j < 5; j++)
            {
                printf("%d %s %d %d\n", pData[pIndexR].UrunID, pData[pIndexR].UrunAdi, pData[pIndexR].Miktar, pData[pIndexR].ToplamDeger);
                pIndexR += 1;
            }

            for (int j = 0; j < 10; j++)
            {
                printf("%d %d\n", dayCount, dailyWealth[dIndexR]);
                dayCount += 1;
                dIndexR += 1;
            }
            dayCount = 1;
        }
    }

    fclose(summaryRead);
}
void newGame(int firstGame, int enableGeneration, int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex, int *roundStartDIndex)
{

    if (!firstGame)
    {
        if (currentState == GAME_OVER)
            *dIndex = *roundStartDIndex + 10;
        else
            *dIndex = *roundStartDIndex;
    }

    *roundStartDIndex = *dIndex;

    // Yeni oyun bloğunu (10 gün) temizle ki yarım kalan/eski veriler kalmasın
    for (int i = 0; i < 10 && (*roundStartDIndex + i) < 1024; i++)
    {
        dailyWealth[*roundStartDIndex + i] = 0;
    }

    *posX = 0;
    *posY = 0;
    *day = 1;
    *energy = 10;
    *balance = 100;
    dailyWealth[*dIndex] = *balance;
    *dIndex += 1;
    *selectedItem = 0;
    *isMarketplaceOpen = 0;

    if (enableGeneration)
        mapGeneration();
    mapRead(place);

    FILE *fiyatlar = fopen("fiyatlar.txt", "r");

    for (int i = 0; i < 5; i++)
    {
        fscanf(fiyatlar, "%d %s %d %d",
               &ambar[i].bitkiTuru,
               ambar[i].urunAdi,
               &ambar[i].birimAlisFiyati,
               &ambar[i].birimSatisFiyati);

        ambar[i].miktar = 0;
        ambar[i].toplamDeger = ambar[i].miktar * ambar[i].birimSatisFiyati;

        sortedAmbar[i] = ambar[i];
    }

    if (devMode)
    {
        for (int i = 0; i < 5; i++)
        {
            printf("%d %s %d %d %d %d\n",
                   ambar[i].bitkiTuru,
                   ambar[i].urunAdi,
                   ambar[i].birimAlisFiyati,
                   ambar[i].birimSatisFiyati,
                   ambar[i].miktar,
                   ambar[i].toplamDeger);
        }
    }

    fclose(fiyatlar);

    for (int i = 0; i < COUNT_Y; i++)
    {
        for (int j = 0; j < COUNT_X; j++)
        {
            place[i][j].bitkiTuru = 0;
            place[i][j].buyumeAsamasi = 0;
            place[i][j].sulandiMi = false;
        }
    }

    if (firstGame)
        currentState = GAME_BEGIN;
    else
        currentState = GAME_PLAYING;
}
void nextDay(int isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *day, int *energy, int *balance, int *dIndex)
{
    if (!isMarketplaceOpen)
    {
        *day += 1;
        *energy = 10;

        if (*day <= 10 && *dIndex < 1024)
        {
            dailyWealth[*dIndex] = *balance;
            *dIndex += 1;
        }

        for (int i = 0; i < COUNT_Y; i++)
        {
            for (int j = 0; j < COUNT_X; j++)
            {
                if (place[i][j].bitkiTuru)
                {
                    if (place[i][j].sulandiMi && place[i][j].buyumeAsamasi != 2)
                    {
                        place[i][j].buyumeAsamasi += 1;
                    }
                    place[i][j].sulandiMi = false;
                }
            }
        }

        if (devMode)
            TraceLog(LOG_INFO, "Gun - %d", *day);
    }
}
int checkGameOver(Parsel place[COUNT_Y][COUNT_X], int day, int balance, int *pIndex)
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
            if (place[i][j].bitkiTuru > 0)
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
        sortAmbar();
        for (int i = 0; i < 5; i++)
        {
            pData[*pIndex].UrunID = sortedAmbar[i].bitkiTuru;
            strcpy(pData[*pIndex].UrunAdi, sortedAmbar[i].urunAdi);
            pData[*pIndex].Miktar = sortedAmbar[i].miktar;
            pData[*pIndex].ToplamDeger = sortedAmbar[i].toplamDeger;
            *pIndex += 1;
        }
        records[0].record += 1;
        records[3].record = balance;
        if (balance > records[1].record)
        {
            records[1].record = balance;
        }
        records[2].record = day > 10 ? 10 : day;

        return 1;
    }
    return 0;
}

// Gameplay
void move(int isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int mX, int mY)
{
    int dX = *posX + mX;
    int dY = *posY + mY;
    if (!isMarketplaceOpen)
    {

        if (mX != 0)
        {
            if (dX >= 0 && dX < COUNT_X && place[dY][dX].zeminTipi != 1 && place[dY][dX].zeminTipi != 2)
            {
                *posX = dX;
                *posY = dY;

                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                if (devMode)
                    TraceLog(LOG_INFO, "Koordinat: (%d, %d)", dX, dY);
                if (devMode)
                    TraceLog(LOG_INFO, "Ekilmis Bitki: %s", place[dY][dX].bitkiTuru ? ambar[place[dY][dX].bitkiTuru - 1].urunAdi : "Yok");
                if (devMode && place[dY][dX].bitkiTuru)
                {
                    if (place[dY][dX].buyumeAsamasi == 0)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                    if (place[dY][dX].buyumeAsamasi == 1)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                    if (place[dY][dX].buyumeAsamasi == 2)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                    TraceLog(LOG_INFO, "Sulandi mi?: %s", place[dY][dX].sulandiMi ? "Evet" : "Hayir");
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
            if (dY >= 0 && dY < COUNT_Y && place[dY][dX].zeminTipi != 1 && place[dY][dX].zeminTipi != 2)
            {
                *posX = dX;
                *posY = dY;

                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY)*CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
                // DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
                if (devMode)
                    TraceLog(LOG_INFO, "Koordinat: (%d, %d)", dX, dY);
                if (devMode)
                    TraceLog(LOG_INFO, "Ekilmis Bitki: %s", place[dY][dX].bitkiTuru ? ambar[place[dY][dX].bitkiTuru - 1].urunAdi : "Yok");
                if (devMode && place[dY][dX].bitkiTuru)
                {
                    if (place[dY][dX].buyumeAsamasi == 0)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Tohum");
                    if (place[dY][dX].buyumeAsamasi == 1)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Filiz");
                    if (place[dY][dX].buyumeAsamasi == 2)
                        TraceLog(LOG_INFO, "Buyume Asamasi: %s", "Olgun");

                    TraceLog(LOG_INFO, "Sulandi mi?: %s", place[dY][dX].sulandiMi ? "Evet" : "Hayir");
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
void buyPlantOrHarvest(int isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int posX, int posY, int selectedItem, int *energy, int *balance)
{
    if (!isMarketplaceOpen)
    {
        if (devMode)
            TraceLog(LOG_INFO, "[%d, %d] koordinatida ekim yapilmaya calisildi.", posX, posY);
        if (*energy)
        {
            if (!(place[posY][posX].bitkiTuru))
            {
                if (ambar[selectedItem].miktar > 0)
                {
                    place[posY][posX].bitkiTuru = selectedItem + 1;
                    ambar[selectedItem].miktar -= 1;
                    ambar[selectedItem].toplamDeger -= ambar[selectedItem].birimSatisFiyati;
                    *energy -= 1;
                    sortAmbar();

                    if (devMode)
                        TraceLog(LOG_INFO, "%d", place[posY][posX].bitkiTuru);
                }
                else if (*balance >= ambar[selectedItem].birimAlisFiyati)
                {
                    place[posY][posX].bitkiTuru = selectedItem + 1;
                    *balance -= ambar[selectedItem].birimAlisFiyati;
                    *energy -= 1;

                    if (devMode)
                        TraceLog(LOG_INFO, "%d", place[posY][posX].bitkiTuru);
                }
            }
            else if (place[posY][posX].buyumeAsamasi == 2)
            {
                ambar[place[posY][posX].bitkiTuru - 1].miktar += 1;
                ambar[place[posY][posX].bitkiTuru - 1].toplamDeger = ambar[place[posY][posX].bitkiTuru - 1].miktar * ambar[place[posY][posX].bitkiTuru - 1].birimSatisFiyati;

                place[posY][posX].bitkiTuru = 0;
                place[posY][posX].buyumeAsamasi = 0;
                place[posY][posX].sulandiMi = false;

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
                TraceLog(LOG_INFO, "Sulanamadı, yeterli enerji yok.");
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
        ambar[sortedAmbar[selectedItem].bitkiTuru - 1].toplamDeger = ambar[sortedAmbar[selectedItem].bitkiTuru - 1].miktar * ambar[sortedAmbar[selectedItem].bitkiTuru - 1].birimSatisFiyati;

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
    }
    if (devMode)
        TraceLog(LOG_INFO, "Tum urunler satildi.");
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
void handleGamingInput(int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex)
{
    if (IsKeyPressed(KEY_UP))
        move(*isMarketplaceOpen, place, posX, posY, 0, -1);

    if (IsKeyPressed(KEY_LEFT))
        move(*isMarketplaceOpen, place, posX, posY, -1, 0);

    if (IsKeyPressed(KEY_DOWN))
        move(*isMarketplaceOpen, place, posX, posY, 0, 1);

    if (IsKeyPressed(KEY_RIGHT))
        move(*isMarketplaceOpen, place, posX, posY, 1, 0);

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
        buyPlantOrHarvest(*isMarketplaceOpen, place, *posX, *posY, *selectedItem, energy, balance);

    if (IsKeyPressed(KEY_S))
        waterPlant(*isMarketplaceOpen, &place[*posY][*posX], energy, balance);

    if (IsKeyPressed(KEY_SPACE))
        nextDay(*isMarketplaceOpen, place, day, energy, balance, dIndex);

    if (IsKeyPressed(KEY_P))
        toggleMarketplace(isMarketplaceOpen);

    if (IsKeyPressed(KEY_ESCAPE))
        currentState = GAME_PAUSE;

    if (devMode && IsKeyPressed(KEY_O))
        currentState = GAME_OVER;

    if (devMode && IsKeyPressed(KEY_D))
        *balance = 0;
}
void handlePauseInput(int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex, int *roundStartDIndex)
{
    if (IsKeyPressed(KEY_ESCAPE))
        currentState = GAME_PLAYING;
    if (IsKeyPressed(KEY_ENTER))
        newGame(0, 1, isMarketplaceOpen, place, posX, posY, day, energy, balance, selectedItem, dIndex, roundStartDIndex);
}
void handleGameOverInput(int *isMarketplaceOpen, Parsel place[COUNT_Y][COUNT_X], int *posX, int *posY, int *day, int *energy, int *balance, int *selectedItem, int *dIndex, int *roundStartDIndex)
{
    if (IsKeyPressed(KEY_ENTER))
        newGame(0, 1, isMarketplaceOpen, place, posX, posY, day, energy, balance, selectedItem, dIndex, roundStartDIndex);
}

// Render & UI
void drawCenteredText(const char *text, int fontSize, float height, Color color)
{
    DrawText(text, (SCREEN_WIDTH - MeasureText(text, fontSize)) / 2, SCREEN_HEIGHT - (SCREEN_HEIGHT / height), fontSize, color);
}
void drawBeginMenu(Rectangle menu, Rectangle gameHistoryMenu, int *isGameHistoryMenuOpen, int *historyPagination)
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

    if (*isGameHistoryMenuOpen)
    {
        if (records[0].record)
        {
            DrawRectangleRec(gameHistoryMenu, DARKBROWN);
            drawCenteredText("Istatistikler", 18, 1.10f, YELLOW);
            drawCenteredText(TextFormat("Oynanan Oyunlar: %d", records[0].record), 16, 1.13f, RAYWHITE);
            drawCenteredText(TextFormat("En Yuksek Sermaye: %d", records[1].record), 16, 1.19f, RAYWHITE);
            drawCenteredText(TextFormat("Son oyunda oynanan gun: %d", records[2].record), 16, 1.26f, RAYWHITE);
            drawCenteredText(TextFormat("Son oyundaki sermaye: %d", records[3].record), 16, 1.33f, RAYWHITE);

            drawCenteredText(TextFormat("Oyun #%d", *historyPagination + 1), 18, 1.45f, YELLOW);

            drawCenteredText(TextFormat("%s -> Miktar: %d, Toplam Deger: %d", pData[0 + *historyPagination * 5].UrunAdi, pData[0 + *historyPagination * 5].Miktar, pData[0 + *historyPagination * 5].ToplamDeger), 16, 1.56f, RAYWHITE);
            drawCenteredText(TextFormat("%s -> Miktar: %d, Toplam Deger: %d", pData[1 + *historyPagination * 5].UrunAdi, pData[1 + *historyPagination * 5].Miktar, pData[1 + *historyPagination * 5].ToplamDeger), 16, 1.68f, RAYWHITE);
            drawCenteredText(TextFormat("%s -> Miktar: %d, Toplam Deger: %d", pData[2 + *historyPagination * 5].UrunAdi, pData[2 + *historyPagination * 5].Miktar, pData[2 + *historyPagination * 5].ToplamDeger), 16, 1.81f, RAYWHITE);
            drawCenteredText(TextFormat("%s -> Miktar: %d, Toplam Deger: %d", pData[3 + *historyPagination * 5].UrunAdi, pData[3 + *historyPagination * 5].Miktar, pData[3 + *historyPagination * 5].ToplamDeger), 16, 1.96f, RAYWHITE);
            drawCenteredText(TextFormat("%s -> Miktar: %d, Toplam Deger: %d", pData[4 + *historyPagination * 5].UrunAdi, pData[4 + *historyPagination * 5].Miktar, pData[4 + *historyPagination * 5].ToplamDeger), 16, 2.13f, RAYWHITE);

            drawCenteredText(TextFormat("1. Gun: %d", dailyWealth[0 + *historyPagination * 10]), 14, 2.38f, RAYWHITE);
            drawCenteredText(TextFormat("2. Gun: %d", dailyWealth[1 + *historyPagination * 10]), 14, 2.62f, RAYWHITE);
            drawCenteredText(TextFormat("3. Gun: %d", dailyWealth[2 + *historyPagination * 10]), 14, 2.90f, RAYWHITE);
            drawCenteredText(TextFormat("4. Gun: %d", dailyWealth[3 + *historyPagination * 10]), 14, 3.22f, RAYWHITE);
            drawCenteredText(TextFormat("5. Gun: %d", dailyWealth[4 + *historyPagination * 10]), 14, 3.60f, RAYWHITE);
            drawCenteredText(TextFormat("6. Gun: %d", dailyWealth[5 + *historyPagination * 10]), 14, 4.05f, RAYWHITE);
            drawCenteredText(TextFormat("7. Gun: %d", dailyWealth[6 + *historyPagination * 10]), 14, 4.60f, RAYWHITE);
            drawCenteredText(TextFormat("8. Gun: %d", dailyWealth[7 + *historyPagination * 10]), 14, 5.28f, RAYWHITE);
            drawCenteredText(TextFormat("9. Gun: %d", dailyWealth[8 + *historyPagination * 10]), 14, 6.15f, RAYWHITE);
            drawCenteredText(TextFormat("10. Gun: %d", dailyWealth[9 + *historyPagination * 10]), 14, 7.30f, RAYWHITE);

            drawCenteredText("Gecmis oyunlarda gezmek icin sag sol yon tuslarini kullan.", 15, 9.2f, RAYWHITE);

            if (IsKeyPressed(KEY_LEFT))
            {
                if (*historyPagination > 0)
                {
                    *historyPagination -= 1;
                }
            }
            if (IsKeyPressed(KEY_RIGHT))
            {
                if (*historyPagination < records[0].record - 1)
                {
                    *historyPagination += 1;
                }
            }
        }
        else
        {
            DrawRectangleRec(gameHistoryMenu, DARKBROWN);
            drawCenteredText("Daha oyun oynanmadi.", 24, 2.0f, YELLOW);
        }
    }

    if (IsKeyPressed(KEY_I))
    {
        if (*isGameHistoryMenuOpen)
        {
            *isGameHistoryMenuOpen = 0;
        }
        else
        {
            *isGameHistoryMenuOpen = 1;
        }
    }

    if (IsKeyPressed(KEY_ENTER) && !(*isGameHistoryMenuOpen))
    {
        currentState = GAME_PLAYING;
    }
}
void drawFarmCells(Parsel place[COUNT_Y][COUNT_X])
{
    for (int i = 1; i <= COUNT_X; i++)
    {
        for (int j = 1; j <= COUNT_Y; j++)
        {
            switch (place[j - 1][i - 1].zeminTipi)
            {
            case 0:
                DrawRectangle(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, BROWN);
                DrawRectangleLines(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, (place[j - 1][i - 1].buyumeAsamasi == 2 && place[j - 1][i - 1].bitkiTuru > 0 ? bitkiRenkleri[place[j - 1][i - 1].bitkiTuru - 1] : BLACK));
                DrawRectangleLines(i * CELL_SIZE + 1, j * CELL_SIZE + 1, CELL_SIZE - 1, CELL_SIZE - 1, (place[j - 1][i - 1].sulandiMi ? BLUE : BLANK));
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

            if (place[j - 1][i - 1].bitkiTuru)
            {
                if (place[j - 1][i - 1].buyumeAsamasi == 0)
                    DrawCircle(i * CELL_SIZE + CELL_SIZE / 2, j * CELL_SIZE + CELL_SIZE / 2, 4, bitkiRenkleri[place[j - 1][i - 1].bitkiTuru - 1]);
                if (place[j - 1][i - 1].buyumeAsamasi == 1)
                    DrawCircle(i * CELL_SIZE + CELL_SIZE / 2, j * CELL_SIZE + CELL_SIZE / 2, 8, bitkiRenkleri[place[j - 1][i - 1].bitkiTuru - 1]);
                if (place[j - 1][i - 1].buyumeAsamasi == 2)
                    DrawCircle(i * CELL_SIZE + CELL_SIZE / 2, j * CELL_SIZE + CELL_SIZE / 2, 12, bitkiRenkleri[place[j - 1][i - 1].bitkiTuru - 1]);
            }
        }
    }
}
void drawStatusMenu(Parsel place[COUNT_Y][COUNT_X], int posX, int posY, int day, int energy, int balance, int selectedItem)
{
    Rectangle statusMenu = {SCREEN_WIDTH / 2, 0, SCREEN_WIDTH / 2, SCREEN_HEIGHT};
    DrawRectangleRec(statusMenu, BROWN);
    DrawRectangleLinesEx(statusMenu, 16.0f, DARKBROWN);

    DrawRectangleLines((posX + 1) * CELL_SIZE, (posY + 1) * CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);

    DrawText(TextFormat("Gun - %d", day), (SCREEN_WIDTH / 2) + 24, 24, 36, WHITE);
    DrawText(TextFormat("Enerji: %d", energy), SCREEN_WIDTH - MeasureText("Enerji: 1", 24) * 2, 24, 36, WHITE);

    DrawText(TextFormat("Ekilmis Bitki: %s", place[posY][posX].bitkiTuru ? ambar[place[posY][posX].bitkiTuru - 1].urunAdi : "Yok"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 96 * 1.5f, 18, RAYWHITE);
    DrawText(TextFormat("Mevcut Para: %d", balance), SCREEN_WIDTH - MeasureText(TextFormat("Mevcut Para: %d", balance), 28), (SCREEN_HEIGHT / 2) - 98 * 1.5f, 24, RAYWHITE);

    if (place[posY][posX].bitkiTuru)
    {
        if (place[posY][posX].buyumeAsamasi == 0)
            DrawText(TextFormat("Buyume Asamasi: %s", "Tohum"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 84 * 1.5f, 18, RAYWHITE);
        if (place[posY][posX].buyumeAsamasi == 1)
            DrawText(TextFormat("Buyume Asamasi: %s", "Filiz"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 84 * 1.5f, 18, RAYWHITE);
        if (place[posY][posX].buyumeAsamasi == 2)
            DrawText(TextFormat("Buyume Asamasi: %s", "Olgun"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 84 * 1.5f, 18, RAYWHITE);

        DrawText(TextFormat("Sulama Durumu: %s", place[posY][posX].sulandiMi ? "Sulandi" : "Sulanmadi"), (SCREEN_WIDTH / 2) + 24, (SCREEN_HEIGHT / 2) - 72 * 1.5f, 18, RAYWHITE);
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

    if (showWatermarks)
    {
        drawCenteredText("Gelistirenler", 24, 1.5f, RAYWHITE);
        drawCenteredText("26253601 - Ismail Serhan Ari", 24, 1.65f, RAYWHITE);
        drawCenteredText("26253045 - Ahmet Bilal Kurt", 24, 1.8f, RAYWHITE);
    }

    drawCenteredText("Oyuna donmek icin tekrar ESC tusuna bas.", 24, 2.0f, RAYWHITE);
    drawCenteredText("Yeni bir oyuna baslamak icin ENTER'i tusla!", 24, 2.4f, YELLOW);
}
void drawGameOverScreen(Rectangle menu)
{
    DrawRectangleRec(menu, BROWN);
    DrawRectangleLinesEx(menu, 16.0f, DARKBROWN);

    drawCenteredText("Oyun Bitti.", 36, 1.2f, DARKBROWN);

    if (showWatermarks)
    {
        drawCenteredText("Gelistirenler", 24, 1.7f, RAYWHITE);
        drawCenteredText("26253601 - Ismail Serhan Ari", 24, 1.85f, RAYWHITE);
        drawCenteredText("26253045 - Ahmet Bilal Kurt", 24, 2.0f, RAYWHITE);
    }

    drawCenteredText("Yeni bir oyuna baslamak icin ENTER'i tusla!", 24, 2.4f, YELLOW);
}
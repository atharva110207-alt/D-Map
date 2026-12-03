#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <windows.h>
#include "min_heap.h"

#define LOGICAL_COLS 54
#define LOGICAL_ROWS 21
#define MAIN_X 11
#define MAIN_Y 7

// Compact 88x34 pixel canvas (17 terminal lines tall -> fits VS Code without scrolling)
#define PW 88
#define PH 34

typedef struct {
    unsigned char r, g, b;
} RGB;

static const RGB C_BG_MINT      = {134, 247, 178};
static const RGB C_BORDER_DARK  = {26,  28,  52};
static const RGB C_MAP_GRASS    = {200, 249, 214};
static const RGB C_SIDE_CREAM   = {252, 243, 234};
static const RGB C_ORANGE_HDR   = {245, 114, 26};
static const RGB C_PURPLE_BADGE = {126, 63,  242};
static const RGB C_ROAD_GRAY    = {104, 115, 130};
static const RGB C_POND_BLUE    = {56,  189, 248};
static const RGB C_TREE_GREEN   = {22,  185, 92};
static const RGB C_WOOD_BROWN   = {128, 64,  24};
static const RGB C_HOME_YELLOW  = {253, 216, 53};
static const RGB C_FLAG_RED     = {239, 68,  68};
static const RGB C_WHITE        = {255, 255, 255};
static const RGB C_CARD_IDLE    = {236, 240, 248};
static const RGB C_CARD_ACTIVE  = {254, 252, 191};
static const RGB C_CARD_RING    = {34,  197, 94};

static const RGB ROOF_COLORS[6] = {
    {43, 127, 255}, {236, 72, 153}, {22, 163, 74},
    {234, 88, 12},  {139, 92, 246}, {14, 165, 233}
};

static const RGB WALL_COLORS[6] = {
    {191, 219, 254}, {251, 207, 232}, {187, 247, 208},
    {254, 215, 170}, {221, 214, 254}, {186, 230, 253}
};

static RGB fb[PH][PW];
static char textOverlay[PH / 2][PW];
static RGB  textFg[PH / 2][PW];

void flushInputBuffer() {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

void setupConsole() {
    SetConsoleOutputCP(65001);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= 0x0004; // ENABLE_VIRTUAL_TERMINAL_PROCESSING
    SetConsoleMode(hOut, dwMode);
}

void clearScreen() {
    system("cls");
}

void setPixel(int x, int y, RGB c) {
    if (x >= 0 && x < PW && y >= 0 && y < PH) fb[y][x] = c;
}

void fillRect(int x0, int y0, int w, int h, RGB c) {
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++)
            setPixel(x, y, c);
}

void drawBoxOutline(int x0, int y0, int w, int h, RGB border, RGB fill) {
    fillRect(x0, y0, w, h, fill);
    for (int x = x0; x < x0 + w; x++) {
        setPixel(x, y0, border);
        setPixel(x, y0 + h - 1, border);
    }
    for (int y = y0; y < y0 + h; y++) {
        setPixel(x0, y, border);
        setPixel(x0 + w - 1, y, border);
    }
}

void putText(int cellX, int cellY, const char *str, RGB fg) {
    if (cellY < 0 || cellY >= PH / 2) return;
    for (int i = 0; str[i] != '\0' && (cellX + i) < PW; i++) {
        if (cellX + i >= 0) {
            textOverlay[cellY][cellX + i] = str[i];
            textFg[cellY][cellX + i] = fg;
        }
    }
}

void drawTree(int cx, int cy) {
    fillRect(cx - 1, cy + 1, 2, 2, C_WOOD_BROWN);
    fillRect(cx - 2, cy - 1, 4, 2, C_TREE_GREEN);
}

void drawMainHome(int cx, int cy) {
    setPixel(cx, cy - 4, C_BORDER_DARK);
    fillRect(cx + 1, cy - 5, 2, 2, C_FLAG_RED);
    for (int row = 0; row < 3; row++) {
        int span = row + 2;
        fillRect(cx - span, cy - 3 + row, span * 2 + 1, 1, C_ORANGE_HDR);
    }
    drawBoxOutline(cx - 3, cy, 7, 4, C_BORDER_DARK, C_HOME_YELLOW);
    fillRect(cx - 1, cy + 2, 3, 2, C_WOOD_BROWN);
    putText(cx - 3, (cy + 4) / 2, "MY HOME", C_BORDER_DARK);
}

void drawResidentHome(int cx, int cy, Home h, int showDistances) {
    int colorIdx = (h.id - 1) % 6;
    RGB roof = h.served ? C_TREE_GREEN : ROOF_COLORS[colorIdx];
    RGB wall = h.served ? C_MAP_GRASS  : WALL_COLORS[colorIdx];

    for (int row = 0; row < 2; row++) {
        int span = row + 1;
        fillRect(cx - span, cy - 1 + row, span * 2 + 1, 1, roof);
    }
    drawBoxOutline(cx - 2, cy + 1, 5, 3, C_BORDER_DARK, wall);
    setPixel(cx, cy + 2, C_WOOD_BROWN);

    RGB badgeBg = h.served ? C_CARD_RING : C_PURPLE_BADGE;
    fillRect(cx - 1, cy - 3, 3, 2, badgeBg);
    char badgeChar[2] = { h.served ? h.serviceIcon : (char)('0' + (h.id % 10)), '\0' };
    putText(cx, (cy - 3) / 2, badgeChar, C_WHITE);

    if (showDistances && !h.served) {
        char dStr[10];
        snprintf(dStr, sizeof(dStr), "%.1f", h.distance);
        putText(cx - 1, (cy + 4) / 2, dStr, C_BORDER_DARK);
    }
}

void drawDashedLine(int x0, int y0, int x1, int y1) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = (abs(dx) > abs(dy)) ? abs(dx) : abs(dy);
    if (steps == 0) return;

    for (int s = 0; s <= steps; s++) {
        int px = x0 + (dx * s) / steps;
        int py = y0 + (dy * s) / steps;
        if ((s / 2) % 2 == 0) setPixel(px, py, C_PURPLE_BADGE);
    }
}

void toMapPixel(int lx, int ly, int *px, int *py) {
    *px = 6 + (lx * 48) / LOGICAL_COLS;
    *py = 8 + (ly * 21) / LOGICAL_ROWS;
}

void renderStaticBoard(Home allHomes[], int totalHomes, int serviceChoice, int showDistances, const char *statusLine) {
    memset(textOverlay, ' ', sizeof(textOverlay));
    for (int r = 0; r < PH / 2; r++)
        for (int c = 0; c < PW; c++)
            textFg[r][c] = C_BORDER_DARK;

    // Outer Frame & Top Banner
    drawBoxOutline(0, 0, PW, PH, C_BORDER_DARK, C_BG_MINT);
    drawBoxOutline(22, 1, 42, 3, C_BORDER_DARK, C_ORANGE_HDR);
    putText(40, 1, "D M A P", C_WHITE);

    // Map Lawn Box
    drawBoxOutline(2, 5, 58, 27, C_BORDER_DARK, C_MAP_GRASS);

    // Crossroads
    fillRect(26, 6, 3, 25, C_ROAD_GRAY);
    for (int y = 7; y < 30; y += 3) setPixel(27, y, C_WHITE);

    fillRect(3, 18, 56, 3, C_ROAD_GRAY);
    for (int x = 5; x < 57; x += 4) fillRect(x, 19, 2, 1, C_WHITE);

    // Pond & Trees
    fillRect(35, 16, 8, 3, C_POND_BLUE);
    drawTree(7, 9);
    drawTree(8, 27);
    drawTree(18, 26);
    drawTree(34, 27);
    drawTree(52, 13);

    // Dashed Lines to Served Houses
    int mainPx, mainPy;
    toMapPixel(MAIN_X, MAIN_Y, &mainPx, &mainPy);
    for (int i = 0; i < totalHomes; i++) {
        if (allHomes[i].served) {
            int hx, hy;
            toMapPixel(allHomes[i].x, allHomes[i].y, &hx, &hy);
            drawDashedLine(mainPx + 2, mainPy + 1, hx, hy + 1);
        }
    }

    // Houses
    drawMainHome(mainPx, mainPy);
    for (int i = 0; i < totalHomes; i++) {
        int hx, hy;
        toMapPixel(allHomes[i].x, allHomes[i].y, &hx, &hy);
        drawResidentHome(hx, hy, allHomes[i], showDistances);
    }

    // Right Service Panel
    drawBoxOutline(62, 5, 24, 27, C_BORDER_DARK, C_SIDE_CREAM);
    drawBoxOutline(64, 3, 20, 3, C_BORDER_DARK, C_ORANGE_HDR);
    putText(67, 2, "CHOOSE SERVICE", C_WHITE);

    drawBoxOutline(65, 8, 18, 5, (serviceChoice == 1) ? C_CARD_RING : C_BORDER_DARK,
                   (serviceChoice == 1) ? C_CARD_ACTIVE : C_CARD_IDLE);
    fillRect(67, 10, 2, 2, C_HOME_YELLOW);
    putText(71, 5, "Electricity", C_BORDER_DARK);

    drawBoxOutline(65, 14, 18, 5, (serviceChoice == 2) ? C_CARD_RING : C_BORDER_DARK,
                   (serviceChoice == 2) ? C_CARD_ACTIVE : C_CARD_IDLE);
    fillRect(67, 16, 2, 2, C_FLAG_RED);
    putText(71, 8, "Food", C_BORDER_DARK);

    drawBoxOutline(65, 20, 18, 5, (serviceChoice == 3) ? C_CARD_RING : C_BORDER_DARK,
                   (serviceChoice == 3) ? C_CARD_ACTIVE : C_CARD_IDLE);
    fillRect(67, 22, 2, 2, C_POND_BLUE);
    putText(71, 11, "Water", C_BORDER_DARK);

    drawBoxOutline(64, 27, 20, 3, C_BORDER_DARK, C_PURPLE_BADGE);
    char resText[20];
    snprintf(resText, sizeof(resText), "Residents: %d", totalHomes);
    putText(68, 14, resText, C_WHITE);

    // Print the 17-line board cleanly once
    for (int cellY = 0; cellY < PH / 2; cellY++) {
        int topY = cellY * 2;
        int botY = cellY * 2 + 1;
        for (int x = 0; x < PW; x++) {
            char ch = textOverlay[cellY][x];
            if (ch != ' ') {
                RGB bg = fb[topY][x];
                RGB fg = textFg[cellY][x];
                printf("\033[1m\033[38;2;%d;%d;%dm\033[48;2;%d;%d;%dm%c",
                       fg.r, fg.g, fg.b, bg.r, bg.g, bg.b, ch);
            } else {
                RGB top = fb[topY][x];
                RGB bot = fb[botY][x];
                printf("\033[0m\033[38;2;%d;%d;%dm\033[48;2;%d;%d;%dm\xE2\x96\x80",
                       top.r, top.g, top.b, bot.r, bot.g, bot.b);
            }
        }
        printf("\033[0m\n");
    }
    printf("\033[1;36m STATUS:\033[0m %s\n", statusLine);
}

int isPositionValid(int x, int y, Home allHomes[], int count) {
    if (x < 5 || x >= LOGICAL_COLS - 6 || y < 3 || y >= LOGICAL_ROWS - 3) return 0;
    if (abs(x - MAIN_X) <= 7 && abs(y - MAIN_Y) <= 5) return 0;
    if (x >= 19 && x <= 26) return 0;
    if (y >= 9 && y <= 13) return 0;
    if (y >= 7 && y <= 11 && x >= 27 && x <= 38) return 0;

    for (int i = 0; i < count; i++) {
        if (abs(allHomes[i].x - x) <= 6 && abs(allHomes[i].y - y) <= 4) return 0;
    }
    return 1;
}

void syncAllHomesFromPQ(PriorityQueue *pq, Home allHomes[], int *totalCount) {
    *totalCount = pq->size;
    for (int i = 0; i < pq->size; i++) allHomes[i] = pq->heap[i];
    for (int i = 0; i < *totalCount - 1; i++) {
        for (int j = 0; j < *totalCount - i - 1; j++) {
            if (allHomes[j].id > allHomes[j + 1].id) {
                Home tmp = allHomes[j];
                allHomes[j] = allHomes[j + 1];
                allHomes[j + 1] = tmp;
            }
        }
    }
}

void generateRandomNeighborhood(PriorityQueue *pq, int n, int *nextId) {
    initPQ(pq);
    *nextId = 1;
    Home tempPlaced[MAX_HOMES];
    int placed = 0;

    for (int i = 0; i < n; i++) {
        int rx, ry, attempts = 0;
        do {
            rx = (rand() % (LOGICAL_COLS - 12)) + 6;
            ry = (rand() % (LOGICAL_ROWS - 6)) + 3;
            attempts++;
        } while (!isPositionValid(rx, ry, tempPlaced, placed) && attempts < 600);

        Home h;
        h.id = (*nextId)++;
        h.x = rx;
        h.y = ry;
        h.distance = calculateDistance(MAIN_X, MAIN_Y, rx, ry);
        h.served = 0;
        h.serviceIcon = ' ';

        tempPlaced[placed++] = h;
        insertPQ(pq, h);
    }
}

void playGame(PriorityQueue originalPQ) {
    if (originalPQ.size == 0) {
        printf("\n[ERROR] No residents on the map! Add residents first.\n");
        return;
    }

    int serviceChoice = 1;
    char serviceIcon = 'E';
    const char *serviceName = "Electricity";

    clearScreen();
    printf("\n\033[1;36m================ CHOOSE SERVICE TO PROVIDE ================\033[0m\n");
    printf("  1. \033[1;33mElectricity [E]\033[0m\n");
    printf("  2. \033[1;31mFood        [F]\033[0m\n");
    printf("  3. \033[1;36mWater       [W]\033[0m\n");
    printf("Enter choice (1-3): ");
    if (scanf("%d", &serviceChoice) != 1) {
        flushInputBuffer();
        serviceChoice = 1;
    }

    if (serviceChoice == 2) {
        serviceIcon = 'F';
        serviceName = "Food";
    } else if (serviceChoice == 3) {
        serviceIcon = 'W';
        serviceName = "Water";
    } else {
        serviceChoice = 1;
    }

    PriorityQueue gamePQ = originalPQ;
    Home mapHomes[MAX_HOMES];
    int totalHomes = 0;
    syncAllHomesFromPQ(&gamePQ, mapHomes, &totalHomes);

    int showDistances = 0;
    int servedCount = 0;
    int expectedOrder[MAX_HOMES];
    double expectedDist[MAX_HOMES];

    PriorityQueue copyForAnswer = originalPQ;
    for (int i = 0; i < totalHomes; i++) {
        Home best = extractMin(&copyForAnswer);
        expectedOrder[i] = best.id;
        expectedDist[i] = best.distance;
    }

    char statusMsg[120] = "Pick the NEAREST unserved home to MY HOME! (Enter 0 to show distances)";

    while (gamePQ.size > 0) {
        clearScreen();
        renderStaticBoard(mapHomes, totalHomes, serviceChoice, showDistances, statusMsg);

        printf("  Your move -> Enter Home ID (1-%d) or 0 for Distance Hint: ", totalHomes);
        int chosenId = -1;
        if (scanf("%d", &chosenId) != 1) {
            flushInputBuffer();
            snprintf(statusMsg, sizeof(statusMsg), "\033[1;31mPlease enter a valid number!\033[0m");
            continue;
        }

        if (chosenId == 0) {
            showDistances = !showDistances;
            snprintf(statusMsg, sizeof(statusMsg), "Distance hints are now %s.", showDistances ? "VISIBLE" : "HIDDEN");
            continue;
        }

        int mapIdx = -1;
        for (int i = 0; i < totalHomes; i++) {
            if (mapHomes[i].id == chosenId) {
                mapIdx = i;
                break;
            }
        }

        if (mapIdx == -1 || mapHomes[mapIdx].served) {
            snprintf(statusMsg, sizeof(statusMsg), "\033[1;31mHome #%d is invalid or already served. Try another!\033[0m", chosenId);
            continue;
        }

        Home nearestHome = peekMin(&gamePQ);

        // Wrong order -> Game Over
        if (fabs(mapHomes[mapIdx].distance - nearestHome.distance) > 0.0001) {
            clearScreen();
            renderStaticBoard(mapHomes, totalHomes, serviceChoice, 1,
                              "\033[1;31mOUT OF THE GAME! You skipped a closer home.\033[0m");
            printf("\n  \033[1;31mOUT OF THE GAME!\033[0m You picked Home #%d (%.2f), but Home #%d (%.2f) was closer!\n",
                   chosenId, mapHomes[mapIdx].distance, nearestHome.id, nearestHome.distance);
            printf("  \033[1mCorrect Nearest-First Order:\033[0m ");
            for (int i = 0; i < totalHomes; i++) {
                printf("Home #%d (%.2f)%s", expectedOrder[i], expectedDist[i], (i < totalHomes - 1) ? " -> " : "\n");
            }
            printf("  Press Enter to return to Menu...");
            flushInputBuffer();
            getchar();
            clearScreen();
            return;
        }

        // Valid nearest home -> Extract-Min from Priority Queue
        Home servedHome = extractMin(&gamePQ);
        if (servedHome.id != chosenId) {
            deleteHomeById(&gamePQ, chosenId);
            insertPQ(&gamePQ, servedHome);
        }

        mapHomes[mapIdx].served = 1;
        mapHomes[mapIdx].serviceIcon = serviceIcon;
        servedCount++;
        snprintf(statusMsg, sizeof(statusMsg), "\033[1;32mCorrect! Home #%d served with %s (%d/%d).\033[0m",
                 chosenId, serviceName, servedCount, totalHomes);
    }

    // Win Screen
    clearScreen();
    renderStaticBoard(mapHomes, totalHomes, serviceChoice, 1,
                      "\033[1;32mYOU WIN! Every home served in nearest-first order!\033[0m");
    printf("\n  \033[1;32mYOU WIN!\033[0m Verified Min-Heap Order: ");
    for (int i = 0; i < totalHomes; i++) {
        printf("Home #%d (%.2f)%s", expectedOrder[i], expectedDist[i], (i < totalHomes - 1) ? " -> " : "\n");
    }
    printf("  Press Enter to return to Menu...");
    flushInputBuffer();
    getchar();
    clearScreen();
}

int main() {
    srand((unsigned int)time(NULL));
    setupConsole();

    PriorityQueue pq;
    initPQ(&pq);
    int nextId = 1;

    clearScreen();
    printf("\033[1;36m===========================================================\n");
    printf("       D MAP (SERVE THE NEIGHBOURHOOD) - DSA PROJECT       \n");
    printf("===========================================================\033[0m\n");
    int initialCount = 5;
    printf("How many residents do you want to add? (1 - 7): ");
    if (scanf("%d", &initialCount) != 1 || initialCount < 1 || initialCount > 7) {
        flushInputBuffer();
        initialCount = 5;
    }
    generateRandomNeighborhood(&pq, initialCount, &nextId);
    printf("\033[1;32m[SUCCESS] Generated %d resident homes and stored in Min-Heap!\033[0m\n", initialCount);

    int choice;
    while (1) {
        printf("\n\033[1m================ NEIGHBOURHOOD & HEAP MENU ================\033[0m\n");
        printf("1. Start / Play D-Map Game\n");
        printf("2. [CREATE] Generate New Random Residents (1-7)\n");
        printf("3. [CREATE] Add a Custom Resident Home (x, y)\n");
        printf("4. [READ]   Inspect Min-Heap Priority Queue & Distances\n");
        printf("5. [UPDATE] Move a Resident Home (Re-Heapify)\n");
        printf("6. [DELETE] Remove a Resident Home from Map\n");
        printf("7. Exit\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) {
            flushInputBuffer();
            printf("\033[1;31mInvalid input. Enter a number from 1 to 7.\033[0m\n");
            continue;
        }

        if (choice == 1) {
            playGame(pq);
        } else if (choice == 2) {
            int n;
            printf("How many residents do you want to add? (1 - 7): ");
            if (scanf("%d", &n) == 1 && n >= 1 && n <= 7) {
                generateRandomNeighborhood(&pq, n, &nextId);
                printf("\033[1;32m[SUCCESS] %d homes created and heapified.\033[0m\n", n);
            } else {
                flushInputBuffer();
                printf("\033[1;31m[ERROR] Choose between 1 and 7 homes.\033[0m\n");
            }
        } else if (choice == 3) {
            int x, y;
            printf("Enter X coordinate (5 to %d) and Y coordinate (3 to %d): ", LOGICAL_COLS - 7, LOGICAL_ROWS - 4);
            if (scanf("%d %d", &x, &y) != 2) {
                flushInputBuffer();
                printf("\033[1;31m[ERROR] Invalid coordinates.\033[0m\n");
                continue;
            }
            Home existing[MAX_HOMES];
            int count = 0;
            syncAllHomesFromPQ(&pq, existing, &count);

            if (!isPositionValid(x, y, existing, count)) {
                printf("\033[1;31m[ERROR] Position (%d, %d) overlaps a road, pond, main home, or existing house.\033[0m\n", x, y);
            } else {
                Home h;
                h.id = nextId++;
                h.x = x;
                h.y = y;
                h.distance = calculateDistance(MAIN_X, MAIN_Y, x, y);
                h.served = 0;
                h.serviceIcon = ' ';
                if (insertPQ(&pq, h)) {
                    printf("\033[1;32m[SUCCESS] Home #%d added at (%d, %d) with distance %.2f.\033[0m\n", h.id, x, y, h.distance);
                }
            }
        } else if (choice == 4) {
            displayHeapTable(&pq);
        } else if (choice == 5) {
            int id, nx, ny;
            displayHeapTable(&pq);
            printf("Enter Home ID to relocate: ");
            if (scanf("%d", &id) != 1) {
                flushInputBuffer();
                printf("\033[1;31m[ERROR] Invalid ID.\033[0m\n");
                continue;
            }
            printf("Enter new X (5-%d) and Y (3-%d): ", LOGICAL_COLS - 7, LOGICAL_ROWS - 4);
            if (scanf("%d %d", &nx, &ny) != 2) {
                flushInputBuffer();
                printf("\033[1;31m[ERROR] Invalid coordinates.\033[0m\n");
                continue;
            }

            if (updateHomeLocation(&pq, id, nx, ny, MAIN_X, MAIN_Y)) {
                printf("\033[1;32m[SUCCESS] Home #%d moved to (%d, %d) and Min-Heap re-balanced!\033[0m\n", id, nx, ny);
            } else {
                printf("\033[1;31m[ERROR] Home ID #%d not found.\033[0m\n", id);
            }
        } else if (choice == 6) {
            int id;
            displayHeapTable(&pq);
            printf("Enter Home ID to delete: ");
            if (scanf("%d", &id) != 1) {
                flushInputBuffer();
                printf("\033[1;31m[ERROR] Invalid ID.\033[0m\n");
                continue;
            }
            if (deleteHomeById(&pq, id)) {
                printf("\033[1;32m[SUCCESS] Home #%d deleted and Min-Heap restored!\033[0m\n", id);
            } else {
                printf("\033[1;31m[ERROR] Home ID #%d not found.\033[0m\n", id);
            }
        } else if (choice == 7) {
            printf("Exiting D Map. Goodbye!\n");
            break;
        } else {
            printf("\033[1;31mInvalid option. Try again.\033[0m\n");
        }
    }

    return 0;
}
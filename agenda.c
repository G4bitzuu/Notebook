#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sqlite3.h"
#include "raylib.h"

typedef struct TASK {
    int id;
    char description[100];
    int day_week;
    int is_completed;
    double duration;
} Task;

void DrawHistoryAndGraph(sqlite3 *db) {
    sqlite3_stmt *stmt;
    char *sql = "SELECT DESCRIPTION, DURATION FROM TASKS ORDER BY ID DESC LIMIT 10;";
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) return;

    int i = 0;
    DrawText("ISTORIC RECENT:", 700, 100, 22, DARKBLUE);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char *desc = sqlite3_column_text(stmt, 0);
        double dur = sqlite3_column_double(stmt, 1);

        DrawText(TextFormat("%d. %s", i + 1, desc), 700, 140 + (i * 35), 18, DARKGRAY);
        DrawText(TextFormat("%.0fs", dur), 1050, 140 + (i * 35), 18, MAROON);

        if (i < 7) { 
            int barHeight = (int)dur * 4;
            DrawRectangle(100 + (i * 85), 650 - barHeight, 55, barHeight, BLUE);
            DrawRectangleLines(100 + (i * 85), 650 - barHeight, 55, barHeight, DARKBLUE);
            DrawText(TextFormat("%.0fs", dur), 110 + (i * 85), 660, 15, BLACK);
        }
        i++;
    }
    sqlite3_finalize(stmt);
}

int main(void) {
    sqlite3 *db;
    int rc = sqlite3_open("agenda_complexa.db", &db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Can't be open BD: %s\n", sqlite3_errmsg(db));
        return 1;
    }

    char *sql_table = "CREATE TABLE IF NOT EXISTS TASKS ("
                      "ID INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "DESCRIPTION TEXT,"
                      "DAY_WEEK INTEGER,"
                      "IS_COMPLETED INTEGER,"
                      "DURATION REAL);";
    sqlite3_exec(db, sql_table, NULL, NULL, NULL);

    const int screenWidth = 1200;
    const int screenHeight = 800;
    InitWindow(screenWidth, screenHeight, "My Complex Agenda - Ultimate Version");
    SetTargetFPS(60);

    char taskInput[100] = "\0";
    int letterCount = 0;
    time_t startTime = 0;
    bool isTracking = false;
    char statusMessage[100] = "Ready to start!";

    while (!WindowShouldClose()) {
        if (!isTracking) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && (letterCount < 99)) {
                    taskInput[letterCount] = (char)key;
                    taskInput[letterCount + 1] = '\0';
                    letterCount++;
                }
                key = GetCharPressed();
            }

            if (IsKeyPressed(KEY_BACKSPACE) && letterCount > 0) {
                letterCount--;
                taskInput[letterCount] = '\0';
            }
        }

        if (IsKeyPressed(KEY_S) && !isTracking && letterCount > 0) {
            startTime = time(NULL);
            isTracking = true;
            strcpy(statusMessage, "Task in progress...");
        }

        if (IsKeyPressed(KEY_F) && isTracking) {
            double finalDuration = difftime(time(NULL), startTime);
            isTracking = false;

            char query[256];
            sprintf(query, "INSERT INTO TASKS (DESCRIPTION, DAY_WEEK, IS_COMPLETED, DURATION) "
                           "VALUES ('%s', 1, 1, %f);", taskInput, finalDuration);
            sqlite3_exec(db, query, NULL, NULL, NULL);
            
            taskInput[0] = '\0';
            letterCount = 0;
            strcpy(statusMessage, "Task saved successfully!");
        }

        if (IsKeyPressed(KEY_C)) {
            sqlite3_exec(db, "DELETE FROM TASKS;", NULL, NULL, NULL);
            strcpy(statusMessage, "Database cleared!");
        }
        
        if (IsKeyPressed(KEY_D)) {
            sqlite3_exec(db, "DELETE FROM TASKS WHERE ID = (SELECT MAX(ID) FROM TASKS);", NULL, NULL, NULL);
            strcpy(statusMessage, "Last task deleted!");
        }

        BeginDrawing();
            ClearBackground(RAYWHITE);

            DrawRectangle(0, 0, screenWidth, 70, DARKBLUE);
            DrawText("MY COMPLEX AGENDA", 20, 20, 30, WHITE);
            DrawText(TextFormat("STATUS: %s", statusMessage), 800, 25, 20, LIGHTGRAY);

            DrawText("WRITE TASK NAME:", 50, 100, 20, DARKGRAY);
            DrawRectangle(50, 130, 500, 45, LIGHTGRAY);
            DrawRectangleLines(50, 130, 500, 45, GRAY);
            DrawText(taskInput, 65, 142, 22, BLACK);
            
            if (!isTracking && letterCount == 0) {
                DrawText("Type here...", 65, 142, 22, GRAY);
            }

            if (isTracking) {
                int elapsed = (int)difftime(time(NULL), startTime);
                
                DrawRectangle(50, 200, 500, 120, Fade(GOLD, 0.3f));
                DrawRectangleLines(50, 200, 500, 120, ORANGE);
                
                DrawText("ACTIVE:", 70, 220, 20, DARKGRAY);
                DrawText(taskInput, 70, 250, 25, MAROON);
                DrawText(TextFormat("%02d:%02d", elapsed / 60, elapsed % 60), 400, 250, 35, BLACK);
            }

            DrawHistoryAndGraph(db);
            
            DrawRectangle(0, 730, screenWidth, 70, GRAY);
            DrawText("[S] Start Task | [F] Finish & Save | [C] Clear All | [D] Delete Last", 150, 755, 20, WHITE);
            
        EndDrawing();
    }

    sqlite3_close(db);
    CloseWindow();
    return 0;
}
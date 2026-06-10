#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#endif
// ============================================================================
// CONSTANTS & STRUCTURE DEFINITIONS (originally editor.h)
// ============================================================================
#define CANVAS_WIDTH 50
#define CANVAS_HEIGHT 20
#define MAX_OBJECTS 100
typedef enum {
    OBJ_LINE,
    OBJ_RECTANGLE,
    OBJ_CIRCLE,
    OBJ_TRIANGLE
} ObjectType;
typedef struct {
    int x1, y1;
    int x2, y2;
} LineData;
typedef struct {
    int x, y;
    int w, h;
} RectData;
typedef struct {
    int xc, yc;
    int r;
} CircleData;
typedef struct {
    int x1, y1;
    int x2, y2;
    int x3, y3;
} TriangleData;
typedef struct {
    int id;
    ObjectType type;
    union {
        LineData line;
        RectData rect;
        CircleData circle;
        TriangleData triangle;
    } data;
    char label[64];
} GraphicObject;
typedef struct {
    char grid[CANVAS_HEIGHT][CANVAS_WIDTH];
} Canvas;
// ============================================================================
// WINDOWS TERMINAL SETUP (ANSI SUPPORT)
// ============================================================================
#ifdef _WIN32
void enable_ansi() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode)) return;
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}
#else
void enable_ansi() {
    // No-op on Unix environments where ANSI sequence rendering is natively enabled
}
#endif
// ============================================================================
// CORE DRAWING ALGORITHMS (originally editor.c)
// ============================================================================
static void plot_point(Canvas *canvas, int x, int y) {
    if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT) {
        canvas->grid[y][x] = '*';
    }
}
void init_canvas(Canvas *canvas) {
    for (int y = 0; y < CANVAS_HEIGHT; y++) {
        for (int x = 0; x < CANVAS_WIDTH; x++) {
            canvas->grid[y][x] = '_';
        }
    }
}
void draw_line(Canvas *canvas, int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    while (1) {
        plot_point(canvas, x1, y1);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}
void draw_rect(Canvas *canvas, int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    
    // Draw top and bottom sides
    for (int i = x; i < x + w; i++) {
        plot_point(canvas, i, y);
        plot_point(canvas, i, y + h - 1);
    }
    // Draw left and right sides
    for (int j = y; j < y + h; j++) {
        plot_point(canvas, x, j);
        plot_point(canvas, x + w - 1, j);
    }
}
void draw_circle(Canvas *canvas, int xc, int yc, int r) {
    if (r < 0) return;
    if (r == 0) {
        plot_point(canvas, xc, yc);
        return;
    }
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;
    plot_point(canvas, xc + x, yc + y);
    plot_point(canvas, xc - x, yc + y);
    plot_point(canvas, xc + x, yc - y);
    plot_point(canvas, xc - x, yc - y);
    plot_point(canvas, xc + y, yc + x);
    plot_point(canvas, xc - y, yc + x);
    plot_point(canvas, xc + y, yc - x);
    plot_point(canvas, xc - y, yc - x);
    while (y >= x) {
        x++;
        if (d > 0) {
            y--;
            d = d + 4 * (x - y) + 10;
        } else {
            d = d + 4 * x + 6;
        }
        plot_point(canvas, xc + x, yc + y);
        plot_point(canvas, xc - x, yc + y);
        plot_point(canvas, xc + x, yc - y);
        plot_point(canvas, xc - x, yc - y);
        plot_point(canvas, xc + y, yc + x);
        plot_point(canvas, xc - y, yc + x);
        plot_point(canvas, xc + y, yc - x);
        plot_point(canvas, xc - y, yc - x);
    }
}
void draw_triangle(Canvas *canvas, int x1, int y1, int x2, int y2, int x3, int y3) {
    draw_line(canvas, x1, y1, x2, y2);
    draw_line(canvas, x2, y2, x3, y3);
    draw_line(canvas, x3, y3, x1, y1);
}
void render_canvas(Canvas *canvas, GraphicObject *objects, int num_objects) {
    init_canvas(canvas);
    for (int i = 0; i < num_objects; i++) {
        switch (objects[i].type) {
            case OBJ_LINE:
                draw_line(canvas, objects[i].data.line.x1, objects[i].data.line.y1,
                          objects[i].data.line.x2, objects[i].data.line.y2);
                break;
            case OBJ_RECTANGLE:
                draw_rect(canvas, objects[i].data.rect.x, objects[i].data.rect.y,
                          objects[i].data.rect.w, objects[i].data.rect.h);
                break;
            case OBJ_CIRCLE:
                draw_circle(canvas, objects[i].data.circle.xc, objects[i].data.circle.yc,
                            objects[i].data.circle.r);
                break;
            case OBJ_TRIANGLE:
                draw_triangle(canvas, objects[i].data.triangle.x1, objects[i].data.triangle.y1,
                              objects[i].data.triangle.x2, objects[i].data.triangle.y2,
                              objects[i].data.triangle.x3, objects[i].data.triangle.y3);
                break;
        }
    }
}
// ============================================================================
// UI AND FILE OPERATIONS (originally main.c)
// ============================================================================
int read_int(const char *prompt, int min_val, int max_val, int default_val, int *is_default) {
    char buffer[128];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            continue;
        }
        buffer[strcspn(buffer, "\n")] = 0;
        
        if (strlen(buffer) == 0) {
            if (is_default) *is_default = 1;
            return default_val;
        }
        
        char *endptr;
        long val = strtol(buffer, &endptr, 10);
        if (endptr == buffer || *endptr != '\0') {
            printf("\033[1;31mInvalid number. Please enter a valid integer.\033[0m\n");
            continue;
        }
        if (val < min_val || val > max_val) {
            printf("\033[1;31mOut of bounds. Must be between %d and %d.\033[0m\n", min_val, max_val);
            continue;
        }
        if (is_default) *is_default = 0;
        return (int)val;
    }
}
void update_label(GraphicObject *obj) {
    switch (obj->type) {
        case OBJ_LINE:
            snprintf(obj->label, sizeof(obj->label), "Line (%d,%d) -> (%d,%d)",
                     obj->data.line.x1, obj->data.line.y1,
                     obj->data.line.x2, obj->data.line.y2);
            break;
        case OBJ_RECTANGLE:
            snprintf(obj->label, sizeof(obj->label), "Rect at (%d,%d), %dx%d",
                     obj->data.rect.x, obj->data.rect.y,
                     obj->data.rect.w, obj->data.rect.h);
            break;
        case OBJ_CIRCLE:
            snprintf(obj->label, sizeof(obj->label), "Circle at (%d,%d), r=%d",
                     obj->data.circle.xc, obj->data.circle.yc,
                     obj->data.circle.r);
            break;
        case OBJ_TRIANGLE:
            snprintf(obj->label, sizeof(obj->label), "Tri (%d,%d)-(%d,%d)-(%d,%d)",
                     obj->data.triangle.x1, obj->data.triangle.y1,
                     obj->data.triangle.x2, obj->data.triangle.y2,
                     obj->data.triangle.x3, obj->data.triangle.y3);
            break;
    }
}
int save_to_file(const char *filename, GraphicObject *objects, int num_objects) {
    FILE *f = fopen(filename, "w");
    if (!f) return 0;
    
    fprintf(f, "%d\n", num_objects);
    for (int i = 0; i < num_objects; i++) {
        fprintf(f, "%d %s\n", objects[i].type, objects[i].label);
        switch (objects[i].type) {
            case OBJ_LINE:
                fprintf(f, "%d %d %d %d\n", objects[i].data.line.x1, objects[i].data.line.y1,
                                            objects[i].data.line.x2, objects[i].data.line.y2);
                break;
            case OBJ_RECTANGLE:
                fprintf(f, "%d %d %d %d\n", objects[i].data.rect.x, objects[i].data.rect.y,
                                            objects[i].data.rect.w, objects[i].data.rect.h);
                break;
            case OBJ_CIRCLE:
                fprintf(f, "%d %d %d\n", objects[i].data.circle.xc, objects[i].data.circle.yc,
                                         objects[i].data.circle.r);
                break;
            case OBJ_TRIANGLE:
                fprintf(f, "%d %d %d %d %d %d\n", objects[i].data.triangle.x1, objects[i].data.triangle.y1,
                                               objects[i].data.triangle.x2, objects[i].data.triangle.y2,
                                               objects[i].data.triangle.x3, objects[i].data.triangle.y3);
                break;
        }
    }
    fclose(f);
    return 1;
}
int load_from_file(const char *filename, GraphicObject *objects, int *num_objects) {
    FILE *f = fopen(filename, "r");
    if (!f) return 0;
    
    int count = 0;
    if (fscanf(f, "%d\n", &count) != 1) {
        fclose(f);
        return 0;
    }
    
    if (count < 0 || count > MAX_OBJECTS) {
        fclose(f);
        return 0;
    }
    
    for (int i = 0; i < count; i++) {
        int type;
        char label[64];
        if (fscanf(f, "%d ", &type) != 1) {
            fclose(f);
            return 0;
        }
        
        if (fgets(label, sizeof(label), f) == NULL) {
            fclose(f);
            return 0;
        }
        label[strcspn(label, "\n")] = 0;
        
        objects[i].id = i;
        objects[i].type = (ObjectType)type;
        strcpy(objects[i].label, label);
        
        switch (objects[i].type) {
            case OBJ_LINE:
                if (fscanf(f, "%d %d %d %d\n", &objects[i].data.line.x1, &objects[i].data.line.y1,
                                               &objects[i].data.line.x2, &objects[i].data.line.y2) != 4) {
                    fclose(f);
                    return 0;
                }
                break;
            case OBJ_RECTANGLE:
                if (fscanf(f, "%d %d %d %d\n", &objects[i].data.rect.x, &objects[i].data.rect.y,
                                               &objects[i].data.rect.w, &objects[i].data.rect.h) != 4) {
                    fclose(f);
                    return 0;
                }
                break;
            case OBJ_CIRCLE:
                if (fscanf(f, "%d %d %d\n", &objects[i].data.circle.xc, &objects[i].data.circle.yc,
                                            &objects[i].data.circle.r) != 3) {
                    fclose(f);
                    return 0;
                }
                break;
            case OBJ_TRIANGLE:
                if (fscanf(f, "%d %d %d %d %d %d\n", &objects[i].data.triangle.x1, &objects[i].data.triangle.y1,
                                                     &objects[i].data.triangle.x2, &objects[i].data.triangle.y2,
                                                     &objects[i].data.triangle.x3, &objects[i].data.triangle.y3) != 6) {
                    fclose(f);
                    return 0;
                }
                break;
        }
    }
    
    *num_objects = count;
    fclose(f);
    return 1;
}
void draw_interface(Canvas *canvas, GraphicObject *objects, int num_objects, const char *status, int status_type) {
    // Clear screen using standard escape codes
    printf("\033[H\033[J");
    printf("\033[1;36m========================================================================================\033[0m\n");
    printf("\033[1;33m                                  2D GRAPHICS EDITOR                                    \033[0m\n");
    printf("\033[1;36m========================================================================================\033[0m\n");
    printf("     \033[1;34m┌──────────────────────────────────────────────────┐\033[0m   \033[1;35mActive Objects List:\033[0m\n");
    for (int y = 0; y < CANVAS_HEIGHT; y++) {
        printf("  \033[1;36m%02d\033[0m \033[1;34m│\033[0m", y);
        for (int x = 0; x < CANVAS_WIDTH; x++) {
            char c = canvas->grid[y][x];
            if (c == '*') {
                printf("\033[1;32m*\033[0m"); // Bright green graphics points
            } else {
                printf("\033[90m_\033[0m"); // Gray underscores for background
            }
        }
        printf("\033[1;34m│\033[0m   ");
        if (y < num_objects) {
            printf("\033[1;33m[%d]\033[0m %s", y, objects[y].label);
        } else if (y == 0 && num_objects == 0) {
            printf("\033[90m(No objects added yet. Press 'a' to add one!)\033[0m");
        } else if (y == MAX_OBJECTS - 1) {
            printf("\033[1;31m(Reached maximum object capacity!)\033[0m");
        }
        printf("\n");
    }
    printf("     \033[1;34m└──────────────────────────────────────────────────┘\033[0m\n");
    printf("      ");
    for (int x = 0; x < CANVAS_WIDTH; x += 5) {
        printf("\033[1;36m%-5d\033[0m", x);
    }
    printf("\n");
    printf("\033[1;36m========================================================================================\033[0m\n");
    printf("\033[1;33m MENU:\033[0m  \033[1m[a]\033[0m Add Object    \033[1m[d]\033[0m Delete Object    \033[1m[m]\033[0m Modify Object    \033[1m[c]\033[0m Clear Canvas\n");
    printf("        \033[1m[s]\033[0m Save File    \033[1m[l]\033[0m Load File      \033[1m[q]\033[0m Quit\n");
    printf("\033[1;36m========================================================================================\033[0m\n");
    if (status && strlen(status) > 0) {
        if (status_type == 1) {
            printf("\033[1;32mStatus: %s\033[0m\n", status);
        } else if (status_type == 2) {
            printf("\033[1;31mStatus: %s\033[0m\n", status);
        } else {
            printf("Status: %s\n", status);
        }
    } else {
        printf("Status: Ready\n");
    }
    printf("Enter command: ");
    fflush(stdout);
}
// ============================================================================
// MAIN APPLICATION RUNTIME
// ============================================================================
int main() {
    enable_ansi();
    Canvas canvas;
    GraphicObject objects[MAX_OBJECTS];
    int num_objects = 0;
    render_canvas(&canvas, objects, num_objects);
    char status[128] = "Welcome to the 2D Graphics Editor!";
    int status_type = 1;
    char cmd_buf[128];
    while (1) {
        draw_interface(&canvas, objects, num_objects, status, status_type);
        if (fgets(cmd_buf, sizeof(cmd_buf), stdin) == NULL) {
            break;
        }
        cmd_buf[strcspn(cmd_buf, "\n")] = 0;
        if (strlen(cmd_buf) == 0) {
            continue;
        }
        char choice = cmd_buf[0];
        if (choice == 'q' || choice == 'Q') {
            printf("\n\033[1;33mExiting Graphics Editor. Goodbye!\033[0m\n");
            break;
        }
        if (choice == 'a' || choice == 'A') {
            if (num_objects >= MAX_OBJECTS) {
                strcpy(status, "Error: Maximum object limit reached!");
                status_type = 2;
                continue;
            }
            printf("\nSelect Shape Type:\n");
            printf("  \033[1;36m1\033[0m. Line\n");
            printf("  \033[1;36m2\033[0m. Rectangle\n");
            printf("  \033[1;36m3\033[0m. Circle\n");
            printf("  \033[1;36m4\033[0m. Triangle\n");
            int shape_choice = read_int("Choice (1-4): ", 1, 4, 1, NULL);
            GraphicObject new_obj;
            new_obj.id = num_objects;
            if (shape_choice == 1) {
                new_obj.type = OBJ_LINE;
                new_obj.data.line.x1 = read_int("Start X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.line.y1 = read_int("Start Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
                new_obj.data.line.x2 = read_int("End X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.line.y2 = read_int("End Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
            } else if (shape_choice == 2) {
                new_obj.type = OBJ_RECTANGLE;
                new_obj.data.rect.x = read_int("Top-Left X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.rect.y = read_int("Top-Left Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
                new_obj.data.rect.w = read_int("Width (1-50): ", 1, CANVAS_WIDTH, 1, NULL);
                new_obj.data.rect.h = read_int("Height (1-20): ", 1, CANVAS_HEIGHT, 1, NULL);
            } else if (shape_choice == 3) {
                new_obj.type = OBJ_CIRCLE;
                new_obj.data.circle.xc = read_int("Center X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.circle.yc = read_int("Center Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
                new_obj.data.circle.r = read_int("Radius (1-25): ", 1, 25, 1, NULL);
            } else if (shape_choice == 4) {
                new_obj.type = OBJ_TRIANGLE;
                new_obj.data.triangle.x1 = read_int("Vertex 1 X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.triangle.y1 = read_int("Vertex 1 Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
                new_obj.data.triangle.x2 = read_int("Vertex 2 X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.triangle.y2 = read_int("Vertex 2 Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
                new_obj.data.triangle.x3 = read_int("Vertex 3 X (0-49): ", 0, CANVAS_WIDTH - 1, 0, NULL);
                new_obj.data.triangle.y3 = read_int("Vertex 3 Y (0-19): ", 0, CANVAS_HEIGHT - 1, 0, NULL);
            }
            update_label(&new_obj);
            objects[num_objects] = new_obj;
            num_objects++;
            render_canvas(&canvas, objects, num_objects);
            snprintf(status, sizeof(status), "Added: %s", new_obj.label);
            status_type = 1;
        }
        else if (choice == 'd' || choice == 'D') {
            if (num_objects == 0) {
                strcpy(status, "Error: No objects to delete.");
                status_type = 2;
                continue;
            }
            int idx = read_int("Enter index of object to delete: ", 0, num_objects - 1, 0, NULL);
            char deleted_label[64];
            strcpy(deleted_label, objects[idx].label);
            for (int i = idx; i < num_objects - 1; i++) {
                objects[i] = objects[i + 1];
                objects[i].id = i;
            }
            num_objects--;
            render_canvas(&canvas, objects, num_objects);
            snprintf(status, sizeof(status), "Deleted: %s", deleted_label);
            status_type = 1;
        }
        else if (choice == 'm' || choice == 'M') {
            if (num_objects == 0) {
                strcpy(status, "Error: No objects to modify.");
                status_type = 2;
                continue;
            }
            int idx = read_int("Enter index of object to modify: ", 0, num_objects - 1, 0, NULL);
            GraphicObject *obj = &objects[idx];
            printf("\nModifying: %s (Press Enter to keep current values)\n", obj->label);
            int dummy_def;
            if (obj->type == OBJ_LINE) {
                obj->data.line.x1 = read_int("New Start X: ", 0, CANVAS_WIDTH - 1, obj->data.line.x1, &dummy_def);
                obj->data.line.y1 = read_int("New Start Y: ", 0, CANVAS_HEIGHT - 1, obj->data.line.y1, &dummy_def);
                obj->data.line.x2 = read_int("New End X: ", 0, CANVAS_WIDTH - 1, obj->data.line.x2, &dummy_def);
                obj->data.line.y2 = read_int("New End Y: ", 0, CANVAS_HEIGHT - 1, obj->data.line.y2, &dummy_def);
            } else if (obj->type == OBJ_RECTANGLE) {
                obj->data.rect.x = read_int("New Top-Left X: ", 0, CANVAS_WIDTH - 1, obj->data.rect.x, &dummy_def);
                obj->data.rect.y = read_int("New Top-Left Y: ", 0, CANVAS_HEIGHT - 1, obj->data.rect.y, &dummy_def);
                obj->data.rect.w = read_int("New Width: ", 1, CANVAS_WIDTH, obj->data.rect.w, &dummy_def);
                obj->data.rect.h = read_int("New Height: ", 1, CANVAS_HEIGHT, obj->data.rect.h, &dummy_def);
            } else if (obj->type == OBJ_CIRCLE) {
                obj->data.circle.xc = read_int("New Center X: ", 0, CANVAS_WIDTH - 1, obj->data.circle.xc, &dummy_def);
                obj->data.circle.yc = read_int("New Center Y: ", 0, CANVAS_HEIGHT - 1, obj->data.circle.yc, &dummy_def);
                obj->data.circle.r = read_int("New Radius: ", 1, 25, obj->data.circle.r, &dummy_def);
            } else if (obj->type == OBJ_TRIANGLE) {
                obj->data.triangle.x1 = read_int("New Vertex 1 X: ", 0, CANVAS_WIDTH - 1, obj->data.triangle.x1, &dummy_def);
                obj->data.triangle.y1 = read_int("New Vertex 1 Y: ", 0, CANVAS_HEIGHT - 1, obj->data.triangle.y1, &dummy_def);
                obj->data.triangle.x2 = read_int("New Vertex 2 X: ", 0, CANVAS_WIDTH - 1, obj->data.triangle.x2, &dummy_def);
                obj->data.triangle.y2 = read_int("New Vertex 2 Y: ", 0, CANVAS_HEIGHT - 1, obj->data.triangle.y2, &dummy_def);
                obj->data.triangle.x3 = read_int("New Vertex 3 X: ", 0, CANVAS_WIDTH - 1, obj->data.triangle.x3, &dummy_def);
                obj->data.triangle.y3 = read_int("New Vertex 3 Y: ", 0, CANVAS_HEIGHT - 1, obj->data.triangle.y3, &dummy_def);
            }
            update_label(obj);
            render_canvas(&canvas, objects, num_objects);
            snprintf(status, sizeof(status), "Modified: %s", obj->label);
            status_type = 1;
        }
        else if (choice == 'c' || choice == 'C') {
            num_objects = 0;
            render_canvas(&canvas, objects, num_objects);
            strcpy(status, "Canvas cleared.");
            status_type = 1;
        }
        else if (choice == 's' || choice == 'S') {
            char filename[128];
            printf("Enter filename to save (e.g. drawing.txt): ");
            fflush(stdout);
            if (fgets(filename, sizeof(filename), stdin) != NULL) {
                filename[strcspn(filename, "\n")] = 0;
                if (strlen(filename) > 0) {
                    if (save_to_file(filename, objects, num_objects)) {
                        snprintf(status, sizeof(status), "Successfully saved to '%s'", filename);
                        status_type = 1;
                    } else {
                        snprintf(status, sizeof(status), "Error: Could not save to '%s'", filename);
                        status_type = 2;
                    }
                } else {
                    strcpy(status, "Error: Filename cannot be empty.");
                    status_type = 2;
                }
            }
        }
        else if (choice == 'l' || choice == 'L') {
            char filename[128];
            printf("Enter filename to load (e.g. drawing.txt): ");
            fflush(stdout);
            if (fgets(filename, sizeof(filename), stdin) != NULL) {
                filename[strcspn(filename, "\n")] = 0;
                if (strlen(filename) > 0) {
                    if (load_from_file(filename, objects, &num_objects)) {
                        render_canvas(&canvas, objects, num_objects);
                        snprintf(status, sizeof(status), "Successfully loaded '%s'", filename);
                        status_type = 1;
                    } else {
                        snprintf(status, sizeof(status), "Error: Could not load from '%s'", filename);
                        status_type = 2;
                    }
                } else {
                    strcpy(status, "Error: Filename cannot be empty.");
                    status_type = 2;
                }
            }
        }
        else {
            snprintf(status, sizeof(status), "Unknown command '%c'. Choose an option from the menu.", choice);
            status_type = 2;
        }
    }
    return 0;
}

#include <ncurses.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#define MAX_MOTHS 64

typedef struct{
    int move_key;
    int flip_key;
    bool quit;
    bool pause;
}GameInput;

typedef struct{
    int x;
    int y;
    bool collected;
}Moth;

typedef struct{
    int start_x;
    int start_y;
    int exit_x;
    int exit_y;
    int map_rows;
    int map_cols;
    int moth_count;
    Moth moth[MAX_MOTHS];
    char map[64][192];
}Levels;

typedef enum{
    PAUSE_CONTINUE,
    PAUSE_RESTART,
    PAUSE_BACK_TO_MENU,
    PAUSE_EXIT
} PauseAction;

enum{
    PAIR_LOGO = 1,
    PAIR_BAR = 2,
    PAIR_BAT = 3,
    PAIR_MOTH = 4,
    PAIR_WALL = 5,
    PAIR_HAZARD = 6,
    PAIR_TEXT = 7
};

void setup_controls(){
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    timeout(0);
}

void draw_logo(char *logo, int row, int logo_x){
    if (row < 0) {
        row = 0;
    }
    int col = logo_x;

    for(int i = 0; logo[i] != '\0'; i++){
        if(logo[i] == '\n'){
            row++;
            col = logo_x;
        } else {
            mvaddch(row, col, logo[i] | COLOR_PAIR(PAIR_LOGO));
            col++;
        }
    }
}

void draw_small_logo(int row){
    char *logo =
        " ___  ___ _____ ___ _    ___ ___\n"
        "| _ )| __|_   _| __| |  |_ _| _ \\\n"
        "| _ \\| _|  | | | _|| |__ | ||  _/\n"
        "|___/|___| |_| |_| |____|___|_|";
    draw_logo(logo, row, (COLS - 33) / 2);
}

void about_screen(){
    char *description = "Help the bat escape the cave and collect moths.";
    
    int row = LINES / 2 - 4;
    int width = strlen(description);
    
    int col = (COLS - width) / 2;
    if (col < 0) {
        col = 0;
    }

    erase();
    draw_small_logo(row - 5);
    mvaddstr(row, (COLS - 10) / 2, "ABOUT GAME");
    mvaddstr(row + 2, col, description);
    
    attron(COLOR_PAIR(PAIR_TEXT));
    mvaddstr(row + 3, col, "A/D / Left/Right:");
    attroff(COLOR_PAIR(PAIR_TEXT));
    addstr(" Move");

    attron(COLOR_PAIR(PAIR_TEXT));
    mvaddstr(row + 4, col, "Space:");
    attroff(COLOR_PAIR(PAIR_TEXT));
    addstr(" Flip gravity at a surface");

    attron(COLOR_PAIR(PAIR_TEXT));
    mvaddstr(row + 5, col, "ESC / P:");
    attroff(COLOR_PAIR(PAIR_TEXT));
    addstr(" Pause");

    attron(COLOR_PAIR(PAIR_TEXT));
    mvaddstr(row + 6, col, "Q:");
    attroff(COLOR_PAIR(PAIR_TEXT));
    addstr(" Quit during play");

    mvaddstr(LINES - 1, 0, "Version Beta: 1.8.5");

    refresh();

    int key = getch();
    while (key != 27 && key != ERR) {
        key = getch();
    }
}

void draw_big_logo(int row){
    char *logo =
        "      _____          ____   _________________       _____   ____         ____      _____\n"
        " ___|\\     \\    ____|\\   \\ /                 \\ ____|\\    \\ |    |       |    | ___|\\    \\\n"
        "|    |\\     \\  /    /\\    \\\\______     ______/|    | \\    \\|    |       |    ||    |\\    \\\n"
        "|    | |     ||    |  |    |  \\( /    /  )/   |    |______/|    |       |    ||    | |    |\n"
        "|    | /_ _ / |    |__|    |   ' |   |   '    |    |----'\\ |    |  ____ |    ||    |/____/|\n"
        "|    |\\    \\  |    .--.    |     |   |        |    |_____/ |    | |    ||    ||    ||    ||\n"
        "|    | |    | |    |  |    |    /   //        |    |       |    | |    ||    ||    ||____|/\n"
        "|____|/____/| |____|  |____|   /___//         |____|       |____|/____/||____||____|\n"
        "|    /     || |    |  |    |  |`   |          |    |       |    |     |||    ||    |\n"
        "|____|_____|/ |____|  |____|  |____|          |____|       |____|_____|/|____||____|\n"
        "  \\(    )/      \\(      )/      \\(              )/           \\(    )/     \\(    \\(\n"
        "   '    '        '      '        '              '             '    '       '     '\n";
    draw_logo(logo, row, (COLS - 91) / 2);
}

void load_start_screen(){
    int logo_y = (LINES - 15) / 2;

    erase();
    draw_big_logo(logo_y - 4);

    int bar_width = 40;
    int bar_x = (COLS - bar_width - 2) / 2 - 1;
    int bar_y = logo_y + 13;
    int percent_x = (COLS - 4) / 2 - 1;

    mvaddch(bar_y, bar_x, '[');
    mvaddch(bar_y, bar_x + bar_width + 1, ']');

    for(int percent = 0; percent <= 100; percent++){
        for(int i = 0; i < bar_width; i++){
            if (i < bar_width * percent / 100) {
                mvaddch(bar_y, bar_x + 1 + i, '#' | COLOR_PAIR(PAIR_BAR));
            } else {
                mvaddch(bar_y, bar_x + 1 + i, ' ');
            }
        }

        mvprintw(bar_y + 1, percent_x, "%3d%%", percent);
        refresh();

        if(percent < 100){
            napms(40);
        }
    }

    for (int frame = 0; frame < 6; frame++) {
        if (frame % 2 == 0) {
            mvaddstr(bar_y + 1, percent_x, "100%");
        } else {
            mvaddstr(bar_y + 1, percent_x, "    ");
        }
        refresh();
        napms(250);
    }
}

bool main_menu(){
    int selected = 0;
    int key;

    timeout(-1);
    while (1) {
        int logo_y = (LINES - 15) / 2;
        int menu_y = logo_y + 10;
        if (menu_y < 12) {
            menu_y = 12;
        }
        int menu_x = (COLS - 12) / 2 - 3;

        erase();
        draw_big_logo(logo_y - 4);
        mvaddstr(menu_y, menu_x + 2, "START");
        mvaddstr(menu_y + 1, menu_x + 2, "ABOUT GAME");
        mvaddstr(menu_y + 2, menu_x + 2, "EXIT");
        mvaddch(menu_y + selected, menu_x, '>');
        refresh();

        key = getch();
        if (key == KEY_UP && selected > 0) {
            selected--;
        } else if (key == KEY_DOWN && selected < 2) {
            selected++;
        } else if (key == '\n' || key == KEY_ENTER) {
            if (selected == 1) {
                about_screen();
                continue;
            }
            break;
        } else if (key == ERR) {
            break;
        }
    }

    timeout(0);
    return key != ERR && selected == 0;
}

int read_move_key(int key){
    if(key == 'a' ||
        key == 'A' ||
        key == 'd' ||
        key == 'D' ||
        key == KEY_LEFT ||
        key == KEY_RIGHT){
        
        return key;
    }
    return ERR;
} 

GameInput read_input_key(){
    GameInput input;

    input.move_key = ERR;
    input.flip_key = ERR;
    input.quit = false;
    input.pause = false;

    int key = getch();

    while (key != ERR) {
        int direction = read_move_key(key);

        if(direction != ERR){
            input.move_key = direction;
        }
        if(key == ' '){
            input.flip_key = key;
        }
        if(key == 'q' || key == 'Q'){
            input.quit = true;
        }

        if(key == 27 || key == 'p' || key == 'P'){
            input.pause = true;
        }

        key = getch();
    }

    return input;
}

int move_player_x(int x, int y, int key, Levels *data){
    int next = x;
    if (key == 'a' || key == 'A' || key == KEY_LEFT) {
        next--;
    } else if (key == 'd' || key == 'D' || key == KEY_RIGHT) {
        next++;
    }

    if (next < 1 || next >= data->map_cols - 1 || y < 1 || y >= data->map_rows - 1) {
        return x;
    }

    if (data->map[y][next] == 'X') {
        return x;
    }

    return next;
}

int move_player_y(int x, int y, int gravity, Levels *data){
    int jump = y + gravity;

    if (x < 1 || x >= data->map_cols - 1 || jump < 1 || jump >= data->map_rows - 1) {
        return y;
    }
    if (data->map[jump][x] == 'X') {
        return y;
    }
    return jump;
}

int flip_gravity(int gravity, int key, int x, int y, Levels *data){
    if (key == ' ') {
        if (move_player_y(x, y, gravity, data) == y) {
            gravity = -gravity;
        }
    }
    return gravity;
}

Levels read_level(int number){
    Levels level = {0};
    char *filenames[] = {"level1.txt", "level2.txt", "level3.txt", "level4.txt"};

    if (number < 1 || number > 4) {
        return level;
    }

    FILE *file = fopen(filenames[number - 1], "r");
    if (file == NULL) {
        return level;
    }

    while (level.map_rows < 64) {
        int row = level.map_rows;
        if (fgets(level.map[row], sizeof level.map[0], file) == NULL) {
            break;
        }

        int cols = strcspn(level.map[row], "\n");
        if (row == 0) {
            level.map_cols = cols;
        }
        if (cols != level.map_cols) {
            level.map_rows = 0;
            break;
        }
        level.map_rows++;
    }
    fclose(file);

    if (level.map_rows < 3 || level.map_cols < 3
        || (level.map[0][0] != '+' && level.map[0][0] != '/')) {
        level.map_rows = 0;
        return level;
    }

    int starts = 0;
    int exits = 0;
    for (int row = 1; row < level.map_rows - 1; row++) {
        for (int col = 1; col < level.map_cols - 1; col++) {
            char cell = level.map[row][col];
            if (cell == 'S') {
                level.start_x = col;
                level.start_y = row;
                starts++;
            } else if (cell == 'E') {
                level.exit_x = col;
                level.exit_y = row;
                exits++;
            } else if (cell == '*') {
                if (level.moth_count == MAX_MOTHS) {
                    level.map_rows = 0;
                    return level;
                }

                int i = level.moth_count;
                level.moth[i].x = col;
                level.moth[i].y = row;
                level.moth_count++;
            }
        }
    }

    if (starts != 1 || exits != 1){
        level.map_rows = 0;
    }
    return level;
}

int moth_collected(Moth moth[], int moth_count, int x, int y){
    for(int i = 0; i < moth_count; i++){
        if(!moth[i].collected && moth[i].x == x && moth[i].y == y){
            moth[i].collected = true;
            return 1;
        }
    }

    return 0;
}

bool secret_level(int number, int total_collected){
    return number == 3 && total_collected >= 30;
}

void draw_game(int x, int y, char bat, int level, int collected, Levels *data){
    erase();
    if (LINES < 2 || COLS < 2) {
        refresh();
        return;
    }

    int rows = data->map_rows;
    if (rows > LINES) {
        rows = LINES - 1;
    }
    int cols = data->map_cols;
    if (cols > COLS) {
        cols = COLS;
    }

    int top = y - rows / 2;
    if (top < 0) {
        top = 0;
    }
    if (top > data->map_rows - rows) {
        top = data->map_rows - rows;
    }
    int left = x - cols / 2;
    if (left < 0) {
        left = 0;
    }
    if (left > data->map_cols - cols) {
        left = data->map_cols - cols;
    }

    int screen_top = (LINES - rows) / 2;
    int screen_left = (COLS - cols) / 2;
    int bottom = top + rows;
    int right = left + cols;
    int offset_y = screen_top - top;
    int offset_x = screen_left - left;

    for (int row = top; row < bottom; row++) {
        for (int col = left; col < right; col++) {
            char cell = data->map[row][col];
            if (cell != '\0' && strchr("X#|+/,\\<o()_':-=%&@", cell) != NULL) {
                if (cell == '#') {
                    mvaddch(row + offset_y, col + offset_x, cell | COLOR_PAIR(PAIR_HAZARD));
                } else if (cell == 'X' || row == 0 || row == data->map_rows - 1
                           || col == 0 || col == data->map_cols - 1) {
                    mvaddch(row + offset_y, col + offset_x, cell | COLOR_PAIR(PAIR_WALL));
                } else {
                    mvaddch(row + offset_y, col + offset_x, cell);
                }
            }
        }
    }

    int status_row = screen_top + rows;
    if (status_row >= LINES) {
        status_row = LINES - 1;
    }
    if (level == 4) {
        mvaddstr(status_row, screen_left + 2, "Secret Level");
    } else {
        mvprintw(status_row, screen_left + 2, "Level %d/3", level);
    }
    if (data->moth_count > 0) {
        printw(" | Moths %d/%d", collected, data->moth_count);
    }
    for (int i = 0; i < data->moth_count; i++) {
        if (data->moth[i].collected) {
            continue;
        }
        int row = data->moth[i].y;
        int col = data->moth[i].x;
        if (row >= top && row < bottom && col >= left && col < right) {
            mvaddch(row + offset_y, col + offset_x, '*' | COLOR_PAIR(PAIR_MOTH));
        }
    }

    int exit_row = data->exit_y;
    int exit_col = data->exit_x;
    if (exit_row >= top && exit_row < bottom && exit_col >= left && exit_col < right) {
        if (exit_col == left || exit_col == right - 1
            || data->map[exit_row][exit_col - 1] == '#'
            || data->map[exit_row][exit_col + 1] == '#'
            || move_player_x(exit_col, exit_row, KEY_LEFT, data) == exit_col
            || move_player_x(exit_col, exit_row, KEY_RIGHT, data) == exit_col) {
            mvaddch(exit_row + offset_y, exit_col + offset_x, '>');
        } else {
            mvaddstr(exit_row + offset_y, exit_col + offset_x - 1, "[>]");
        }
    }
    mvaddch(y + offset_y, x + offset_x, bat | COLOR_PAIR(PAIR_BAT));
    refresh();
}

PauseAction pause_screen(){
    PauseAction selected = PAUSE_CONTINUE;
    int key;

    timeout(-1);
    while (1) {
        int menu_y = (LINES - 6) / 2;
        int menu_x = (COLS - 14) / 2;

        erase();
        draw_small_logo(menu_y - 5);
        mvaddstr(menu_y, (COLS - 6) / 2, "PAUSED");
        mvaddstr(menu_y + 2, menu_x + 2, "CONTINUE");
        mvaddstr(menu_y + 3, menu_x + 2, "RESTART GAME");
        mvaddstr(menu_y + 4, menu_x + 2, "BACK TO MENU");
        mvaddstr(menu_y + 5, menu_x + 2, "EXIT");
        mvaddch(menu_y + 2 + selected, menu_x, '>');
        refresh();

        key = getch();
        if (key == KEY_UP && selected > PAUSE_CONTINUE) {
            selected--;
        } else if (key == KEY_DOWN && selected < PAUSE_EXIT) {
            selected++;
        } else if (key == '\n' || key == KEY_ENTER || key == ERR) {
            break;
        }
    }

    timeout(0);
    if (key == ERR) {
        return PAUSE_EXIT;
    }
    return selected;
}

PauseAction victory_screen(){
    PauseAction selected = PAUSE_RESTART;
    int key;

    timeout(-1);
    while (1) {
        int menu_y = (LINES - 6) / 2;
        int menu_x = (COLS - 14) / 2 - 1;

        erase();
        draw_small_logo(menu_y - 5);
        mvaddstr(menu_y, (COLS - 8) / 2, "YOU WIN!");
        mvaddstr(menu_y + 2, menu_x + 2, "RESTART GAME");
        mvaddstr(menu_y + 3, menu_x + 2, "BACK TO MENU");
        mvaddstr(menu_y + 4, menu_x + 2, "EXIT");
        mvaddch(menu_y + 2 + selected - PAUSE_RESTART, menu_x, '>');
        refresh();

        key = getch();
        if (key == KEY_UP && selected > PAUSE_RESTART) {
            selected--;
        } else if (key == KEY_DOWN && selected < PAUSE_EXIT) {
            selected++;
        } else if (key == '\n' || key == KEY_ENTER || key == ERR) {
            break;
        }
    }

    timeout(0);
    if (key == ERR) {
        return PAUSE_EXIT;
    }
    return selected;
}

void win_screen(int level){
    char *message = "Level Complete!";
    char *prompt = "Press Enter";

    if (level == 3) {
        message = "Secret Level Unlocked!";
        prompt = "Press Enter to play";
    }

    int message_x = (COLS - strlen(message)) / 2;
    int prompt_x = (COLS - strlen(prompt)) / 2;

    erase();
    mvaddstr(LINES / 2, message_x, message);
    mvaddstr(LINES / 2 + 1, prompt_x, prompt);
    refresh();

    timeout(-1);

    int key = getch();

    while (key != '\n' && key != KEY_ENTER && key != ERR){
        key = getch();
    }

    timeout(0);
}

PauseAction start_game(){
    
    int level = 1;
    
    Levels current_level = read_level(level);

    int x = current_level.start_x;
    int y = current_level.start_y;

    int gravity = 1;
    
    char bat = 'M';

    int collected = 0;
    int total_collected = 0;

    while (1){
        if (current_level.map_rows == 0) {
            erase();
            mvprintw(0, 0, "Cannot load level%d.txt. Press any key to exit.", level);
            refresh();
            timeout(-1);
            getch();
            return PAUSE_EXIT;
        }

        GameInput input = read_input_key();
        
        if(input.quit){
            break;
        }

        if(input.pause){
            PauseAction action = pause_screen();
            if (action != PAUSE_CONTINUE) {
                return action;
            }
            continue;
        }

        x = move_player_x(x, y, input.move_key, &current_level);
        if (current_level.map[y][x] != '#') {
            gravity = flip_gravity(gravity, input.flip_key, x, y, &current_level);
            y = move_player_y(x, y, gravity, &current_level);
        }

        
        bool hit_hazard = current_level.map[y][x] == '#';
        bool at_exit = x == current_level.exit_x && 
                       y == current_level.exit_y;
        
        if (!hit_hazard) {
            collected += moth_collected(current_level.moth, current_level.moth_count, x, y);
        }

        if (at_exit) {
            total_collected += collected;
            bool has_next_level;

            if (level < 3) {
                has_next_level = true;
            } else {
                has_next_level = secret_level(level, total_collected);
            }

            if (!has_next_level) {
                return victory_screen();
            }
            win_screen(level);
            level++;
        }

        if (hit_hazard || at_exit) {
            collected = 0;
            current_level = read_level(level);
            x = current_level.start_x;
            y = current_level.start_y;

            if(y == 1){
                gravity = -1;
                bat = 'W';
            } else {
                gravity = 1;
                bat = 'M';
            }
            continue;
        }

        if (move_player_y(x, y, gravity, &current_level) == y) {
            if (gravity < 0) {
                bat = 'W';
            } else {
                bat = 'M';
            }
        }
        draw_game(x, y, bat, level, collected, &current_level);
        napms(50);
    }
    return PAUSE_EXIT;
}

int main(){
    if (initscr() == NULL) {
        return 1;
    }

    if (has_colors()) {
        start_color();
        init_pair(PAIR_LOGO, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(PAIR_BAR, COLOR_YELLOW, COLOR_BLACK);
        init_pair(PAIR_BAT, COLOR_CYAN, COLOR_BLACK);
        init_pair(PAIR_MOTH, COLOR_YELLOW, COLOR_BLACK);
        init_pair(PAIR_WALL, COLOR_BLUE, COLOR_BLACK);
        init_pair(PAIR_HAZARD, COLOR_RED, COLOR_BLACK);
        init_pair(PAIR_TEXT, COLOR_CYAN, COLOR_BLACK);
    }

    curs_set(0);
    setup_controls();

    load_start_screen();
    while (main_menu()) {
        PauseAction result = start_game();
        while (result == PAUSE_RESTART) {
            result = start_game();
        }
        if (result != PAUSE_BACK_TO_MENU) {
            break;
        }
    }

    endwin();
    return 0;
}

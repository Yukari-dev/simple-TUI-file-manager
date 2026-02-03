#include <curses.h>
#include <ncurses.h>
#include <panel.h>
#include <string.h>
#include <unistd.h>
#include <limits.h> 
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <locale.h>
#include <wchar.h> 

void getItems(char* items[], char* visible[], int *count, int *vcount);
void animatePopupSequential(WINDOW *win, int final_height, int final_width, int start_y, int start_x);

void animatePopupClose(WINDOW *win, PANEL* panel, int final_height, int final_width, int start_y, int start_x);

int remove_recursive(const char *path);

int main() {
    setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    start_color();
    init_pair(1, COLOR_WHITE, COLOR_BLACK);
    init_pair(2, COLOR_BLACK, COLOR_WHITE);   // highlight

    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    int half_rows = rows / 2, half_cols = cols / 2;
    int input_pos = 2;
    rows = rows - input_pos;

    // left window / files panel
    WINDOW *left_win = newwin(rows, half_cols, 0, 0);
    PANEL *left_panel = new_panel(left_win);
    wbkgd(left_win, COLOR_PAIR(1));
    box(left_win, 0, 0);


    // right window / preview panel
    WINDOW *right_win = newwin(rows - 10, half_cols, 0, half_cols);
    PANEL *right_panel = new_panel(right_win);
    wbkgd(right_win, COLOR_PAIR(1));
    box(right_win, 0, 0);
    
    // right bottom window / controls panel
    WINDOW *right_bottom_win = newwin(rows, half_cols, 10, half_cols);
    PANEL *right_bottom_panel = new_panel(right_bottom_win);
    wbkgd(right_bottom_win, COLOR_PAIR(1));
    box(right_bottom_win, 0, 0);

    // bottom window / input panel
    WINDOW *bottom_win = newwin(input_pos, cols, rows, 0);
    PANEL *bottom_panel = new_panel(bottom_win);
    wbkgd(bottom_win, COLOR_PAIR(1));
    box(bottom_win, 0, 0);

    int popup_height = 7;
    int popup_width  = 40;
    int starty = (rows - popup_height) / 2;  // center vertically
    int startx = (cols - popup_width)  / 2;  // center horizontally
    
    WINDOW *popup_win = newwin(0, 0, starty, startx);
    PANEL *popup_panel = new_panel(popup_win);
    wbkgd(popup_win, COLOR_PAIR(1));
    box(popup_win, 0, 0);
    hide_panel(popup_panel);

    bool popup_visible = false;
    bool popup_content_visible = true;
    int popup_index = 0;


    chdir("/home/yukari/");

    DIR *d;
    struct dirent *entry;
    char *items[1024];
    char *visible[1024];
    int count = 0;
    int vcount = 0;

    getItems(items, visible, &count, &vcount);
    struct stat st;

    int selected = 0;
    char *selectedFile = "None";
    int offset = 0;
    int yoffset = 1;
    int xoffset = 1;
    int height = LINES - 4;

    
    char cwd[PATH_MAX];
    char *text = ".";
    if(getcwd(cwd, sizeof(cwd)) != NULL){
        text = cwd;
    }

    selectedFile = visible[selected];
    int ch;
    while(true){
        clear();
        int new_rows, new_cols;
        getmaxyx(stdscr, new_rows, new_cols);
        if(new_rows != rows || new_cols != cols){
            rows = new_rows;
            cols = new_cols;
            half_cols = cols / 2;
            int top_height = rows - input_pos;
            mvwin(popup_win, (rows - popup_height) / 2, (cols - popup_width) / 2);
            
            wresize(left_win, top_height, half_cols);
            mvwin(left_win, 0, 0);

            int top_right_height = (rows - input_pos) / 2 + 5;
            int bottom_right_height = (rows - input_pos) - top_right_height;

            wresize(right_win, top_right_height, half_cols);
            mvwin(right_win, 0, half_cols);

            wresize(right_bottom_win, bottom_right_height, half_cols);
            mvwin(right_bottom_win, top_right_height, half_cols);

            werase(right_win);
            werase(right_bottom_win);


            wresize(bottom_win, input_pos, cols);
            mvwin(bottom_win, top_height, 0);
        }
        werase(left_win);
        werase(right_win);
        werase(right_bottom_win);
        werase(bottom_win);

        box(left_win, 0, 0);
        box(right_win, 0, 0);
        box(right_bottom_win, 0, 0);
        box(bottom_win, 0, 0);
        wattron(left_win, A_BOLD | COLOR_PAIR(1));
        int x = (half_cols - strlen(text)) / 2;
        mvwprintw(left_win, 0, x, "%s", text);
        wattroff(left_win, A_BOLD | COLOR_PAIR(1));

        wattron(right_bottom_win, A_BOLD | COLOR_PAIR(1));
        int top_height = rows - input_pos;
        

        int x3 = (half_cols - strlen(text)) / 2;
        mvwprintw(right_bottom_win, 0, (half_cols - strlen("Controls")) / 2, "Controls");
        wattroff(right_bottom_win, A_BOLD | COLOR_PAIR(1));
        //mvwprintw(right_bottom_win, 1, 1, "[\u2191|\u2193] to move");
        mvwprintw(right_bottom_win, 1, 1, "[UP|DOWN|RIGHT|LEFT] to navigate.");
        //mvwprintw(right_bottom_win, 2, 1, "[↵|ENTER] to enter");
        mvwprintw(right_bottom_win, 2, 1, "[ENTER] to enter.");
        mvwprintw(right_bottom_win, 3, 1, "[BACKSPACE] to return.");
        mvwprintw(right_bottom_win, 4, 1, "[r] to delete.");
        mvwprintw(right_bottom_win, 5, 1, "[q] to quit.");

        wattron(bottom_win, A_BOLD | COLOR_PAIR(1));
        int x2 = (half_cols - strlen("Input"));
        mvwprintw(bottom_win, 0, x2, "Input");
        wattroff(bottom_win, A_BOLD | COLOR_PAIR(1));

        for(int i = 0; i < height && i + offset < vcount; i++){
            int idx = i + offset;
            
            if(idx == selected)
                wattron(left_win, COLOR_PAIR(2));
            else{
                wattron(left_win, COLOR_PAIR(1));
            }
            
            mvwprintw(left_win, i+yoffset, xoffset, "-%s", visible[idx]);

            wattroff(left_win, COLOR_PAIR(1));
            wattroff(left_win, COLOR_PAIR(2));
        }
        
        mvwprintw(right_win, 0, (half_cols - strlen(selectedFile)) / 2, "%s", selectedFile);

        char* name = visible[selected];
        if(stat(name, &st) == 0){
            mvwprintw(right_win, 1, 1, "type:%s", S_ISDIR(st.st_mode) ? "Directory" : "File");

            mvwprintw(right_win, 2, 1, "size:%ld bytes", st.st_size);
            char *ext = strrchr(name, '.');
            if(ext){
                mvwprintw(right_win, 3, 1, "Extension: %s", ext + 1);
                mvwprintw(right_win, 4, 1, "Date:%s", ctime(&st.st_mtime));
           }else{
               char *time = ctime(&st.st_mtime);
               mvwprintw(right_win, 3, 1, "Date:%s", time);
           }
        }

        if (popup_visible) {
            werase(popup_win);
            box(popup_win, 0, 0);

            char text[256];
            snprintf(text, sizeof(text), "Want to delete '%s'?", selectedFile);

            int text_x = (popup_width - strlen(text)) / 2;
            if(ch == '\n' || ch == '\r' || ch == KEY_ENTER){
                if(popup_index == 0){
                    struct stat st;
                    if(stat(selectedFile, &st) == 0){
                        if(S_ISDIR(st.st_mode))
                            remove_recursive(selectedFile);
                        else
                            unlink(selectedFile);
                    }
                    popup_content_visible = false;
                    getItems(items, visible, &count, &vcount);
                    selected = 0;
                    offset = 0;
                    selectedFile = visible[selected];
                    update_panels();
                    doupdate();
                }else{
                    popup_content_visible = false;
                    selected = 0;
                    offset = 0;
                    selectedFile = visible[selected];
                    update_panels();
                    doupdate();
                }
            }

            mvwprintw(popup_win, 0, (popup_width - strlen("DELETE")) / 2, "DELETE");
            if(popup_content_visible){
                mvwprintw(popup_win, 2, text_x, "%s", text);

                // Draw Sure button
                if(popup_index == 0) wattron(popup_win, A_BOLD | COLOR_PAIR(2));
                mvwprintw(popup_win, 4, (popup_width - strlen("[Sure!]")) / 2 - 7, "[Sure!]");
                if(popup_index == 0) wattroff(popup_win, A_BOLD | COLOR_PAIR(2));

                // Draw No button
                if(popup_index == 1) wattron(popup_win, A_BOLD | COLOR_PAIR(2));
                mvwprintw(popup_win, 4, (popup_width - strlen("[No.]")) / 2 + 7, "[No.]");
                if(popup_index == 1) wattroff(popup_win, A_BOLD | COLOR_PAIR(2));
            }else{
                if (popup_index == 0)
                    mvwprintw(popup_win, popup_height / 2, (popup_width - strlen("File Deleted.")) / 2, "File Deleted.");
                else if(popup_index == 1)
                    mvwprintw(popup_win, popup_height / 2, (popup_width - strlen("Operation Canceled.")) / 2, "Operation Canceled.");

                update_panels();
                doupdate();
                usleep(1000 * 1000);
                animatePopupClose(popup_win, popup_panel, popup_height, popup_width, starty, startx);
                popup_visible = false;
                popup_content_visible = true;
            }

            update_panels();
            doupdate();
        }


        update_panels();
        doupdate();
        ch = getch();
        if (ch == 'q') break;
        
        if(ch == KEY_DOWN && !popup_visible){
            if(selected < vcount - 1) selected++;

            if (selected >= offset + height)
                offset++;
            selectedFile = visible[selected];
        }
        if (ch == KEY_UP && !popup_visible) {
            if (selected > 0) selected--;

            // scroll window up
            if (selected < offset)
                offset--;
            selectedFile = visible[selected];
        }
        if((ch == KEY_ENTER || ch == '\n' || ch == '\r') && !popup_visible){
            if(stat(name, &st) == 0){
                if (S_ISDIR(st.st_mode)){
                    chdir(name);
                    if(getcwd(cwd, sizeof(cwd)) != NULL){
                        text = cwd;
                    }
                    getItems(items, visible, &count, &vcount);
                    selected = 0;
                    offset = 0;
                }
            }
        }
        if(ch == KEY_BACKSPACE && !popup_visible){
            chdir("..");
            if(getcwd(cwd, sizeof(cwd)) != NULL){
                text = cwd;
            }
            getItems(items, visible, &count, &vcount);
            selected = 0;
            offset = 0;
        }
        if(ch == 'r' && !popup_visible){
            show_panel(popup_panel);
            animatePopupSequential(popup_win, popup_height, popup_width, starty, startx);
            popup_visible = true;
            popup_index = 0;
        }
        if(popup_visible){
            if(ch == KEY_RIGHT || ch == KEY_LEFT)
                popup_index = 1 - popup_index;
        }
    }


    del_panel(left_panel);
    del_panel(right_panel);
    del_panel(bottom_panel);
    del_panel(popup_panel);
    delwin(popup_win);
    delwin(left_win);
    delwin(right_win);
    delwin(bottom_win);
    endwin();
    return 0;
}


void getItems(char* items[], char* visible[], int *count, int *vcount){
    DIR *d = opendir(".");
    if(!d) return;
    struct dirent *entry;
    *count = 0;
    *vcount = 0;
    while((entry = readdir(d)) != NULL && *count < 1024){
        items[*count] = strdup(entry->d_name);
        (*count)++;
    }
    closedir(d);
    for (int i = 0; i < *count; i++) {
        if (items[i][0] != '.') {
            visible[*vcount] = items[i];
            (*vcount)++;
        }
    }
}


void animatePopupSequential(WINDOW *win, int final_height, int final_width, int start_y, int start_x) {
    int y = start_y + final_height / 2;
    int x = start_x + final_width / 2;

    // Start with 1x1 at center
    wresize(win, 1, 5);
    mvwin(win, y, x);
    werase(win);
    box(win, 0, 0);
    wrefresh(win);

    // Animate width
    for(int w = 2; w <= final_width; w++) {
        int move_x = start_x + (final_width - w) / 2;
        wresize(win, 2, w);
        mvwin(win, y, move_x);
        werase(win);
        box(win, 0, 0);
        wrefresh(win);
        touchwin(stdscr);
        usleep(15000);
    }

    // Animate height
    for(int h = 2; h <= final_height; h++) {
        int move_y = start_y + (final_height - h) / 2;
        wresize(win, h, final_width);
        mvwin(win, move_y, start_x);
        werase(win);
        box(win, 0, 0);
        wrefresh(win);
        touchwin(stdscr);
        usleep(15000);
    }
}

void animatePopupClose(WINDOW *win, PANEL *panel, int final_height, int final_width, int start_y, int start_x) {
    // Animate height decreasing
    for(int h = final_height; h > 1; h--) {
        int move_y = start_y + (final_height - h) / 2;
        wresize(win, h, final_width);
        mvwin(win, move_y, start_x);
        werase(win);
        box(win, 0, 0);
        wrefresh(win);
        update_panels();
        doupdate();
        touchwin(stdscr);
        usleep(15000);
    }

    // Animate width decreasing
    for(int w = final_width; w > 5; w--) {
        int move_x = start_x + (final_width - w) / 2;
        wresize(win, 2, w);
        mvwin(win, start_y + final_height / 2, move_x);
        werase(win);
        box(win, 0, 0);
        wrefresh(win);
        update_panels();
        doupdate();
        touchwin(stdscr);
        usleep(15000);
    }
    // ---- FIX SECTION ----
    // Hide the panel BEFORE shrinking to zero
    hide_panel(panel);

    // Now safely shrink to zero
    wresize(win, 0, 0);
    werase(win);
    wrefresh(win);
    update_panels();
    doupdate();
    touchwin(stdscr);
}

int remove_recursive(const char *path) {
    struct stat st;

    // If path is file → unlink it
    if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
        return unlink(path);
    }

    // If path is directory
    DIR *dir = opendir(path);
    if (!dir) return -1;

    struct dirent *entry;

    char fullpath[1024];

    while ((entry = readdir(dir))) {
        if (strcmp(entry->d_name, ".")  == 0) continue;
        if (strcmp(entry->d_name, "..") == 0) continue;

        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);

        // recursive delete
        remove_recursive(fullpath);
    }

    closedir(dir);

    // finally remove the directory itself
    return rmdir(path);
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ahcon.h"
#include "editor.h"

#define MAX_LINE_LENGTH 1024
#define TAB_SIZE 4

typedef struct line_s {
    char *content;
    size_t length;
    size_t capacity;
    struct line_s *next;
    struct line_s *prev;
} line_t;

struct editor_s {
    line_t *lines;
    line_t *current_line;
    int cursor_x;
    int cursor_y;
    int scroll_x;
    int scroll_y;
    int total_lines;
    int screen_width;
    int screen_height;
    int editor_x;
    int editor_y;
    int editor_width;
    int editor_height;
    int modified;
    char filename[256];
};

static line_t* create_line(const char *content) {
    line_t *line = malloc(sizeof(line_t));
    if (!line) return NULL;
    
    line->capacity = MAX_LINE_LENGTH;
    line->content = malloc(line->capacity);
    if (!line->content) {
        free(line);
        return NULL;
    }
    
    if (content) {
        line->length = strlen(content);
        if (line->length >= line->capacity) {
            line->capacity = line->length + 1;
            line->content = realloc(line->content, line->capacity);
        }
        strcpy(line->content, content);
    } else {
        line->content[0] = '\0';
        line->length = 0;
    }
    
    line->next = NULL;
    line->prev = NULL;
    return line;
}

static void free_line(line_t *line) {
    if (line) {
        free(line->content);
        free(line);
    }
}

editor_t* editor_create(int x, int y, int width, int height) {
    editor_t *editor = malloc(sizeof(editor_t));
    if (!editor) return NULL;
    
    editor->lines = create_line("");
    editor->current_line = editor->lines;
    editor->cursor_x = 0;
    editor->cursor_y = 0;
    editor->scroll_x = 0;
    editor->scroll_y = 0;
    editor->total_lines = 1;
    editor->editor_x = x;
    editor->editor_y = y;
    editor->editor_width = width;
    editor->editor_height = height;
    editor->modified = 0;
    editor->filename[0] = '\0';
    
    output_get_screen_size(&editor->screen_width, &editor->screen_height);
    
    return editor;
}

void editor_destroy(editor_t *editor) {
    if (!editor) return;
    
    line_t *current = editor->lines;
    while (current) {
        line_t *next = current->next;
        free_line(current);
        current = next;
    }
    
    free(editor);
}

static line_t* get_line_at(editor_t *editor, int line_num) {
    line_t *current = editor->lines;
    int i = 0;
    
    while (current && i < line_num) {
        current = current->next;
        i++;
    }
    
    return current;
}

static void insert_line_after(line_t *line, line_t *new_line) {
    new_line->next = line->next;
    new_line->prev = line;
    
    if (line->next) {
        line->next->prev = new_line;
    }
    line->next = new_line;
}

static void remove_line(line_t *line) {
    if (line->prev) {
        line->prev->next = line->next;
    }
    if (line->next) {
        line->next->prev = line->prev;
    }
}

void editor_insert_char(editor_t *editor, char ch) {
    if (!editor || !editor->current_line) return;
    
    line_t *line = editor->current_line;
    
    // Ensure capacity
    if (line->length + 1 >= line->capacity) {
        line->capacity *= 2;
        line->content = realloc(line->content, line->capacity);
        if (!line->content) return;
    }
    
    // Insert character
    memmove(&line->content[editor->cursor_x + 1], 
            &line->content[editor->cursor_x], 
            line->length - editor->cursor_x + 1);
    
    line->content[editor->cursor_x] = ch;
    line->length++;
    editor->cursor_x++;
    editor->modified = 1;
}

void editor_insert_newline(editor_t *editor) {
    if (!editor || !editor->current_line) return;
    
    line_t *current = editor->current_line;
    
    // Create new line with content after cursor
    char *remaining = &current->content[editor->cursor_x];
    line_t *new_line = create_line(remaining);
    if (!new_line) return;
    
    // Truncate current line at cursor
    current->content[editor->cursor_x] = '\0';
    current->length = editor->cursor_x;
    
    // Insert new line
    insert_line_after(current, new_line);
    
    // Move cursor to beginning of new line
    editor->current_line = new_line;
    editor->cursor_x = 0;
    editor->cursor_y++;
    editor->total_lines++;
    editor->modified = 1;
}

void editor_delete_char(editor_t *editor) {
    if (!editor || !editor->current_line) return;
    
    line_t *line = editor->current_line;
    
    if (editor->cursor_x > 0) {
        // Delete character before cursor
        memmove(&line->content[editor->cursor_x - 1], 
                &line->content[editor->cursor_x], 
                line->length - editor->cursor_x + 1);
        line->length--;
        editor->cursor_x--;
        editor->modified = 1;
    } else if (line->prev) {
        // Join with previous line
        line_t *prev_line = line->prev;
        int prev_length = prev_line->length;
        
        // Ensure capacity in previous line
        size_t new_length = prev_line->length + line->length;
        if (new_length >= prev_line->capacity) {
            prev_line->capacity = new_length + 1;
            prev_line->content = realloc(prev_line->content, prev_line->capacity);
            if (!prev_line->content) return;
        }
        
        // Append current line to previous
        strcat(prev_line->content, line->content);
        prev_line->length = new_length;
        
        // Remove current line
        remove_line(line);
        free_line(line);
        
        // Update cursor position
        editor->current_line = prev_line;
        editor->cursor_x = prev_length;
        editor->cursor_y--;
        editor->total_lines--;
        editor->modified = 1;
    }
}

void editor_move_cursor(editor_t *editor, int dx, int dy) {
    if (!editor || !editor->current_line) return;
    
    // Handle horizontal movement
    if (dx != 0) {
        int new_x = editor->cursor_x + dx;
        if (new_x >= 0 && new_x <= (int)editor->current_line->length) {
            editor->cursor_x = new_x;
        } else if (dx > 0 && editor->current_line->next) {
            // Move to beginning of next line
            editor->current_line = editor->current_line->next;
            editor->cursor_x = 0;
            editor->cursor_y++;
        } else if (dx < 0 && editor->current_line->prev) {
            // Move to end of previous line
            editor->current_line = editor->current_line->prev;
            editor->cursor_x = editor->current_line->length;
            editor->cursor_y--;
        }
    }
    
    // Handle vertical movement
    if (dy != 0) {
        line_t *target_line = NULL;
        int new_y = editor->cursor_y + dy;
        
        if (dy > 0) {
            target_line = editor->current_line;
            for (int i = 0; i < dy && target_line && target_line->next; i++) {
                target_line = target_line->next;
            }
        } else {
            target_line = editor->current_line;
            for (int i = 0; i < -dy && target_line && target_line->prev; i++) {
                target_line = target_line->prev;
            }
        }
        
        if (target_line && target_line != editor->current_line) {
            editor->current_line = target_line;
            editor->cursor_y = new_y;
            
            // Adjust cursor_x to line length
            if (editor->cursor_x > (int)target_line->length) {
                editor->cursor_x = target_line->length;
            }
        }
    }
    
    // Update scroll if necessary
    if (editor->cursor_y < editor->scroll_y) {
        editor->scroll_y = editor->cursor_y;
    } else if (editor->cursor_y >= editor->scroll_y + editor->editor_height) {
        editor->scroll_y = editor->cursor_y - editor->editor_height + 1;
    }
    
    if (editor->cursor_x < editor->scroll_x) {
        editor->scroll_x = editor->cursor_x;
    } else if (editor->cursor_x >= editor->scroll_x + editor->editor_width) {
        editor->scroll_x = editor->cursor_x - editor->editor_width + 1;
    }
}

void editor_render(editor_t *editor) {
    if (!editor) return;
    
    // Clear editor area
    for (int y = 0; y < editor->editor_height; y++) {
        output_move_cursor(editor->editor_x, editor->editor_y + y);
        output_clear_to_eol();
    }
    
    // Render lines
    line_t *line = get_line_at(editor, editor->scroll_y);
    for (int y = 0; y < editor->editor_height && line; y++) {
        output_move_cursor(editor->editor_x, editor->editor_y + y);
        
        // Display line number
        output_set_color(COLOR_CYAN);
        output_printf("%4d ", editor->scroll_y + y + 1);
        output_reset_attributes();
        
        // Display line content
        if (line->length > editor->scroll_x) {
            char *visible_content = &line->content[editor->scroll_x];
            int visible_length = line->length - editor->scroll_x;
            if (visible_length > editor->editor_width - 5) {
                visible_length = editor->editor_width - 5;
            }
            
            // Simple syntax highlighting for C keywords
            char temp_char = visible_content[visible_length];
            visible_content[visible_length] = '\0';
            
            // Basic keyword highlighting
            char *keywords[] = {"int", "char", "float", "double", "void", "if", "else", 
                               "while", "for", "return", "include", "stdio", "main", NULL};
            
            char *ptr = visible_content;
            while (*ptr) {
                int highlighted = 0;
                for (int i = 0; keywords[i]; i++) {
                    int len = strlen(keywords[i]);
                    if (strncmp(ptr, keywords[i], len) == 0 && 
                        (ptr == visible_content || !isalnum(ptr[-1])) &&
                        !isalnum(ptr[len])) {
                        output_set_color(COLOR_YELLOW);
                        for (int j = 0; j < len; j++) {
                            output_print_char(ptr[j]);
                        }
                        output_reset_attributes();
                        ptr += len;
                        highlighted = 1;
                        break;
                    }
                }
                if (!highlighted) {
                    if (*ptr == '"') {
                        // String highlighting
                        output_set_color(COLOR_GREEN);
                        output_print_char(*ptr++);
                        while (*ptr && *ptr != '"') {
                            output_print_char(*ptr++);
                        }
                        if (*ptr == '"') {
                            output_print_char(*ptr++);
                        }
                        output_reset_attributes();
                    } else if (*ptr == '/' && ptr[1] == '/') {
                        // Comment highlighting
                        output_set_color(COLOR_CYAN);
                        while (*ptr) {
                            output_print_char(*ptr++);
                        }
                        output_reset_attributes();
                    } else {
                        output_print_char(*ptr++);
                    }
                }
            }
            
            visible_content[visible_length] = temp_char;
        }
        
        line = line->next;
    }
    
    // Position cursor
    int screen_x = editor->editor_x + 5 + (editor->cursor_x - editor->scroll_x);
    int screen_y = editor->editor_y + (editor->cursor_y - editor->scroll_y);
    
    if (screen_x >= editor->editor_x && screen_x < editor->editor_x + editor->editor_width &&
        screen_y >= editor->editor_y && screen_y < editor->editor_y + editor->editor_height) {
        output_move_cursor(screen_x, screen_y);
    }
}

int editor_load_file(editor_t *editor, const char *filename) {
    if (!editor || !filename) return -1;
    
    FILE *file = fopen(filename, "r");
    if (!file) return -1;
    
    // Clear existing content
    line_t *current = editor->lines;
    while (current) {
        line_t *next = current->next;
        free_line(current);
        current = next;
    }
    
    // Read file content
    char buffer[MAX_LINE_LENGTH];
    line_t *prev = NULL;
    editor->total_lines = 0;
    
    while (fgets(buffer, sizeof(buffer), file)) {
        // Remove newline
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
        }
        
        line_t *line = create_line(buffer);
        if (!line) {
            fclose(file);
            return -1;
        }
        
        if (!editor->lines) {
            editor->lines = line;
        } else {
            prev->next = line;
            line->prev = prev;
        }
        
        prev = line;
        editor->total_lines++;
    }
    
    fclose(file);
    
    // If file was empty, create one empty line
    if (!editor->lines) {
        editor->lines = create_line("");
        editor->total_lines = 1;
    }
    
    // Reset cursor and scroll
    editor->current_line = editor->lines;
    editor->cursor_x = 0;
    editor->cursor_y = 0;
    editor->scroll_x = 0;
    editor->scroll_y = 0;
    editor->modified = 0;
    
    strncpy(editor->filename, filename, sizeof(editor->filename) - 1);
    editor->filename[sizeof(editor->filename) - 1] = '\0';
    
    return 0;
}

int editor_save_file(editor_t *editor, const char *filename) {
    if (!editor) return -1;
    
    const char *save_filename = filename ? filename : editor->filename;
    if (!save_filename || save_filename[0] == '\0') return -1;
    
    FILE *file = fopen(save_filename, "w");
    if (!file) return -1;
    
    line_t *line = editor->lines;
    while (line) {
        fprintf(file, "%s", line->content);
        if (line->next) {
            fprintf(file, "\n");
        }
        line = line->next;
    }
    
    fclose(file);
    
    if (!filename) {
        editor->modified = 0;
    } else {
        strncpy(editor->filename, filename, sizeof(editor->filename) - 1);
        editor->filename[sizeof(editor->filename) - 1] = '\0';
        editor->modified = 0;
    }
    
    return 0;
}

const char* editor_get_filename(editor_t *editor) {
    return editor ? editor->filename : NULL;
}

int editor_is_modified(editor_t *editor) {
    return editor ? editor->modified : 0;
}

void editor_set_position(editor_t *editor, int x, int y, int width, int height) {
    if (!editor) return;
    
    editor->editor_x = x;
    editor->editor_y = y;
    editor->editor_width = width;
    editor->editor_height = height;
}

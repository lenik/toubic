#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include "ahcon.h"
#include "ahtui.h"
#include "editor.h"
#include "compiler.h"
#include "project.h"

#define VERSION "1.0.0"
#define MAX_PATH_LEN 1024
#define MAX_FILENAME_LEN 256

typedef struct {
    char memory_size[32];
    char disk_image[MAX_PATH_LEN];
    char iso_file[MAX_PATH_LEN];
    char architecture[16];
    int interactive_mode;
} toubiC_config_t;

typedef struct {
    project_t *current_project;
    editor_t *editor;
    compile_result_t *last_compile_result;
    char current_executable[MAX_PATH_LEN];
} ide_project_t;

typedef enum {
    STATE_MAIN_MENU,
    STATE_EDITOR,
    STATE_COMPILE_OUTPUT,
    STATE_DEBUG_MODE,
    STATE_FILE_BROWSER
} ide_state_t;

typedef struct {
    toubiC_config_t config;
    ide_project_t project_data;
    ide_state_t current_state;
    window_t *main_window;
    window_t *editor_window;
    window_t *output_window;
    widget_t *menu_widget;
    widget_t *editor_widget;
    widget_t *status_widget;
    int screen_width;
    int screen_height;
} toubiC_ide_t;

// static toubiC_ide_t g_ide;

void print_usage(const char *program_name) {
    fprintf(stdout, "ToubiC: Turbo C 2.0-like Clang IDE v%s\n", VERSION);
    fprintf(stdout, "Usage: %s [OPTIONS]\n\n", program_name);
    fprintf(stdout, "Options:\n");
    fprintf(stdout, "  --mem SIZE        Simulate memory allocation (default: 512M)\n");
    fprintf(stdout, "  --diskimage FILE  Simulate disk image for file operations\n");
    fprintf(stdout, "  --iso FILE        Mount ISO file as virtual CD/DVD\n");
    fprintf(stdout, "  --arch ARCH       Target architecture (x86, arm, etc.)\n");
    fprintf(stdout, "  -h, --help        Show this help message\n");
    fprintf(stdout, "  -v, --version     Show version information\n\n");
    fprintf(stdout, "Interactive Mode:\n");
    fprintf(stdout, "  If no files are specified, ToubiC starts in interactive mode\n");
    fprintf(stdout, "  with a text-based menu system similar to Turbo C 2.0.\n\n");
    fprintf(stdout, "Examples:\n");
    fprintf(stdout, "  %s --mem 1G --arch x86\n", program_name);
    fprintf(stdout, "  %s --diskimage project.img --iso libs.iso\n", program_name);
    fflush(stdout);
}

int parse_arguments(int argc, char *argv[], toubiC_config_t *config) {
    static struct option long_options[] = {
        {"mem", required_argument, 0, 'm'},
        {"diskimage", required_argument, 0, 'd'},
        {"iso", required_argument, 0, 'i'},
        {"arch", required_argument, 0, 'a'},
        {"help", no_argument, 0, 'h'},
        {"version", no_argument, 0, 'v'},
        {0, 0, 0, 0}
    };

    // Initialize default config
    strcpy(config->memory_size, "512M");
    strcpy(config->architecture, "x86");
    config->disk_image[0] = '\0';
    config->iso_file[0] = '\0';
    config->interactive_mode = 1;

    int option_index = 0;
    int c;

    while ((c = getopt_long(argc, argv, "m:d:i:a:hv", long_options, &option_index)) != -1) {
        switch (c) {
            case 'm':
                strncpy(config->memory_size, optarg, sizeof(config->memory_size) - 1);
                config->memory_size[sizeof(config->memory_size) - 1] = '\0';
                break;
            case 'd':
                strncpy(config->disk_image, optarg, sizeof(config->disk_image) - 1);
                config->disk_image[sizeof(config->disk_image) - 1] = '\0';
                break;
            case 'i':
                strncpy(config->iso_file, optarg, sizeof(config->iso_file) - 1);
                config->iso_file[sizeof(config->iso_file) - 1] = '\0';
                break;
            case 'a':
                strncpy(config->architecture, optarg, sizeof(config->architecture) - 1);
                config->architecture[sizeof(config->architecture) - 1] = '\0';
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'v':
                fprintf(stdout, "ToubiC version %s\n", VERSION);
                fprintf(stdout, "Built with mcc (Mini C Compiler) and AHTUI framework\n");
                fflush(stdout);
                return 0;
            case '?':
                fprintf(stderr, "Unknown option. Use --help for usage information.\n");
                return -1;
            default:
                return -1;
        }
    }

    return 1; // Continue execution
}

void init_ide(toubiC_ide_t *ide) {
    // Initialize console and UI
    ahcon_init();
    ahtui_init();
    
    // Get screen dimensions
    output_get_screen_size(&ide->screen_width, &ide->screen_height);
    
    // Set console title
    ahcon_set_title("ToubiC - Turbo C 2.0-like IDE");
    
    // Initialize project data
    char current_dir[MAX_PATH_LEN];
    getcwd(current_dir, sizeof(current_dir));
    ide->project_data.current_project = project_create("Untitled", current_dir);
    ide->project_data.editor = editor_create(0, 2, ide->screen_width, ide->screen_height - 4);
    ide->project_data.last_compile_result = NULL;
    ide->project_data.current_executable[0] = '\0';
    
    // Set initial state
    ide->current_state = STATE_MAIN_MENU;
}

void cleanup_ide(toubiC_ide_t *ide) {
    // Clean up project data
    if (ide->project_data.current_project) {
        project_destroy(ide->project_data.current_project);
    }
    
    if (ide->project_data.editor) {
        editor_destroy(ide->project_data.editor);
    }
    
    if (ide->project_data.last_compile_result) {
        compiler_free_result(ide->project_data.last_compile_result);
    }
    
    // Clean up UI
    ahtui_cleanup();
    ahcon_shutdown();
}

void display_main_menu(toubiC_ide_t *ide) {
    output_clear();
    output_move_cursor(0, 0);
    
    // Draw title bar
    output_set_color(COLOR_WHITE);
    output_set_background_color(COLOR_BLUE);
    output_printf("%-*s", ide->screen_width, "ToubiC - Turbo C 2.0-like IDE");
    output_reset_attributes();
    
    // Draw main menu
    output_move_cursor(10, 5);
    output_set_color(COLOR_YELLOW);
    output_print("ToubiC Main Menu:");
    output_reset_attributes();
    
    output_move_cursor(12, 7);
    output_print("1. Open Project");
    output_move_cursor(12, 8);
    output_print("2. Create New File");
    output_move_cursor(12, 9);
    output_print("3. Compile Code");
    output_move_cursor(12, 10);
    output_print("4. Run Program");
    output_move_cursor(12, 11);
    output_print("5. Debug Program");
    output_move_cursor(12, 12);
    output_print("6. Exit");
    
    output_move_cursor(10, 14);
    output_print("Choose option: ");
}

void handle_main_menu_input(toubiC_ide_t *ide, char key) {
    switch (key) {
        case '1':
            output_print("Opening project...\n");
            // Scan current directory for C files
            project_scan_directory(ide->project_data.current_project);
            if (project_get_source_count(ide->project_data.current_project) > 0) {
                // Load first source file into editor
                char *file_path = project_get_current_file_path(ide->project_data.current_project);
                if (file_path) {
                    editor_load_file(ide->project_data.editor, file_path);
                    free(file_path);
                }
                ide->current_state = STATE_EDITOR;
            } else {
                output_print("No C source files found in current directory.\n");
                usleep(1000000); // Wait 1 second
            }
            break;
        case '2':
            output_print("Creating new file...\n");
            ide->current_state = STATE_EDITOR;
            break;
        case '3':
            output_print("Compiling code...\n");
            ide->current_state = STATE_COMPILE_OUTPUT;
            break;
        case '4':
            output_print("Running program...\n");
            if (ide->project_data.current_executable[0] != '\0') {
                char *output;
                int exit_code = compiler_run_program(ide->project_data.current_executable, &output);
                output_printf("Program output:\n%s\nExit code: %d\n", 
                             output ? output : "(no output)", exit_code);
                free(output);
                usleep(2000000); // Wait 2 seconds
            } else {
                output_print("No executable found. Compile first.\n");
                usleep(1000000);
            }
            break;
        case '5':
            output_print("Starting debugger...\n");
            ide->current_state = STATE_DEBUG_MODE;
            break;
        case '6':
            ahtui_quit();
            break;
        default:
            output_print("Invalid option. Please try again.\n");
            break;
    }
}

void display_editor(toubiC_ide_t *ide) {
    output_clear();
    output_move_cursor(0, 0);
    
    // Draw title bar
    output_set_color(COLOR_WHITE);
    output_set_background_color(COLOR_BLUE);
    
    char title_bar[256];
    const char *current_file = editor_get_filename(ide->project_data.editor);
    if (current_file && current_file[0] != '\0') {
        snprintf(title_bar, sizeof(title_bar), "Editing File: %s%s", 
                current_file, editor_is_modified(ide->project_data.editor) ? " *" : "");
    } else {
        strcpy(title_bar, "Editing File: untitled.c");
    }
    
    output_printf("%-*s", ide->screen_width, title_bar);
    output_reset_attributes();
    
    // Draw separator line
    output_move_cursor(0, 1);
    for (int i = 0; i < ide->screen_width; i++) {
        output_print_char('-');
    }
    
    // Render the editor
    editor_render(ide->project_data.editor);
    
    // Draw status line at bottom
    output_move_cursor(0, ide->screen_height - 2);
    for (int i = 0; i < ide->screen_width; i++) {
        output_print_char('-');
    }
    
    output_move_cursor(0, ide->screen_height - 1);
    output_set_color(COLOR_WHITE);
    output_set_background_color(COLOR_BLACK);
    output_print("F5=Compile  F1=Help  ESC=Menu  F10=Save");
    output_reset_attributes();
}

void handle_editor_input(toubiC_ide_t *ide, int key) {
    switch (key) {
        case KEY_ESCAPE:
            ide->current_state = STATE_MAIN_MENU;
            break;
        case KEY_F1:
            // Show help
            break;
        case KEY_F5:
            ide->current_state = STATE_COMPILE_OUTPUT;
            break;
        case KEY_F10:
            // Save file
            {
                const char *filename = editor_get_filename(ide->project_data.editor);
                if (!filename || filename[0] == '\0') {
                    // Save as new file
                    editor_save_file(ide->project_data.editor, "untitled.c");
                } else {
                    editor_save_file(ide->project_data.editor, NULL);
                }
            }
            break;
        case KEY_UP:
            editor_move_cursor(ide->project_data.editor, 0, -1);
            break;
        case KEY_DOWN:
            editor_move_cursor(ide->project_data.editor, 0, 1);
            break;
        case KEY_LEFT:
            editor_move_cursor(ide->project_data.editor, -1, 0);
            break;
        case KEY_RIGHT:
            editor_move_cursor(ide->project_data.editor, 1, 0);
            break;
        case KEY_BACKSPACE:
            editor_delete_char(ide->project_data.editor);
            break;
        case KEY_ENTER:
            editor_insert_newline(ide->project_data.editor);
            break;
        default:
            // Handle regular text input
            if (key >= 32 && key <= 126) {
                editor_insert_char(ide->project_data.editor, (char)key);
            }
            break;
    }
}

void display_compile_output(toubiC_ide_t *ide) {
    output_clear();
    output_move_cursor(0, 0);
    
    // Draw title bar
    output_set_color(COLOR_WHITE);
    output_set_background_color(COLOR_BLUE);
    output_printf("%-*s", ide->screen_width, "Compilation Output");
    output_reset_attributes();
    
    output_move_cursor(2, 3);
    output_set_color(COLOR_GREEN);
    output_print("Compiling with mcc...\n");
    output_reset_attributes();
    
    // Perform actual compilation
    const char *current_file = editor_get_filename(ide->project_data.editor);
    if (current_file && current_file[0] != '\0') {
        // Save current file first
        editor_save_file(ide->project_data.editor, NULL);
        
        // Set up compilation options
        compile_options_t *options = compiler_create_default_options();
        
        // Set output executable name
        strcpy(ide->project_data.current_executable, "program");
        
        // Clean up previous result
        if (ide->project_data.last_compile_result) {
            compiler_free_result(ide->project_data.last_compile_result);
        }
        
        // Compile the file
        ide->project_data.last_compile_result = compiler_compile_file(current_file, 
                                                                     ide->project_data.current_executable, 
                                                                     options);
        
        compiler_free_options(options);
        
        // Display results
        if (compile_result_success(ide->project_data.last_compile_result)) {
            output_move_cursor(2, 7);
            output_set_color(COLOR_GREEN);
            output_print("Compilation successful!\n");
            output_reset_attributes();
        } else {
            output_move_cursor(2, 7);
            output_set_color(COLOR_RED);
            output_print("Compilation failed!\n");
            output_reset_attributes();
            
            // Display errors
            const compile_error_t *error = compile_result_error_list(ide->project_data.last_compile_result);
            int line = 9;
            while (error && line < ide->screen_height - 3) {
                output_move_cursor(2, line);
                output_set_color(COLOR_RED);
                output_printf("%s:%d:%d: %s\n", error->filename, error->line_number, 
                             error->column, error->message);
                output_reset_attributes();
                error = error->next;
                line++;
            }
        }
    } else {
        output_move_cursor(2, 7);
        output_set_color(COLOR_RED);
        output_print("No file to compile!\n");
        output_reset_attributes();
    }
    
    output_move_cursor(2, ide->screen_height - 2);
    output_print("Press Enter to return to editor, R to run program...");
}

void handle_compile_output_input(toubiC_ide_t *ide, char key) {
    switch (key) {
        case '\r':
        case '\n':
            ide->current_state = STATE_EDITOR;
            break;
        case 'r':
        case 'R':
            // Run the compiled program
            if (ide->project_data.current_executable[0] != '\0') {
                char *output;
                int exit_code = compiler_run_program(ide->project_data.current_executable, &output);
                output_move_cursor(2, 11);
                output_printf("Program output:\n%s\nExit code: %d\n", 
                             output ? output : "(no output)", exit_code);
                free(output);
                usleep(2000000); // Wait 2 seconds
            } else {
                output_move_cursor(2, 11);
                output_print("No executable found.\n");
                usleep(1000000);
            }
            break;
        case 27: // ESC key
            ide->current_state = STATE_MAIN_MENU;
            break;
    }
}

void run_ide_main_loop(toubiC_ide_t *ide) {
    while (1) {
        // Display current state
        switch (ide->current_state) {
            case STATE_MAIN_MENU:
                display_main_menu(ide);
                break;
            case STATE_EDITOR:
                display_editor(ide);
                break;
            case STATE_COMPILE_OUTPUT:
                display_compile_output(ide);
                break;
            case STATE_DEBUG_MODE:
                // TODO: Implement debug mode
                output_clear();
                output_move_cursor(10, 10);
                output_print("Debug mode not implemented yet. Press ESC to return.");
                break;
            case STATE_FILE_BROWSER:
                // TODO: Implement file browser
                output_clear();
                output_move_cursor(10, 10);
                output_print("File browser not implemented yet. Press ESC to return.");
                break;
        }
        
        // Handle input
        int key = input_get_special_key(&key);
        if (key == 0) {
            char ch = input_get_key();
            if (ch != 0) {
                switch (ide->current_state) {
                    case STATE_MAIN_MENU:
                        handle_main_menu_input(ide, ch);
                        break;
                    case STATE_COMPILE_OUTPUT:
                        handle_compile_output_input(ide, ch);
                        break;
                    case STATE_EDITOR:
                        if (ch >= 32 && ch <= 126) {
                            editor_insert_char(ide->project_data.editor, ch);
                        } else if (ch == '\r' || ch == '\n') {
                            editor_insert_newline(ide->project_data.editor);
                        } else if (ch == 8 || ch == 127) { // Backspace or DEL
                            editor_delete_char(ide->project_data.editor);
                        } else if (ch == 27) { // ESC
                            ide->current_state = STATE_MAIN_MENU;
                        }
                        break;
                    case STATE_DEBUG_MODE:
                    case STATE_FILE_BROWSER:
                        if (ch == 27) { // ESC
                            ide->current_state = STATE_MAIN_MENU;
                        }
                        break;
                }
            }
        } else {
            switch (ide->current_state) {
                case STATE_EDITOR:
                    handle_editor_input(ide, key);
                    break;
                case STATE_MAIN_MENU:
                case STATE_COMPILE_OUTPUT:
                case STATE_DEBUG_MODE:
                case STATE_FILE_BROWSER:
                    // These states don't handle special keys
                    break;
            }
        }
        
        // Check if we should quit
        event_t event = ahtui_poll_event();
        if (event.type == EVENT_QUIT) {
            break;
        }
        
        // Small delay to prevent excessive CPU usage
        usleep(10000); // 10ms
    }
}

int main(int argc, char *argv[]) {
    // Test basic output first
    fprintf(stderr, "DEBUG: ToubiC starting...\n");
    fflush(stderr);
    
    toubiC_ide_t ide;
    int parse_result = parse_arguments(argc, argv, &ide.config);
    
    if (parse_result <= 0) {
        return parse_result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    
    fprintf(stderr, "Starting ToubiC IDE...\n");
    fprintf(stderr, "Memory: %s, Architecture: %s\n", 
           ide.config.memory_size, ide.config.architecture);
    
    if (strlen(ide.config.disk_image) > 0) {
        fprintf(stderr, "Disk Image: %s\n", ide.config.disk_image);
    }
    
    if (strlen(ide.config.iso_file) > 0) {
        fprintf(stderr, "ISO File: %s\n", ide.config.iso_file);
    }
    
    // Initialize the IDE
    init_ide(&ide);
    
    // Run the main IDE loop
    run_ide_main_loop(&ide);
    
    // Cleanup
    cleanup_ide(&ide);
    
    fprintf(stderr, "ToubiC IDE terminated.\n");
    return EXIT_SUCCESS;
}

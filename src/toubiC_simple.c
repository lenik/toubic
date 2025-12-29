#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <sys/wait.h>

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

void print_usage(const char *program_name) {
    printf("ToubiC: Turbo C 2.0-like Clang IDE v%s\n", VERSION);
    printf("Usage: %s [OPTIONS]\n\n", program_name);
    printf("Options:\n");
    printf("  --mem SIZE        Simulate memory allocation (default: 512M)\n");
    printf("  --diskimage FILE  Simulate disk image for file operations\n");
    printf("  --iso FILE        Mount ISO file as virtual CD/DVD\n");
    printf("  --arch ARCH       Target architecture (x86, arm, etc.)\n");
    printf("  -h, --help        Show this help message\n");
    printf("  -v, --version     Show version information\n\n");
    printf("Interactive Mode:\n");
    printf("  If no files are specified, ToubiC starts in interactive mode\n");
    printf("  with a text-based menu system similar to Turbo C 2.0.\n\n");
    printf("Examples:\n");
    printf("  %s --mem 1G --arch x86\n", program_name);
    printf("  %s --diskimage project.img --iso libs.iso\n", program_name);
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
                printf("ToubiC version %s\n", VERSION);
                printf("Built with mcc (Mini C Compiler) backend\n");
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

void display_main_menu() {
    printf("\033[2J\033[H"); // Clear screen and move cursor to home
    printf("=====================================\n");
    printf("    ToubiC - Turbo C 2.0-like IDE    \n");
    printf("=====================================\n\n");
    printf("Main Menu:\n");
    printf("1. Open Project\n");
    printf("2. Create New File\n");
    printf("3. Compile Code\n");
    printf("4. Run Program\n");
    printf("5. Debug Program\n");
    printf("6. Exit\n\n");
    printf("Choose option (1-6): ");
    fflush(stdout);
}

int compile_file(const char *filename) {
    if (!filename) return -1;
    
    char command[1024];
    
    // Try mcc first, fallback to gcc
    snprintf(command, sizeof(command), "./mcc/mcc -o program %s 2>/dev/null || gcc -std=c17 -O2 -o program %s", filename, filename);
    
    printf("Compiling %s...\n", filename);
    int result = system(command);
    
    if (result == 0) {
        printf("Compilation successful!\n");
        return 0;
    } else {
        printf("Compilation failed with exit code: %d\n", WEXITSTATUS(result));
        return -1;
    }
}

int run_program() {
    if (access("./program", X_OK) != 0) {
        printf("No executable found. Please compile first.\n");
        return -1;
    }
    
    printf("Running program...\n");
    printf("--- Program Output ---\n");
    int result = system("./program");
    printf("\n--- End Output ---\n");
    printf("Program exited with code: %d\n", WEXITSTATUS(result));
    return 0;
}

void simple_editor(const char *filename) {
    printf("Simple Text Editor\n");
    printf("==================\n");
    printf("File: %s\n\n", filename ? filename : "untitled.c");
    
    if (filename && access(filename, R_OK) == 0) {
        printf("Current file contents:\n");
        printf("----------------------\n");
        char command[512];
        snprintf(command, sizeof(command), "cat %s", filename);
        system(command);
        printf("\n----------------------\n");
    } else {
        printf("Creating new file...\n");
        if (!filename) filename = "untitled.c";
        
        FILE *file = fopen(filename, "w");
        if (file) {
            fprintf(file, "#include <stdio.h>\n\n");
            fprintf(file, "int main() {\n");
            fprintf(file, "    printf(\"Hello, World!\\n\");\n");
            fprintf(file, "    return 0;\n");
            fprintf(file, "}\n");
            fclose(file);
            printf("Created sample C program in %s\n", filename);
        }
    }
    
    printf("\nPress Enter to continue...");
    getchar();
}

void run_ide_loop(toubiC_config_t *config) {
    char choice;
    char filename[256] = "hello.c";
    char input_buffer[10];
    
    while (1) {
        display_main_menu();
        
        if (fgets(input_buffer, sizeof(input_buffer), stdin) == NULL) {
            printf("Invalid input. Please try again.\n");
            continue;
        }
        
        choice = input_buffer[0];
        
        switch (choice) {
            case '1':
                printf("Opening project in current directory...\n");
                system("ls -la *.c *.h 2>/dev/null || echo 'No C files found'");
                printf("\nPress Enter to continue...");
                getchar(); getchar();
                break;
                
            case '2':
                printf("Enter filename (or press Enter for 'hello.c'): ");
                if (fgets(filename, sizeof(filename), stdin)) {
                    // Remove newline
                    filename[strcspn(filename, "\n")] = 0;
                    if (strlen(filename) == 0) {
                        strcpy(filename, "hello.c");
                    }
                }
                simple_editor(filename);
                break;
                
            case '3':
                printf("Compiling %s...\n", filename);
                compile_file(filename);
                printf("\nPress Enter to continue...");
                getchar(); getchar();
                break;
                
            case '4':
                run_program();
                printf("\nPress Enter to continue...");
                getchar(); getchar();
                break;
                
            case '5':
                printf("Debug mode not implemented yet.\n");
                printf("Press Enter to continue...");
                getchar(); getchar();
                break;
                
            case '6':
                printf("Goodbye!\n");
                return;
                
            default:
                printf("Invalid option. Please choose 1-6.\n");
                printf("Press Enter to continue...");
                getchar(); getchar();
                break;
        }
    }
}

int main(int argc, char *argv[]) {
    toubiC_config_t config;
    int parse_result = parse_arguments(argc, argv, &config);
    
    if (parse_result <= 0) {
        return parse_result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    
    printf("Starting ToubiC IDE...\n");
    printf("Memory: %s, Architecture: %s\n", config.memory_size, config.architecture);
    
    if (strlen(config.disk_image) > 0) {
        printf("Disk Image: %s\n", config.disk_image);
    }
    
    if (strlen(config.iso_file) > 0) {
        printf("ISO File: %s\n", config.iso_file);
    }
    
    printf("\nPress Enter to start the IDE...");
    getchar();
    
    run_ide_loop(&config);
    
    printf("ToubiC IDE terminated.\n");
    return EXIT_SUCCESS;
}

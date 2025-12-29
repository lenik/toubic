#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include "compiler.h"
#include "ahcon.h"

#define MAX_COMMAND_LEN 2048
#define MAX_OUTPUT_LEN 8192


static char* read_file_content(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return NULL;
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *content = malloc(size + 1);
    if (!content) {
        fclose(file);
        return NULL;
    }
    
    fread(content, 1, size, file);
    content[size] = '\0';
    fclose(file);
    
    return content;
}

static int execute_command(const char *command, char **output, char **errors) {
    FILE *fp;
    char temp_stdout[256], temp_stderr[256];
    char buffer[1024];
    int status;
    
    // Create temporary files for stdout and stderr
    sprintf(temp_stdout, "/tmp/mcc_stdout_%d", getpid());
    sprintf(temp_stderr, "/tmp/mcc_stderr_%d", getpid());
    
    // Redirect output to temporary files
    char full_command[MAX_COMMAND_LEN];
    snprintf(full_command, sizeof(full_command), "%s > %s 2> %s", 
             command, temp_stdout, temp_stderr);
    
    // Execute command
    status = system(full_command);
    
    // Read stdout
    *output = read_file_content(temp_stdout);
    if (!*output) {
        *output = malloc(1);
        (*output)[0] = '\0';
    }
    
    // Read stderr
    *errors = read_file_content(temp_stderr);
    if (!*errors) {
        *errors = malloc(1);
        (*errors)[0] = '\0';
    }
    
    // Clean up temporary files
    unlink(temp_stdout);
    unlink(temp_stderr);
    
    // Simple exit status check - return 0 for success, 1 for failure
    return (status == 0) ? 0 : 1;
}

static compile_error_t* parse_error_line(const char *error_line) {
    compile_error_t *error = malloc(sizeof(compile_error_t));
    if (!error) return NULL;
    
    // Initialize error structure
    error->filename[0] = '\0';
    error->line_number = 0;
    error->column = 0;
    error->message[0] = '\0';
    error->type = ERROR_TYPE_ERROR;
    error->next = NULL;
    
    // Parse error format: filename:line:column: type: message
    // Example: "test.c:5:10: error: expected ';' before 'return'"
    
    const char *ptr = error_line;
    char *colon1, *colon2, *colon3;
    
    // Find first colon (after filename)
    colon1 = strchr(ptr, ':');
    if (!colon1) {
        // No standard format, treat as generic error
        strncpy(error->message, error_line, sizeof(error->message) - 1);
        error->message[sizeof(error->message) - 1] = '\0';
        return error;
    }
    
    // Extract filename
    size_t filename_len = colon1 - ptr;
    if (filename_len >= sizeof(error->filename)) {
        filename_len = sizeof(error->filename) - 1;
    }
    strncpy(error->filename, ptr, filename_len);
    error->filename[filename_len] = '\0';
    
    // Find second colon (after line number)
    colon2 = strchr(colon1 + 1, ':');
    if (!colon2) {
        strncpy(error->message, colon1 + 1, sizeof(error->message) - 1);
        error->message[sizeof(error->message) - 1] = '\0';
        return error;
    }
    
    // Extract line number
    error->line_number = atoi(colon1 + 1);
    
    // Find third colon (after column)
    colon3 = strchr(colon2 + 1, ':');
    if (!colon3) {
        strncpy(error->message, colon2 + 1, sizeof(error->message) - 1);
        error->message[sizeof(error->message) - 1] = '\0';
        return error;
    }
    
    // Extract column
    error->column = atoi(colon2 + 1);
    
    // Skip whitespace after third colon
    ptr = colon3 + 1;
    while (*ptr == ' ' || *ptr == '\t') ptr++;
    
    // Determine error type
    if (strncmp(ptr, "error:", 6) == 0) {
        error->type = ERROR_TYPE_ERROR;
        ptr += 6;
    } else if (strncmp(ptr, "warning:", 8) == 0) {
        error->type = ERROR_TYPE_WARNING;
        ptr += 8;
    } else if (strncmp(ptr, "note:", 5) == 0) {
        error->type = ERROR_TYPE_NOTE;
        ptr += 5;
    }
    
    // Skip whitespace before message
    while (*ptr == ' ' || *ptr == '\t') ptr++;
    
    // Extract message
    strncpy(error->message, ptr, sizeof(error->message) - 1);
    error->message[sizeof(error->message) - 1] = '\0';
    
    // Remove trailing newline
    size_t msg_len = strlen(error->message);
    if (msg_len > 0 && error->message[msg_len - 1] == '\n') {
        error->message[msg_len - 1] = '\0';
    }
    
    return error;
}

static compile_error_t* parse_errors(const char *error_text, int *error_count) {
    if (!error_text || !error_count) return NULL;
    
    compile_error_t *first_error = NULL;
    compile_error_t *last_error = NULL;
    *error_count = 0;
    
    char *error_copy = strdup(error_text);
    if (!error_copy) return NULL;
    
    char *line = strtok(error_copy, "\n");
    while (line) {
        // Skip empty lines and lines that don't look like errors
        if (strlen(line) > 0 && (strchr(line, ':') != NULL)) {
            compile_error_t *error = parse_error_line(line);
            if (error) {
                if (!first_error) {
                    first_error = error;
                    last_error = error;
                } else {
                    last_error->next = error;
                    last_error = error;
                }
                (*error_count)++;
            }
        }
        line = strtok(NULL, "\n");
    }
    
    free(error_copy);
    return first_error;
}

compile_result_t* compiler_compile_file(const char *source_file, const char *output_file, const compile_options_t *options) {
    if (!source_file) return NULL;
    
    compile_result_t *result = malloc(sizeof(compile_result_t));
    if (!result) return NULL;
    
    // Initialize result
    result->success = 0;
    result->output = NULL;
    result->errors = NULL;
    result->error_count = 0;
    result->error_list = NULL;
    
    // Build mcc command
    char command[MAX_COMMAND_LEN];
    int pos = 0;
    
    // Start with mcc executable path
    pos += snprintf(command + pos, sizeof(command) - pos, "./mcc/mcc");
    
    // Add standard
    if (options && options->standard[0]) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -std=%s", options->standard);
    } else {
        pos += snprintf(command + pos, sizeof(command) - pos, " -std=c17");
    }
    
    // Add optimization level
    if (options && options->optimization_level >= 0) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -O%d", options->optimization_level);
    } else {
        pos += snprintf(command + pos, sizeof(command) - pos, " -O2");
    }
    
    // Add debug info
    if (options && options->debug_info) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -g");
    }
    
    // Add warnings
    if (options && options->enable_warnings) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -Wall -Wextra");
    }
    
    // Add include directories
    if (options && options->include_dirs) {
        for (int i = 0; options->include_dirs[i]; i++) {
            pos += snprintf(command + pos, sizeof(command) - pos, " -I%s", options->include_dirs[i]);
        }
    }
    
    // Add library directories
    if (options && options->library_dirs) {
        for (int i = 0; options->library_dirs[i]; i++) {
            pos += snprintf(command + pos, sizeof(command) - pos, " -L%s", options->library_dirs[i]);
        }
    }
    
    // Add libraries
    if (options && options->libraries) {
        for (int i = 0; options->libraries[i]; i++) {
            pos += snprintf(command + pos, sizeof(command) - pos, " -l%s", options->libraries[i]);
        }
    }
    
    // Add output file
    if (output_file) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -o %s", output_file);
    }
    
    // Add source file
    pos += snprintf(command + pos, sizeof(command) - pos, " %s", source_file);
    
    // Execute compilation
    int exit_code = execute_command(command, &result->output, &result->errors);
    result->success = (exit_code == 0);
    
    // Parse errors if compilation failed
    if (!result->success && result->errors) {
        result->error_list = parse_errors(result->errors, &result->error_count);
    }
    
    return result;
}

compile_result_t* compiler_compile_project(const char **source_files, int file_count, const char *output_file, const compile_options_t *options) {
    if (!source_files || file_count <= 0) return NULL;
    
    compile_result_t *result = malloc(sizeof(compile_result_t));
    if (!result) return NULL;
    
    // Initialize result
    result->success = 0;
    result->output = NULL;
    result->errors = NULL;
    result->error_count = 0;
    result->error_list = NULL;
    
    // Build mcc command for multiple files
    char command[MAX_COMMAND_LEN];
    int pos = 0;
    
    // Start with mcc executable path
    pos += snprintf(command + pos, sizeof(command) - pos, "./mcc/mcc");
    
    // Add options (same as single file compilation)
    if (options && options->standard[0]) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -std=%s", options->standard);
    } else {
        pos += snprintf(command + pos, sizeof(command) - pos, " -std=c17");
    }
    
    if (options && options->optimization_level >= 0) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -O%d", options->optimization_level);
    } else {
        pos += snprintf(command + pos, sizeof(command) - pos, " -O2");
    }
    
    if (options && options->debug_info) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -g");
    }
    
    if (options && options->enable_warnings) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -Wall -Wextra");
    }
    
    // Add include/library directories and libraries
    if (options && options->include_dirs) {
        for (int i = 0; options->include_dirs[i]; i++) {
            pos += snprintf(command + pos, sizeof(command) - pos, " -I%s", options->include_dirs[i]);
        }
    }
    
    if (options && options->library_dirs) {
        for (int i = 0; options->library_dirs[i]; i++) {
            pos += snprintf(command + pos, sizeof(command) - pos, " -L%s", options->library_dirs[i]);
        }
    }
    
    if (options && options->libraries) {
        for (int i = 0; options->libraries[i]; i++) {
            pos += snprintf(command + pos, sizeof(command) - pos, " -l%s", options->libraries[i]);
        }
    }
    
    // Add output file
    if (output_file) {
        pos += snprintf(command + pos, sizeof(command) - pos, " -o %s", output_file);
    }
    
    // Add all source files
    for (int i = 0; i < file_count; i++) {
        pos += snprintf(command + pos, sizeof(command) - pos, " %s", source_files[i]);
        if (pos >= sizeof(command) - 100) {
            // Command too long, truncate
            break;
        }
    }
    
    // Execute compilation
    int exit_code = execute_command(command, &result->output, &result->errors);
    result->success = (exit_code == 0);
    
    // Parse errors if compilation failed
    if (!result->success && result->errors) {
        result->error_list = parse_errors(result->errors, &result->error_count);
    }
    
    return result;
}

int compiler_run_program(const char *executable, char **output) {
    if (!executable) return -1;
    
    // Check if executable exists and is executable
    struct stat st;
    if (stat(executable, &st) != 0 || !(st.st_mode & S_IXUSR)) {
        return -1;
    }
    
    // Execute the program
    char command[MAX_COMMAND_LEN];
    snprintf(command, sizeof(command), "./%s", executable);
    
    char *errors;
    int exit_code = execute_command(command, output, &errors);
    
    // If there were errors, append them to output
    if (errors && strlen(errors) > 0) {
        size_t output_len = *output ? strlen(*output) : 0;
        size_t errors_len = strlen(errors);
        
        *output = realloc(*output, output_len + errors_len + 20);
        if (*output) {
            if (output_len > 0) {
                strcat(*output, "\n--- Errors ---\n");
            }
            strcat(*output, errors);
        }
    }
    
    free(errors);
    return exit_code;
}

void compiler_free_result(compile_result_t *result) {
    if (!result) return;
    
    free(result->output);
    free(result->errors);
    
    // Free error list
    compile_error_t *error = result->error_list;
    while (error) {
        compile_error_t *next = error->next;
        free(error);
        error = next;
    }
    
    free(result);
}

compile_options_t* compiler_create_default_options(void) {
    compile_options_t *options = malloc(sizeof(compile_options_t));
    if (!options) return NULL;
    
    strcpy(options->standard, "c17");
    options->optimization_level = 2;
    options->debug_info = 1;
    options->enable_warnings = 1;
    options->include_dirs = NULL;
    options->library_dirs = NULL;
    options->libraries = NULL;
    
    return options;
}

void compiler_free_options(compile_options_t *options) {
    if (!options) return;
    
    // Free string arrays
    if (options->include_dirs) {
        for (int i = 0; options->include_dirs[i]; i++) {
            free(options->include_dirs[i]);
        }
        free(options->include_dirs);
    }
    
    if (options->library_dirs) {
        for (int i = 0; options->library_dirs[i]; i++) {
            free(options->library_dirs[i]);
        }
        free(options->library_dirs);
    }
    
    if (options->libraries) {
        for (int i = 0; options->libraries[i]; i++) {
            free(options->libraries[i]);
        }
        free(options->libraries);
    }
    
    free(options);
}

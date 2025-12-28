#ifndef COMPILER_H
#define COMPILER_H

typedef enum {
    ERROR_TYPE_ERROR,
    ERROR_TYPE_WARNING,
    ERROR_TYPE_NOTE
} error_type_t;

typedef struct compile_error_s {
    char filename[256];
    int line_number;
    int column;
    char message[512];
    error_type_t type;
    struct compile_error_s *next;
} compile_error_t;

typedef struct compile_result_s {
    int success;
    char *output;
    char *errors;
    int error_count;
    compile_error_t *error_list;
} compile_result_t;

typedef struct {
    char standard[16];          // C standard (c11, c17, etc.)
    int optimization_level;     // 0-3
    int debug_info;            // 1 to include debug info
    int enable_warnings;       // 1 to enable warnings
    char **include_dirs;       // NULL-terminated array of include directories
    char **library_dirs;       // NULL-terminated array of library directories
    char **libraries;          // NULL-terminated array of libraries to link
} compile_options_t;

/**
 * Compile a single C source file using mcc
 * @param source_file Path to source file
 * @param output_file Path for output executable (NULL for default)
 * @param options Compilation options (NULL for defaults)
 * @return Compilation result structure
 */
compile_result_t* compiler_compile_file(const char *source_file, const char *output_file, const compile_options_t *options);

/**
 * Compile multiple C source files into a single executable
 * @param source_files Array of source file paths
 * @param file_count Number of source files
 * @param output_file Path for output executable
 * @param options Compilation options (NULL for defaults)
 * @return Compilation result structure
 */
compile_result_t* compiler_compile_project(const char **source_files, int file_count, const char *output_file, const compile_options_t *options);

/**
 * Run a compiled executable and capture output
 * @param executable Path to executable
 * @param output Pointer to store program output (caller must free)
 * @return Exit code of program
 */
int compiler_run_program(const char *executable, char **output);

/**
 * Free compilation result structure
 * @param result Result to free
 */
void compiler_free_result(compile_result_t *result);

/**
 * Create default compilation options
 * @return Default options structure (caller must free)
 */
compile_options_t* compiler_create_default_options(void);

/**
 * Free compilation options structure
 * @param options Options to free
 */
void compiler_free_options(compile_options_t *options);

/* Accessors for compile_result_t */
static inline int compile_result_success(const compile_result_t *result) {
    return result ? ((compile_result_t*)result)->success : 0;
}

static inline const char* compile_result_output(const compile_result_t *result) {
    return result ? ((compile_result_t*)result)->output : NULL;
}

static inline const char* compile_result_errors(const compile_result_t *result) {
    return result ? ((compile_result_t*)result)->errors : NULL;
}

static inline int compile_result_error_count(const compile_result_t *result) {
    return result ? ((compile_result_t*)result)->error_count : 0;
}

static inline const compile_error_t* compile_result_error_list(const compile_result_t *result) {
    return result ? ((compile_result_t*)result)->error_list : NULL;
}

#endif /* COMPILER_H */

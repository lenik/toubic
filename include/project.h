#ifndef PROJECT_H
#define PROJECT_H

typedef struct project_s project_t;

/**
 * Create a new project
 * @param name Project name
 * @param path Project directory path
 * @return New project instance or NULL on failure
 */
project_t* project_create(const char *name, const char *path);

/**
 * Destroy project and free memory
 * @param project Project to destroy
 */
void project_destroy(project_t *project);

/**
 * Scan project directory for C source and header files
 * @param project Project instance
 * @return 0 on success, -1 on failure
 */
int project_scan_directory(project_t *project);

/**
 * Add a file to the project
 * @param project Project instance
 * @param filename File to add (relative to project path)
 * @return 0 on success, -1 on failure
 */
int project_add_file(project_t *project, const char *filename);

/**
 * Remove a file from the project
 * @param project Project instance
 * @param filename File to remove
 * @return 0 on success, -1 on failure
 */
int project_remove_file(project_t *project, const char *filename);

/**
 * Get project name
 * @param project Project instance
 * @return Project name or NULL
 */
const char* project_get_name(const project_t *project);

/**
 * Get project path
 * @param project Project instance
 * @return Project path or NULL
 */
const char* project_get_path(const project_t *project);

/**
 * Get number of source files in project
 * @param project Project instance
 * @return Number of source files
 */
int project_get_source_count(const project_t *project);

/**
 * Get number of header files in project
 * @param project Project instance
 * @return Number of header files
 */
int project_get_header_count(const project_t *project);

/**
 * Get source file name by index
 * @param project Project instance
 * @param index File index
 * @return Filename or NULL
 */
const char* project_get_source_file(const project_t *project, int index);

/**
 * Get header file name by index
 * @param project Project instance
 * @param index File index
 * @return Filename or NULL
 */
const char* project_get_header_file(const project_t *project, int index);

/**
 * Get current file index
 * @param project Project instance
 * @return Current file index or -1 if none
 */
int project_get_current_file_index(const project_t *project);

/**
 * Set current file index
 * @param project Project instance
 * @param index File index to set as current
 */
void project_set_current_file_index(project_t *project, int index);

/**
 * Get current file name
 * @param project Project instance
 * @return Current filename or NULL
 */
const char* project_get_current_file(const project_t *project);

/**
 * Get full path to current file
 * @param project Project instance
 * @return Full path (caller must free) or NULL
 */
char* project_get_current_file_path(const project_t *project);

/**
 * Check if project has been modified
 * @param project Project instance
 * @return 1 if modified, 0 if not
 */
int project_is_modified(const project_t *project);

/**
 * Set project modified flag
 * @param project Project instance
 * @param modified Modified flag value
 */
void project_set_modified(project_t *project, int modified);

/**
 * Save project to file
 * @param project Project instance
 * @param project_file Path to project file
 * @return 0 on success, -1 on failure
 */
int project_save(const project_t *project, const char *project_file);

/**
 * Load project from file
 * @param project_file Path to project file
 * @return Project instance or NULL on failure
 */
project_t* project_load(const char *project_file);

/**
 * Get array of all source file paths (for compilation)
 * @param project Project instance
 * @return NULL-terminated array of full paths (caller must free with project_free_file_list)
 */
char** project_get_all_source_files(const project_t *project);

/**
 * Free file list returned by project_get_all_source_files
 * @param files File list to free
 */
void project_free_file_list(char **files);

#endif /* PROJECT_H */

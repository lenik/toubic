#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "project.h"

#define MAX_FILES_PER_PROJECT 100

struct project_s {
    char name[256];
    char path[1024];
    char **source_files;
    char **header_files;
    int source_count;
    int header_count;
    int current_file_index;
    int modified;
};

static int is_c_source_file(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return 0;
    return (strcmp(ext, ".c") == 0);
}

static int is_c_header_file(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return 0;
    return (strcmp(ext, ".h") == 0);
}

static char** add_file_to_array(char **array, int *count, const char *filename) {
    array = realloc(array, (*count + 1) * sizeof(char*));
    if (!array) return NULL;
    
    array[*count] = malloc(strlen(filename) + 1);
    if (!array[*count]) return NULL;
    
    strcpy(array[*count], filename);
    (*count)++;
    
    return array;
}

project_t* project_create(const char *name, const char *path) {
    if (!name || !path) return NULL;
    
    project_t *project = malloc(sizeof(project_t));
    if (!project) return NULL;
    
    strncpy(project->name, name, sizeof(project->name) - 1);
    project->name[sizeof(project->name) - 1] = '\0';
    
    strncpy(project->path, path, sizeof(project->path) - 1);
    project->path[sizeof(project->path) - 1] = '\0';
    
    project->source_files = NULL;
    project->header_files = NULL;
    project->source_count = 0;
    project->header_count = 0;
    project->current_file_index = -1;
    project->modified = 0;
    
    return project;
}

void project_destroy(project_t *project) {
    if (!project) return;
    
    // Free source files array
    if (project->source_files) {
        for (int i = 0; i < project->source_count; i++) {
            free(project->source_files[i]);
        }
        free(project->source_files);
    }
    
    // Free header files array
    if (project->header_files) {
        for (int i = 0; i < project->header_count; i++) {
            free(project->header_files[i]);
        }
        free(project->header_files);
    }
    
    free(project);
}

int project_scan_directory(project_t *project) {
    if (!project) return -1;
    
    DIR *dir = opendir(project->path);
    if (!dir) return -1;
    
    // Clear existing file lists
    if (project->source_files) {
        for (int i = 0; i < project->source_count; i++) {
            free(project->source_files[i]);
        }
        free(project->source_files);
        project->source_files = NULL;
        project->source_count = 0;
    }
    
    if (project->header_files) {
        for (int i = 0; i < project->header_count; i++) {
            free(project->header_files[i]);
        }
        free(project->header_files);
        project->header_files = NULL;
        project->header_count = 0;
    }
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        // Skip hidden files and directories
        if (entry->d_name[0] == '.') continue;
        
        // Check if it's a regular file
        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", project->path, entry->d_name);
        
        struct stat st;
        if (stat(full_path, &st) != 0 || !S_ISREG(st.st_mode)) {
            continue;
        }
        
        // Add to appropriate file list
        if (is_c_source_file(entry->d_name)) {
            project->source_files = add_file_to_array(project->source_files, 
                                                     &project->source_count, 
                                                     entry->d_name);
        } else if (is_c_header_file(entry->d_name)) {
            project->header_files = add_file_to_array(project->header_files, 
                                                     &project->header_count, 
                                                     entry->d_name);
        }
    }
    
    closedir(dir);
    
    // Set current file to first source file if available
    if (project->source_count > 0) {
        project->current_file_index = 0;
    }
    
    return 0;
}

int project_add_file(project_t *project, const char *filename) {
    if (!project || !filename) return -1;
    
    if (is_c_source_file(filename)) {
        project->source_files = add_file_to_array(project->source_files, 
                                                 &project->source_count, 
                                                 filename);
        if (!project->source_files) return -1;
        
        // Set as current file if it's the first source file
        if (project->source_count == 1) {
            project->current_file_index = 0;
        }
    } else if (is_c_header_file(filename)) {
        project->header_files = add_file_to_array(project->header_files, 
                                                 &project->header_count, 
                                                 filename);
        if (!project->header_files) return -1;
    } else {
        return -1; // Unsupported file type
    }
    
    project->modified = 1;
    return 0;
}

int project_remove_file(project_t *project, const char *filename) {
    if (!project || !filename) return -1;
    
    // Check source files
    for (int i = 0; i < project->source_count; i++) {
        if (strcmp(project->source_files[i], filename) == 0) {
            free(project->source_files[i]);
            
            // Shift remaining files
            for (int j = i; j < project->source_count - 1; j++) {
                project->source_files[j] = project->source_files[j + 1];
            }
            project->source_count--;
            
            // Adjust current file index
            if (project->current_file_index == i) {
                project->current_file_index = -1;
            } else if (project->current_file_index > i) {
                project->current_file_index--;
            }
            
            project->modified = 1;
            return 0;
        }
    }
    
    // Check header files
    for (int i = 0; i < project->header_count; i++) {
        if (strcmp(project->header_files[i], filename) == 0) {
            free(project->header_files[i]);
            
            // Shift remaining files
            for (int j = i; j < project->header_count - 1; j++) {
                project->header_files[j] = project->header_files[j + 1];
            }
            project->header_count--;
            
            project->modified = 1;
            return 0;
        }
    }
    
    return -1; // File not found
}

const char* project_get_name(const project_t *project) {
    return project ? project->name : NULL;
}

const char* project_get_path(const project_t *project) {
    return project ? project->path : NULL;
}

int project_get_source_count(const project_t *project) {
    return project ? project->source_count : 0;
}

int project_get_header_count(const project_t *project) {
    return project ? project->header_count : 0;
}

const char* project_get_source_file(const project_t *project, int index) {
    if (!project || index < 0 || index >= project->source_count) {
        return NULL;
    }
    return project->source_files[index];
}

const char* project_get_header_file(const project_t *project, int index) {
    if (!project || index < 0 || index >= project->header_count) {
        return NULL;
    }
    return project->header_files[index];
}

int project_get_current_file_index(const project_t *project) {
    return project ? project->current_file_index : -1;
}

void project_set_current_file_index(project_t *project, int index) {
    if (!project) return;
    
    if (index >= 0 && index < project->source_count) {
        project->current_file_index = index;
    } else {
        project->current_file_index = -1;
    }
}

const char* project_get_current_file(const project_t *project) {
    if (!project || project->current_file_index < 0 || 
        project->current_file_index >= project->source_count) {
        return NULL;
    }
    return project->source_files[project->current_file_index];
}

char* project_get_current_file_path(const project_t *project) {
    const char *filename = project_get_current_file(project);
    if (!filename) return NULL;
    
    char *full_path = malloc(strlen(project->path) + strlen(filename) + 2);
    if (!full_path) return NULL;
    
    sprintf(full_path, "%s/%s", project->path, filename);
    return full_path;
}

int project_is_modified(const project_t *project) {
    return project ? project->modified : 0;
}

void project_set_modified(project_t *project, int modified) {
    if (project) {
        project->modified = modified;
    }
}

int project_save(const project_t *project, const char *project_file) {
    if (!project || !project_file) return -1;
    
    FILE *file = fopen(project_file, "w");
    if (!file) return -1;
    
    // Write project header
    fprintf(file, "# ToubiC Project File\n");
    fprintf(file, "PROJECT_NAME=%s\n", project->name);
    fprintf(file, "PROJECT_PATH=%s\n", project->path);
    fprintf(file, "\n");
    
    // Write source files
    fprintf(file, "# Source Files\n");
    for (int i = 0; i < project->source_count; i++) {
        fprintf(file, "SOURCE=%s\n", project->source_files[i]);
    }
    fprintf(file, "\n");
    
    // Write header files
    fprintf(file, "# Header Files\n");
    for (int i = 0; i < project->header_count; i++) {
        fprintf(file, "HEADER=%s\n", project->header_files[i]);
    }
    fprintf(file, "\n");
    
    // Write current file index
    fprintf(file, "CURRENT_FILE=%d\n", project->current_file_index);
    
    fclose(file);
    return 0;
}

project_t* project_load(const char *project_file) {
    if (!project_file) return NULL;
    
    FILE *file = fopen(project_file, "r");
    if (!file) return NULL;
    
    char line[1024];
    char project_name[256] = "Untitled";
    char project_path[1024] = ".";
    char **temp_sources = NULL;
    char **temp_headers = NULL;
    int temp_source_count = 0;
    int temp_header_count = 0;
    int current_file_index = -1;
    
    while (fgets(line, sizeof(line), file)) {
        // Remove newline
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        
        // Skip comments and empty lines
        if (line[0] == '#' || line[0] == '\0') continue;
        
        // Parse key=value pairs
        char *equals = strchr(line, '=');
        if (!equals) continue;
        
        *equals = '\0';
        char *key = line;
        char *value = equals + 1;
        
        if (strcmp(key, "PROJECT_NAME") == 0) {
            strncpy(project_name, value, sizeof(project_name) - 1);
            project_name[sizeof(project_name) - 1] = '\0';
        } else if (strcmp(key, "PROJECT_PATH") == 0) {
            strncpy(project_path, value, sizeof(project_path) - 1);
            project_path[sizeof(project_path) - 1] = '\0';
        } else if (strcmp(key, "SOURCE") == 0) {
            temp_sources = add_file_to_array(temp_sources, &temp_source_count, value);
        } else if (strcmp(key, "HEADER") == 0) {
            temp_headers = add_file_to_array(temp_headers, &temp_header_count, value);
        } else if (strcmp(key, "CURRENT_FILE") == 0) {
            current_file_index = atoi(value);
        }
    }
    
    fclose(file);
    
    // Create project
    project_t *project = project_create(project_name, project_path);
    if (!project) {
        // Clean up temporary arrays
        if (temp_sources) {
            for (int i = 0; i < temp_source_count; i++) {
                free(temp_sources[i]);
            }
            free(temp_sources);
        }
        if (temp_headers) {
            for (int i = 0; i < temp_header_count; i++) {
                free(temp_headers[i]);
            }
            free(temp_headers);
        }
        return NULL;
    }
    
    // Transfer file arrays
    project->source_files = temp_sources;
    project->source_count = temp_source_count;
    project->header_files = temp_headers;
    project->header_count = temp_header_count;
    project->current_file_index = current_file_index;
    project->modified = 0;
    
    return project;
}

char** project_get_all_source_files(const project_t *project) {
    if (!project || project->source_count == 0) return NULL;
    
    char **files = malloc((project->source_count + 1) * sizeof(char*));
    if (!files) return NULL;
    
    for (int i = 0; i < project->source_count; i++) {
        size_t path_len = strlen(project->path) + strlen(project->source_files[i]) + 2;
        files[i] = malloc(path_len);
        if (!files[i]) {
            // Clean up on failure
            for (int j = 0; j < i; j++) {
                free(files[j]);
            }
            free(files);
            return NULL;
        }
        snprintf(files[i], path_len, "%s/%s", project->path, project->source_files[i]);
    }
    
    files[project->source_count] = NULL; // NULL terminate
    return files;
}

void project_free_file_list(char **files) {
    if (!files) return;
    
    for (int i = 0; files[i]; i++) {
        free(files[i]);
    }
    free(files);
}

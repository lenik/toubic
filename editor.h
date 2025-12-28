#ifndef EDITOR_H
#define EDITOR_H

typedef struct editor_s editor_t;

/**
 * Create a new text editor instance
 * @param x X position of editor area
 * @param y Y position of editor area  
 * @param width Width of editor area
 * @param height Height of editor area
 * @return New editor instance or NULL on failure
 */
editor_t* editor_create(int x, int y, int width, int height);

/**
 * Destroy editor instance and free memory
 * @param editor Editor instance to destroy
 */
void editor_destroy(editor_t *editor);

/**
 * Insert a character at current cursor position
 * @param editor Editor instance
 * @param ch Character to insert
 */
void editor_insert_char(editor_t *editor, char ch);

/**
 * Insert a newline at current cursor position
 * @param editor Editor instance
 */
void editor_insert_newline(editor_t *editor);

/**
 * Delete character before cursor (backspace)
 * @param editor Editor instance
 */
void editor_delete_char(editor_t *editor);

/**
 * Move cursor by relative offset
 * @param editor Editor instance
 * @param dx Horizontal offset
 * @param dy Vertical offset
 */
void editor_move_cursor(editor_t *editor, int dx, int dy);

/**
 * Render the editor to screen
 * @param editor Editor instance
 */
void editor_render(editor_t *editor);

/**
 * Load file into editor
 * @param editor Editor instance
 * @param filename Path to file to load
 * @return 0 on success, -1 on failure
 */
int editor_load_file(editor_t *editor, const char *filename);

/**
 * Save editor content to file
 * @param editor Editor instance
 * @param filename Path to save to (NULL to use current filename)
 * @return 0 on success, -1 on failure
 */
int editor_save_file(editor_t *editor, const char *filename);

/**
 * Get current filename
 * @param editor Editor instance
 * @return Current filename or NULL
 */
const char* editor_get_filename(editor_t *editor);

/**
 * Check if editor content has been modified
 * @param editor Editor instance
 * @return 1 if modified, 0 if not
 */
int editor_is_modified(editor_t *editor);

/**
 * Set editor position and dimensions
 * @param editor Editor instance
 * @param x X position
 * @param y Y position
 * @param width Width
 * @param height Height
 */
void editor_set_position(editor_t *editor, int x, int y, int width, int height);

#endif /* EDITOR_H */

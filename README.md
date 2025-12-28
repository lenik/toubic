# ToubiC: Turbo C 2.0-like IDE

**ToubiC** is a modern **C programming IDE** that mimics the functionality and interface of the classic **Turbo C 2.0** while leveraging **mcc** (Mini C Compiler) as the backend compiler and **AHTUI/AHCON** for the text-based UI framework.

## Features

- **Text-based IDE** with classic Turbo C 2.0-like interface
- **Integrated text editor** with syntax highlighting
- **mcc compiler integration** supporting C11 and C17 standards
- **Real-time compilation** with error reporting and navigation
- **Project management** for multiple source files
- **Cross-platform compatibility** (Linux, macOS, Windows)

## Building ToubiC

### Prerequisites

- GCC compiler
- Make build system
- NCurses development library
- Readline development library

On Ubuntu/Debian:
```bash
sudo apt-get update
sudo apt-get install build-essential libncurses5-dev libreadline-dev
```

### Build Instructions

1. Clone or extract the ToubiC source code
2. Navigate to the ToubiC directory
3. Build the project:

```bash
make clean
make
```

This will:
- Build the ahcon console library
- Build the ahtui UI framework
- Build the mcc compiler
- Compile and link ToubiC

## Usage

### Command Line Options

```bash
./toubiC [OPTIONS]
```

**Options:**
- `--mem SIZE` - Simulate memory allocation (default: 512M)
- `--diskimage FILE` - Simulate disk image for file operations
- `--iso FILE` - Mount ISO file as virtual CD/DVD
- `--arch ARCH` - Target architecture (x86, arm, etc.)
- `-h, --help` - Show help message
- `-v, --version` - Show version information

### Interactive Mode

When run without arguments, ToubiC starts in interactive mode with a text-based menu system:

```
ToubiC Main Menu:
1. Open Project
2. Create New File
3. Compile Code
4. Run Program
5. Debug Program
6. Exit
```

### Editor Controls

When in the editor:
- **F5** - Compile current file
- **F10** - Save file
- **ESC** - Return to main menu
- **Arrow keys** - Navigate cursor
- **Backspace** - Delete character
- **Enter** - New line

## Project Structure

```
toubic/
├── toubiC.c          # Main application
├── editor.c/.h       # Text editor component
├── compiler.c/.h     # mcc compiler integration
├── project.c/.h      # Project management
├── Makefile          # Build configuration
├── ahcon/            # Console API library
├── ahtui/            # Text UI framework
├── mcc/              # Mini C Compiler
└── README.md         # This file
```

## Architecture

ToubiC is built on three main components:

### 1. AHCON (Console API)
- Portable console input/output handling
- Support for different terminal types
- Cross-platform compatibility

### 2. AHTUI (Text UI Framework)
- Widget-based UI system
- Event handling
- Window management

### 3. MCC (Mini C Compiler)
- C11/C17 standard support
- Fast compilation
- Detailed error reporting

## Example Usage

1. **Start ToubiC:**
   ```bash
   ./toubiC
   ```

2. **Open a project:**
   - Select option 1 from main menu
   - ToubiC will scan current directory for C files

3. **Create a new file:**
   - Select option 2 from main menu
   - Start typing your C code

4. **Compile and run:**
   - Press F5 to compile
   - Select option 4 to run the program

## Sample C Program

Create a file `hello.c`:

```c
#include <stdio.h>

int main() {
    printf("Hello, World from ToubiC!\n");
    return 0;
}
```

## Compilation Options

ToubiC uses mcc with the following default settings:
- Standard: C17
- Optimization: O2
- Debug info: Enabled
- Warnings: Enabled

## Error Handling

When compilation fails, ToubiC displays:
- Error location (file:line:column)
- Error type (error, warning, note)
- Descriptive error message
- Navigation to error location

## Troubleshooting

### Build Issues

1. **Missing libraries:**
   ```bash
   make install-deps
   ```

2. **Clean build:**
   ```bash
   make clean
   make
   ```

### Runtime Issues

1. **Terminal compatibility:**
   - Ensure terminal supports ANSI escape codes
   - Try different terminal emulators

2. **File permissions:**
   - Ensure ToubiC executable has proper permissions
   - Check write permissions for project directory

## Development

### Adding Features

1. **New editor features:** Modify `editor.c`
2. **Compiler options:** Update `compiler.c`
3. **UI improvements:** Enhance `toubiC.c`

### Testing

```bash
make test
make run-demo
```

## License

ToubiC is built using open-source components. Check individual component licenses for details.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## Version History

- **v1.0.0** - Initial release with basic IDE functionality

## Support

For issues and questions:
1. Check this README
2. Review error messages carefully
3. Ensure all dependencies are installed
4. Try clean build if issues persist

---

**ToubiC** - Bringing the classic Turbo C experience to modern systems!

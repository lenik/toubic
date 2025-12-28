### **ToubiC: Turbo C 2.0-like Clang IDE Using mcc and AHTUI/AHTUI Console**

**ToubiC** is a modern **C programming IDE** that mimics the functionality and interface of the classic **Turbo C 2.0** while leveraging **mcc** (Mini C Compiler) as the backend compiler and **AHTUI/AHTUI Console** for the text-based UI framework. **ToubiC** combines a simple text editor, project management, and real-time feedback for compiling and debugging C programs, designed to provide a smooth experience for C programmers on modern platforms.

### **Key Features**

1. **Text-based IDE**:

   * The IDE is built around a text-based user interface using **AHTUI** for managing windows, menus, and interactive controls (buttons, text boxes, etc.).
   * **AHTUI Console** enables managing terminal-style input/output, providing basic functionality such as running commands, handling file operations, and displaying error logs.

2. **mcc (Mini C Compiler) Integration**:

   * **mcc** is used as the compiler, supporting **C11** and **C17** standards, and providing fast compilation and execution for C programs.
   * The IDE will allow users to directly compile C programs with **mcc**, view compile-time errors and warnings, and run compiled executables within the same interface.

3. **Turbo C 2.0-like User Interface**:

   * Mimicking the **Turbo C 2.0** interface, **ToubiC** offers an old-school IDE experience with the modern touch of **Clang**-based functionality.
   * It features a simple **menu-driven interface** for file management, compilation, and debugging.

4. **File Management**:

   * Supports **projects** where users can manage multiple source files and configurations (e.g., C code files, headers).
   * Supports **file open**, **save**, **new file**, **load project**, and **export** options.

5. **Compilation and Error Checking**:

   * **Real-time feedback** on syntax and compile-time errors.
   * The interface displays errors and warnings in a convenient, easy-to-read format, with options to navigate directly to the line of code causing the issue.

6. **Integrated Debugger**:

   * Provides simple debugging features such as **breakpoints**, **step through execution**, and **variable inspection**.
   * Debugger is text-based, using the AHTUI system to control the flow of execution and interact with the user.

7. **Cross-Platform Compatibility**:

   * The system is designed to work across **Windows**, **Linux**, and **macOS**. The **AHTUI** framework ensures portability by using standard console-based UI handling.

---

### **System Components**

#### **1. mcc (Mini C Compiler)**

* **mcc** will be the C compiler backend used for compiling C programs within **ToubiC**. It supports **C11** and **C17** standards and is embedded as a command-line tool within the IDE.

* **Compilation Workflow**:

  * User writes C code in the **editor**.
  * The user can **compile** the code with a **single button** or **keyboard shortcut**.
  * **Errors** are displayed, and the user can navigate directly to the error locations.

* **Example command to compile**:

  ```bash
  mcc -std=c17 -O2 -o myprogram myprogram.c
  ```

#### **2. AHTUI (Text UI Framework)**

* **AHTUI** is used to provide the **text-based user interface** for the **ToubiC IDE**. It supports creating windows, buttons, menus, and text boxes, making it ideal for a terminal-based IDE.

* **AHTUI/Console Workflow**:

  * The user interacts with a text-based **menu system**.
  * **File and project management**: Open, save, compile, and view errors.
  * **Real-time error feedback**: Syntax errors, warnings, and other information displayed interactively in the console.

#### **3. Project and File Management**

* **Project Management**:

  * The IDE supports multiple files within a project, providing options to open, close, and manage file dependencies.
  * Users can view **source files**, **headers**, and even **linked libraries** in a project.
* **File Operations**:

  * Open, save, create new files.
  * Navigation through directories using **AHTUI console** commands.

---

### **User Interface Example**

#### **Main Menu**

The user interacts with a simple **menu system** in the terminal, using the following commands:

```
ToubiC Main Menu:
1. Open Project
2. Create New File
3. Compile Code
4. Run Program
5. Debug Program
6. Exit

Choose option: 1
```

#### **Editor Screen**

The user can write and edit C code using a text editor. For example, opening a file:

```
Editing File: myprogram.c
------------------------
#include <stdio.h>

int main() {
    printf("Hello, World!\n");
    return 0;
}
------------------------
Press F5 to compile, F1 for help, ESC to exit.
```

#### **Error Output**

If an error occurs during compilation, the following output would appear:

```
Compilation Errors:
---------------------
myprogram.c: line 5: error: expected ‘;’ before ‘return’
    printf("Hello, World!\n")
                        ^
1 error generated.
Press Enter to return to editor...
```

#### **Debugging**

When the user chooses to **debug** the program, they can set breakpoints, step through code, and inspect variables. Example of a debugging session:

```
Debugging Program: myprogram.c
---------------------------
Breakpoint set at line 4
Running...
Breakpoint reached at line 4.
Step (s) / Continue (c) / Exit (q)
```

---

### **Implementation Details**

#### **1. AHTUI (Text UI Framework)**

* **Window Management**:

  * **AHTUI** allows creating multiple windows (e.g., one for the editor, one for output/errors).
  * Supports **basic widgets** such as buttons, checkboxes, and text boxes.
* **Event Loop**:

  * **AHTUI Console** handles input events from the keyboard (e.g., arrow keys, Enter, ESC, etc.).
  * Implements a simple event dispatch system to handle various tasks like navigating the menu or interacting with widgets.

#### **2. mcc (Mini C Compiler)**

* **Integration with AHTUI**:

  * **mcc** is invoked through the console, and the output (errors, warnings) is displayed interactively in the AHTUI windows.
* **Compiling**:

  * The **compiler** runs in the background and outputs errors and results to a console window.
  * A simple system is in place to handle compilation parameters and arguments.

#### **3. Debugger**

* **Debugging Integration**:

  * **AHTUI** provides a simple **debugger interface** where the user can set breakpoints, step through code, and inspect variables.
  * Basic **command-line interaction** such as `step`, `continue`, and `quit` is integrated into the console.
* **Process Management**:

  * The debugger interacts with the **mcc-generated program** and runs it in a controlled environment, stopping execution at breakpoints and allowing step-through.

---

### **CLI Options**

In addition to the interactive menu, **ToubiC** supports the following **CLI options** for quick execution:

1. **--mem SIZE**: Simulate memory allocation for the IDE environment.
2. **--diskimage FILE**: Simulate a disk image for file system operations.
3. **--iso FILE**: Mount an ISO file as a virtual CD/DVD device.
4. **--arch ARCH**: Specify the target architecture (e.g., `x86`, `arm`).

### **Example Command to Run as an Application**

```bash
toubiC --mem 512M --diskimage disk.img --iso system.iso
```

---

### **Conclusion**

**ToubiC** is a modern, **text-based C IDE** that offers a simple **Turbo C 2.0-like experience** with **mcc** as the backend compiler and **AHTUI** for the UI. The IDE allows users to write, compile, and debug C programs in a portable and cross-platform environment. It combines the simplicity and nostalgia of **Turbo C 2.0** with modern tools like **Clang** and **AHTUI** for building efficient and user-friendly C applications in text-mode environments.


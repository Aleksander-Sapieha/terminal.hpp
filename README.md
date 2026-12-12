# Terminal.hpp

Terminal.hpp is a C++ header-only library for controlling terminal output, including text color, text style, and clearing the terminal.

## Features
- Set text color
- Set text style (bold, underline, etc.)
- Clear the terminal
- Detect key presses

## Usage
Include the header in your project:
```cpp
#include <sourceguy/terminal.hpp>

// Example usage
int main(int argc, char **argv)
{
    terminal::clear_terminal();
    terminal::set_color(TERMINAL_COLOR_RED);
    terminal::set_text_style(TERMINAL_TEXT_BOLD);
    std::println("Hello, World!");
    return 0;
}
```

### NOTE
This library requires a terminal that supports ANSI escape codes. It may not work correctly on all platforms or terminal emulators.

### NOTE 2
The install script requires installing: [https://github.com/ryanmjacobs/c](this C runner). If you don't want to, remove the shabang line from the install script, and run in a standard C compiler.

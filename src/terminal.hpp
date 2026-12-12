#pragma once

#include <print>
#include <cerrno>
#include <string>
#include <system_error>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <termios.h>

#define __TERMINAL_HPP_VERSION__ 2

#define TERMINAL_COLOR_RED "red"
#define TERMINAL_COLOR_GREEN "green"
#define TERMINAL_COLOR_YELLOW "yellow"
#define TERMINAL_COLOR_BLUE "blue"
#define TERMINAL_COLOR_MAGENTA "magenta"
#define TERMINAL_COLOR_CYAN "cyan"
#define TERMINAL_COLOR_WHITE "white"
#define TERMINAL_COLOR_DEFAULT "default"

#define TERMINAL_TEXT_BOLD "bold"
#define TERMINAL_TEXT_UNDERLINE "underline"
#define TERMINAL_TEXT_REVERSED "reversed"
#define TERMINAL_TEXT_DEFAULT "default"

#define TERMINAL_KEY_UP "up"
#define TERMINAL_KEY_DOWN "down"
#define TERMINAL_KEY_RIGHT "right"
#define TERMINAL_KEY_LEFT "left"

namespace terminal {

    inline double get_terminal_width(void){
        struct winsize w;
        ioctl(0, TIOCGWINSZ, &w);
        return (double)w.ws_col;
    }

    inline double get_terminal_height(void){
        struct winsize w;
        ioctl(0, TIOCGWINSZ, &w);
        return (double)w.ws_row;
    }

    inline void clear_terminal(void){
        std::print("\033[H\033[J");
    }

    inline void move_cursor_to_top(void){
        std::print("\033[H");
    }

    inline void move_cursor_to_bottom(void){
        std::print("\033[{0};0H", (int)get_terminal_height());
    }

    inline void move_cursor_to_position(int row, int col){
        std::print("\033[{0};{1}H", row, col);
    }

    inline void hide_cursor(void){
        std::print("\033[?25l");
    }

    inline void show_cursor(void){
        std::print("\033[?25h");
    }

    inline void move_cursor_to_column(int col){
        std::print("\033[0;{0}H", col);
    }

    inline void move_cursor_to_row(int row){
        std::print("\033[{0};0H", row);
    }

    inline void set_color(std::string color){
        if(!color.empty()){
            if(color == TERMINAL_COLOR_RED){
                std::print("\033[31m");
            } else if(color == TERMINAL_COLOR_GREEN){
                std::print("\033[32m");
            } else if(color == TERMINAL_COLOR_YELLOW){
                std::print("\033[33m");
            } else if(color == TERMINAL_COLOR_BLUE){
                std::print("\033[34m");
            } else if(color == TERMINAL_COLOR_MAGENTA){
                std::print("\033[35m");
            } else if(color == TERMINAL_COLOR_CYAN){
                std::print("\033[36m");
            } else if(color == TERMINAL_COLOR_WHITE){
                std::print("\033[37m");
            } else if(color == TERMINAL_COLOR_DEFAULT){
                std::print("\033[0m");
            }
        }
    }

    inline void set_background_color(std::string color){
        if(!color.empty()){
            if(color == TERMINAL_COLOR_RED){
                std::print("\033[41m");
            } else if(color == TERMINAL_COLOR_GREEN){
                std::print("\033[42m");
            } else if(color == TERMINAL_COLOR_YELLOW){
                std::print("\033[43m");
            } else if(color == TERMINAL_COLOR_BLUE){
                std::print("\033[44m");
            } else if(color == TERMINAL_COLOR_MAGENTA){
                std::print("\033[45m");
            } else if(color == TERMINAL_COLOR_CYAN){
                std::print("\033[46m");
            } else if(color == TERMINAL_COLOR_WHITE){
                std::print("\033[47m");
            } else if(color == TERMINAL_COLOR_DEFAULT){
                std::print("\033[0m");
            }
        }
    }

    inline void set_text_style(std::string style){
        if(!style.empty()){
            if(style == TERMINAL_TEXT_BOLD){
                std::print("\033[1m");
            } else if(style == TERMINAL_TEXT_UNDERLINE){
                std::print("\033[4m");
            } else if(style == TERMINAL_TEXT_REVERSED){
                std::print("\033[7m");
            } else if(style == TERMINAL_TEXT_DEFAULT){
                std::print("\033[0m");
            }
        }
    }

    inline void reset_terminal(void){
        clear_terminal();
        move_cursor_to_top();
        show_cursor();
        set_color(TERMINAL_COLOR_DEFAULT); // Reset text color to default
        set_background_color(TERMINAL_COLOR_DEFAULT); // Reset background color to default
        set_text_style(TERMINAL_TEXT_DEFAULT); // Reset text style to default
        fflush(stdout); // Ensure all terminal changes are applied immediately
    }

    inline static int terminal_read_key_byte(char *ch, int timeout){
        ssize_t count;

        if(timeout){
            int ready;
            fd_set fds;
            struct timeval wait;

            do {
                FD_ZERO(&fds);
                FD_SET(STDIN_FILENO, &fds);
                wait.tv_sec = 0;
                wait.tv_usec = 50000;
                ready = select(STDIN_FILENO + 1, &fds, NULL, NULL, &wait);
            } while(ready < 0 && errno == EINTR);
            if(ready <= 0){
                return ready;
            }
        }

        do {
            count = read(STDIN_FILENO, ch, 1);
        } while(count < 0 && errno == EINTR);
        if(count == 0){
            errno = EIO;
            return -1;
        }
        return count < 0 ? -1 : 1;
    }

    /* Returns a character or TERMINAL_KEY_* string. Escape sequences wait up to
    50 ms for each following byte; unrecognized sequences are returned byte by byte. */
    inline std::string detect_key(void){
        struct termios oldt, newt;
        static char pending[2];
        static int pending_pos, pending_len;
        char ch, sequence[2];
        std::string key;
        int length = 0, status, saved_errno = 0;
        bool recognized = false;

        if(pending_pos < pending_len){
            key = pending[pending_pos++];
            return key;
        }

        if(tcgetattr(STDIN_FILENO, &oldt) < 0){
            throw std::system_error(errno, std::generic_category(), "tcgetattr");
        }
        newt = oldt;

        newt.c_lflag &= ~(ICANON | ECHO);
        newt.c_cc[VMIN] = 1;
        newt.c_cc[VTIME] = 0;
        if(tcsetattr(STDIN_FILENO, TCSANOW, &newt) < 0){
            throw std::system_error(errno, std::generic_category(), "tcsetattr");
        }

        status = terminal_read_key_byte(&ch, 0);
        if(status > 0){
            key = ch;
        }
        if(status > 0 && ch == '\033'){
            status = terminal_read_key_byte(&sequence[0], 1);
            if(status > 0){
                length = 1;
                if(sequence[0] == '[' || sequence[0] == 'O'){
                    status = terminal_read_key_byte(&sequence[1], 1);
                    if(status > 0){
                        length = 2;
                        switch(sequence[1]){
                            case 'A': key = TERMINAL_KEY_UP; recognized = true; break;
                            case 'B': key = TERMINAL_KEY_DOWN; recognized = true; break;
                            case 'C': key = TERMINAL_KEY_RIGHT; recognized = true; break;
                            case 'D': key = TERMINAL_KEY_LEFT; recognized = true; break;
                        }
                        if(recognized){
                            length = 0;
                        }
                    }
                }
            }
        }

        if(status < 0){
            saved_errno = errno;
        }
        if(tcsetattr(STDIN_FILENO, TCSANOW, &oldt) < 0){
            throw std::system_error(errno, std::generic_category(), "tcsetattr");
        }
        if(saved_errno){
            throw std::system_error(saved_errno, std::generic_category(), "read");
        }
        memcpy(pending, sequence, (size_t)length);
        pending_pos = 0;
        pending_len = length;
        return key;
    }


}
#include <iostream>
#include <unistd.h>     // for read()
#include <termios.h>    // for terminal control
#include <fcntl.h>      // for fcntl()
using namespace std;

// Set terminal to non-canonical mode (no enter key needed)
void setNonCanonicalMode() {
    struct termios tty;
    tcgetattr(STDIN_FILENO, &tty);
    tty.c_lflag &= ~(ICANON | ECHO);  // Disable canonical mode and echo
    tcsetattr(STDIN_FILENO, TCSANOW, &tty);
}

// Restore terminal to normal mode
void restoreTerminal() {
    struct termios tty;
    tcgetattr(STDIN_FILENO, &tty);
    tty.c_lflag |= (ICANON | ECHO);   // Enable canonical mode and echo
    tcsetattr(STDIN_FILENO, TCSANOW, &tty);
}

// Check if a key is pressed (non-blocking)
bool keyPressed() {
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

// Get the pressed key
char getKey() {
    char ch;
    read(STDIN_FILENO, &ch, 1);
    return ch;
}

int main() {
    setNonCanonicalMode();
    
    std::cout << "Game controls: Use WASD or arrow keys (press 'q' to quit)\n";
    for (int i = 0; i < 200; i++)
        printf("%d \033[%dmhello\033[0m\n", i, i);

    char key;
    while (true) {
        if (keyPressed()) {
            key = getKey();
            cout << "key: " << (int)key << endl;
            // Handle special keys (arrows, etc.)
            if (key == 27) {  // ESC sequence for arrows
                char next1 = getKey();  // Should be '['
                char next2 = getKey();  // A/B/C/D for arrows
                if (next1 == '[') {
                    cout << next2 << endl;
                    switch(next2) {
                        case 'A': std::cout << "UP\n"; break;
                        case 'B': std::cout << "DOWN\n"; break;
                        case 'C': std::cout << "RIGHT\n"; break;
                        case 'D': std::cout << "LEFT\n"; break;
                    }
                }
            } else {
                switch(key) {
                    case 'w': std::cout << "MOVE UP (W)\n"; break;
                    case 's': std::cout << "MOVE DOWN (S)\n"; break;
                    case 'a': std::cout << "MOVE LEFT (A)\n"; break;
                    case 'd': std::cout << "MOVE RIGHT (D)\n"; break;
                    case 'q': 
                        restoreTerminal();
                        std::cout << "Quitting...\n";
                        return 0;
                }
            }
        }
        
        // Game logic here
        usleep(10000);  // Small delay to prevent CPU overload
    }
    return 0;
}
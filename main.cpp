#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <math.h>
#include <cstdlib>
#include <ctime>
#include <utility>
#include <thread>
#include <chrono>
#ifdef _WIN32
    #include <Windows.h>
    #include <conio.h>
    #define MEGA 1000
#else
    #include <unistd.h>
    #include <termios.h>
    #include <fcntl.h>
    #define MEGA 1000000
#endif
using namespace std;

/* TODO: timer */

typedef enum 
{
    BLANK = 0,
    EXPLOTION = 5,
    RED = 31,
    GREEN,
    YELLOW,
    DBLUE,
    PINK,
    LBLUE
} Color;

typedef enum 
{
    NORMAL,
    ROCKET,
    BOMB
} Mode;

class Position
{
    public:
        Color color;
        char shape;
        char shapes[8] = {'@', '#', '*', '+', '&', '%', ' ', '0'};
        bool operator==(Position& other) 
        {
            if (this->color == other.color && this->shape == other.shape)
                return true;
            return false;
        }
        string display(bool is_selected)
        {
            if (is_selected)
                return "\033[" + to_string(this->color + 10) + "m" + (char)(this->shape) + "\033[0m";
            return "\033[" + to_string(this->color) + "m" + (char)(this->shape) + "\033[0m";
        }
        void set_color(Color color)
        {
            this->color = color;
            if (color < 31)
                this->shape = shapes[6 + color];
            else
                this->shape = '@';//shapes[color - 31];
        }
        string put_csv_format()
        {
            return to_string(this->color) + "," + this->shape;
        }
};

Position table[8][8];
Position blank = {.color = BLANK, .shape = ' '};
Mode mode = NORMAL;
int score = 0, counter = 0, scored = 0;
bool is_m_selected, old_game;
pair <int,int> m = {-1, -1}, n = {-1, -1};
const string RESET = "\033[0m";
const string HIGHLIGHT = "\033[7m";
const string DISABLE = "\033[2m";
const string BOLD = "\033[1m";
const string BLINKING = "\033[5m";
const string WARNING = "\033[93m";



#ifdef _WIN32
    void setNonCanonicalMode() 
    {
        HANDLE h_input =  GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode;
        GetConsoleMode(h_input, &mode);
        mode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
        SetConsoleMode(h_input, mode);
    }

    void restoreTerminal() 
    {
        HANDLE h_input =  GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode;
        GetConsoleMode(h_input, &mode);
        mode |= (ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
        SetConsoleMode(h_input, mode);
    }

    bool keyPressed() 
    {
        return _kbhit() ;
    }

    char getKey()
    {
        char ch = _getch();
        return ch;
    }

#else
    void setNonCanonicalMode() 
    {
    struct termios tty;
    tcgetattr(STDIN_FILENO, &tty);
    tty.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &tty);
    }

    void restoreTerminal() 
    {
    struct termios tty;
    tcgetattr(STDIN_FILENO, &tty);
    tty.c_lflag |= (ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &tty);
    }

    bool keyPressed() 
    {
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
    }

    char getKey()
    {
    char ch;
    read(STDIN_FILENO, &ch, 1);
    return ch;
    }

#endif

void clear()
{
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void show(string message, bool highlight_show)
{
    int i, j;
    bool is_selected;
    printf("score: %d    %sx%d%s\n", score, (counter)?WARNING.c_str():BOLD.c_str(), 1 << counter, RESET.c_str());
    cout << "  ";
    for (j = 0; j < 8; j++)
        cout << j << " ";
    cout << endl;    
    for (i = 0; i < 8; i++)
    {
        cout << i << " ";
        if (mode == NORMAL || (mode == ROCKET && !is_m_selected))
            for (j = 0; j < 8; j++)
            {
                is_selected = (i == m.first && j == m.second);
                if (is_m_selected)
                    is_selected = is_selected || (i == n.first && j == n.second);
                is_selected = is_selected && highlight_show;
                cout << table[i][j].display(is_selected) << " ";
            }
        else if (mode == ROCKET)
        {
            for (j = 0; j < 8; j++)
            {
                if (m.first == n.first)
                    is_selected = i == m.first;
                else
                    is_selected = j == m.second;
                is_selected = is_selected && highlight_show;
                cout << table[i][j].display(is_selected) << " ";
            }

        } else if (mode == BOMB)
            for (j = 0; j < 8; j++)
            {
                is_selected = abs(i - m.first) <= 1 && abs(j - m.second) <= 1;
                is_selected = is_selected && highlight_show;
                cout << table[i][j].display(is_selected) << " ";
            }

        if (i == 7)
            cout << message;
        cout << endl;
    }
    if (mode == BOMB)
        cout << BLINKING + "Bomb[b]: 120" + RESET;
    else if (score >= 120)
        cout << "Bomb[b]: 120";
    else
        cout << DISABLE + "Bomb[b]: 120" + RESET;
    cout << "   ";
    if (mode == ROCKET)
        cout << BLINKING + "Rocket[r]: 100" + RESET;
    else if (score >= 100)
        cout << "Rocket[r]: 100";
    else
        cout << DISABLE + "Rocket[r]: 100" + RESET;
    cout << "   ";
    if (score >= 70)
        cout << "Hint[h]: 70";
    else
        cout << DISABLE + "Hint[h]: 70" + RESET;
    cout << endl;
    if (is_m_selected || mode)
        cout << "Cancel[c]" << endl;
    else
        cout << DISABLE + "Cancel[c]" + RESET << endl;
    cout << "Save & Exit[s]" << endl;
}

int check_column(int col, int start, int stop)
{
    int i, top, down, j, out = 0;
    Position selected;
    for (i = start; i < stop; i++)
    {
        top = 0;
        down = 0;
        for (j = 1; i + j < 8 && table[i][col] == table[i + j][col] && !(table[i][col] == blank); j++)
            down++;
        if (down == 2)
        {
            for (j = 0; j <= down; j++)
                table[i + j][col] = blank;
            i += down;
            out += down + 1;
        } else if (down == 3)
        {
            for (j = 0; j < 8; j++)
                table[j][col] = blank;
            i += down;
            out += 8;
            break;
        } else if (down >= 4)
        {
            selected = table[i][col];
            for (j = 0; j < 8; j++)
                for (int k = 0; k < 8; k++)
                    if (table[j][k] == selected)
                    {
                        table[j][k] = blank;
                        out++;
                    }
            i += down;
        }
    }
    return out;
}

int check_row(int row, int start, int stop)
{
    int i, top, right, j, out = 0;
    Position selected;
    for (i = start; i < stop; i++)
    {
        top = 0;
        right = 0;
        for (j = 1; i + j < 8 && table[row][i] == table[row][i + j]  && !(table[row][i] == blank); j++)
            right++;
        if (right == 2)
        {
            for (j = 0; j <= right; j++)
                table[row][i + j] = blank;
            i += right;
            out += right + 1;
        } else if (right == 3)
        {
            for (j = 0; j < 8; j++)
                table[row][j] = blank;
            i += right;
            out += 8;
            break;
        } else if (right >= 4)
        {
            selected = table[row][i];
            for (j = 0; j < 8; j++)
                for (int k = 0; k < 8; k++)
                    if (table[j][k] == selected)
                    {
                        table[j][k] = blank;
                        out++;
                    }
            i += right;
        }
    }
    return out;
}

Color get_random_color()
{
    Color out = (Color)(rand() % 6 + 31);
    return out;
}

bool fill_horizontal(int row)
{
    int i, j;
    bool out = false;
    Position random_gem;
    for (i = 0; i < 8; i++)
        if (table[row][i] == blank)
        {
            out = true;
            random_gem.set_color(get_random_color());
            for (j = row; j > 0; j--)
                table[j][i] = table[j - 1][i];
            table[0][i] = random_gem;
        }
    return out;
}

bool fill_first_vertical(int col)
{
    int i, j;
    Position random_gem;
    random_gem.set_color(get_random_color());
    for (i = 0; i < 8; i++)
        if (table[i][col] == blank)
        {
            for (j = i; j > 0; j--)
                table[j][col] = table[j - 1][col];
            table[0][col] = random_gem;
            return true;
        }
    return false;
}

vector<pair<int, pair<pair<int,int>,pair<int,int>>>> posible_actions()
{
    int i, j, k;
    vector<pair<int, pair<pair<int,int>,pair<int,int>>>> res;
    for (i = 0; i < 8; i++)
    {
        for (j = 0; j < 8 - 1; j++)
        {
            // vertical
            if (table[j][i] == table[j + 1][i])
            {
                // 0##
                if (j - 2 > 0 && table[j - 2][i] == table[j][i])
                {
                    // #0##
                    if (j - 1 >= 0 && i + 1 < 8 && table[j - 1][i + 1] == table[j][i])
                        res.push_back({4, {{j - 1, i}, {j - 1, i + 1}}});
                    if (j - 1 >= 0 && i - 1 >= 0 && table[j - 1][i - 1] == table[j][i])
                        res.push_back({4, {{j - 1, i}, {j - 1, i - 1}}});
                    res.push_back({3, {{j - 1, i}, {j - 2, i}}});
                } else
                { 
                    if (j - 1 >= 0 && i + 1 < 8 && table[j - 1][i + 1] == table[j][i])
                        res.push_back({3, {{j - 1, i}, {j - 1, i + 1}}});
                    if (j - 1 >= 0 && i - 1 >= 0 && table[j - 1][i - 1] == table[j][i])
                        res.push_back({3, {{j - 1, i}, {j - 1, i - 1}}});
                }
                //##0
                if (j + 3 < 8 && table[j + 3][i] == table[j][i])
                {
                    // ##0#
                    if (j + 4 < 8 && table[j + 4][i] == table[j][i])
                    {
                        // ##0##
                        if (j + 2 < 8 && i + 1 < 8 && table[j + 2][i + 1] == table[j][i])
                            res.push_back({5, {{j + 2, i}, {j + 2, i + 1}}});
                        if (j + 2 < 8 && i - 1 >= 0 && table[j + 2][i - 1] == table[j][i])
                            res.push_back({5, {{j + 2, i}, {j + 2, i - 1}}});
                    } else 
                    {
                        if (j + 2 < 8 && i + 1 < 8 && table[j + 2][i + 1] == table[j][i])
                            res.push_back({4, {{j + 2, i}, {j + 2, i + 1}}});
                        if (j + 2 < 8 && i - 1 >= 0 && table[j + 2][i - 1] == table[j][i])
                            res.push_back({4, {{j + 2, i}, {j + 2, i - 1}}});
                    }
                    res.push_back({3, {{j + 2, i}, {j + 3, i}}});
                } else
                {
                    if (j + 2 < 8 && i + 1 < 8 && table[j + 2][i + 1] == table[j][i])
                        res.push_back({3, {{j + 2, i}, {j + 2, i + 1}}});
                    if (j + 2 < 8 && i - 1 >= 0 && table[j + 2][i - 1] == table[j][i])
                        res.push_back({3, {{j + 2, i}, {j + 2, i - 1}}});
                }
            } else if (j + 2 < 8 && table[j][i] == table[j + 2][i])
            {
                //#0#
                if (i + 1 < 8 && table[j + 1][i + 1] == table[j][i])
                    res.push_back({3, {{j + 1, i}, {j + 1, i + 1}}});
                if (i - 1 >= 0 && table[j + 1][i - 1] == table[j][i])
                    res.push_back({3, {{j + 1, i}, {j + 1, i - 1}}});
            }
            // horizontal
            if (table[i][j] == table[i][j + 1])
            {
                // 0##
                if (j - 2 > 0 && table[i][j - 2] == table[i][j])
                {
                    // #0##
                    if (j - 1 >= 0 && i + 1 < 8 && table[i + 1][j - 1] == table[i][j])
                        res.push_back({4, {{i, j - 1}, {i + 1, j - 1}}});
                    if (j - 1 >= 0 && i - 1 >= 0 && table[i - 1][j - 1] == table[i][j])
                        res.push_back({4, {{i, j - 1}, {i - 1, j - 1}}});
                    res.push_back({3, {{i, j - 1}, {i, j - 2}}});
                } else
                { 
                    if (j - 1 >= 0 && i + 1 < 8 && table[i + 1][j - 1] == table[i][j])
                        res.push_back({3, {{i, j - 1}, {i + 1, j - 1}}});
                    if (j - 1 >= 0 && i - 1 >= 0 && table[i - 1][j - 1] == table[i][j])
                        res.push_back({3, {{i, j - 1}, {i - 1, j - 1}}});
                }
                //##0
                if (j + 3 < 8 && table[i][j + 3] == table[i][j])
                {
                    // ##0#
                    if (j + 4 < 8 && table[i][j + 4] == table[i][j])
                    {
                        // ##0##
                        if (j + 2 < 8 && i + 1 < 8 && table[i + 1][j + 2] == table[i][j])
                            res.push_back({5, {{i, j + 2}, {i + 1, j + 2}}});
                        if (j + 2 < 8 && i - 1 >= 0 && table[i - 1][j + 2] == table[i][j])
                            res.push_back({5, {{i, j + 2}, {i - 1, j + 2}}});
                    } else 
                    {
                        if (j + 2 < 8 && i + 1 < 8 && table[i + 1][j + 2] == table[i][j])
                            res.push_back({4, {{i, j + 2}, {i + 1, j + 2}}});
                        if (j + 2 < 8 && i - 1 >= 0 && table[i - 1][j + 2] == table[i][j])
                            res.push_back({4, {{i, j + 2}, {i - 1, j + 2}}});
                    }
                    res.push_back({3, {{i, j + 2}, {i, j + 3}}});
                } else
                {
                    if (j + 2 < 8 && i + 1 < 8 && table[i + 1][j + 2] == table[i][j])
                        res.push_back({3, {{i, j + 2}, {i + 1, j + 2}}});
                    if (j + 2 < 8 && i - 1 >= 0 && table[i - 1][j + 2] == table[i][j])
                        res.push_back({3, {{i, j + 2}, {i - 1, j + 2}}});
                }
            } else if (j + 2 < 8 && table[i][j] == table[i][j + 2])
            {
                //#0#
                if (i + 1 < 8 && table[i + 1][j + 1] == table[i][j])
                    res.push_back({3, {{i, j + 1}, {i + 1, j + 1}}});
                if (i - 1 >= 0 && table[i - 1][j + 1] == table[i][j])
                    res.push_back({3, {{i, j + 1}, {i - 1, j + 1}}});
            }

        }
    }
    return res;
}

void shuffle()
{
    int i, j;
    srand(time(NULL));
    for (i = 0; i < 8 * 8; i++)
    {
        j = rand() % (8 * 8 - i) + i;
        swap(table[i / (8 * 8)][i % (8 * 8)], table[j / (8 * 8)][j % (8 * 8)]);
    }
}

void make_stable()
{
    bool flag, x, is_deleted;
    int i, num;
    do
    {
        is_deleted = false;
        scored = 0;
        for (i = 0; i < 8; i++)
        {
            num = check_column(i, 0, 8);
            is_deleted = is_deleted || num;
            score += (1 << counter) * 10 * num;
            scored += (1 << counter) * 10 * num;
            num = check_row(i, 0, 8);
            is_deleted = is_deleted || num;
            score += (1 << counter) * 10 * num;
            scored += (1 << counter) * 10 * num;
        }
        if (is_deleted)
        {
            clear();
            if (scored)
            {
                show("      " + WARNING + "+" + to_string(scored) + RESET, false);
                this_thread::sleep_for(chrono::milliseconds(500));
            } else
                show("", false);
            this_thread::sleep_for(chrono::milliseconds(500));
        }
        do
        {
            flag = false;
            for (i = 0; i < 8; i++)
            {
                x = fill_first_vertical(i);
                flag = flag || x;
            }
            if (flag)
            {
                clear();
                show("", false);
                this_thread::sleep_for(chrono::milliseconds(250));
            }
            is_deleted = is_deleted || flag;
        } while (flag);
        if (is_deleted)
            counter++;
    } while (is_deleted);
    clear();
    show("", false);
    counter = 0;
}

void check_deadlock()
{
    vector<pair<int, pair<pair<int,int>,pair<int,int>>>> res;
    res = posible_actions();
    while (res.empty())
    {
        clear();
        show("          deadlock happened!", false);
        this_thread::sleep_for(chrono::milliseconds(1000));
        shuffle();
        clear();
        show("          shuffeled.", false);
        this_thread::sleep_for(chrono::milliseconds(1000));
        make_stable();
        res = posible_actions();
    }
}

bool save_table()
{
    int i, j;
    fstream table_file;
    table_file.open("table.csv", ios::out);
    if (!table_file.is_open()) return false;
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++)
            table_file << table[i][j].put_csv_format() << ((j==7) ? "\n" : ",");
    table_file.close();
    return true;
}

bool read_table()
{
    int i, j, k;
    fstream table_file;
    string row;
    string data;
    char ch;
    Position p;
    table_file.open("table.csv", ios::in);
    if (!table_file.is_open())     
        return false;
    for (i = 0; i < 8; i++)
    {   
        if (!getline(table_file, row)) 
        {
            table_file.close();
            return false;
        }
        k = 0;
        row += '\n';
        for (j = 0; j < 8; j++)
        {
            data = "";
            if (k > ((int)row.size() - 1)) 
            {      
                table_file.close();
                return false;
            }
            ch = row[k++];
            while (ch != ',')
            {
                data += ch;
                if (k > row.size() - 1) 
                {    
                    table_file.close();
                    return false;
                }
                ch = row[k++];
            }
            if (data.empty()) 
            {    
                table_file.close();
                return false;
            }
            p.color = (Color)stoi(data);
            data = "";
            if (k > row.size() - 1) 
            {    
                table_file.close();
                return false;
            }
            ch = row[k++];
            while (ch != ',' && ch != '\n')
            {
                data += ch;
                if (k > row.size() - 1) 
                {    
                    table_file.close();
                    return false;
                }
                ch = row[k++];
            }
            if (data.empty() || data.size() > 1) 
            {    
                table_file.close();
                return false;
            }
            p.shape = data[0];
            table[i][j] = p;
        }
    }
    table_file.close();
    return true;
}

bool save_data()
{
    fstream data_file;
    data_file.open("game.data", ios::out);
    if (data_file.is_open())
    {
        data_file << score << endl << mode << endl;
        data_file.close();
        return true;
    }
    return false;
}

bool read_data()
{
    fstream data_file;
    string line1, line2;
    data_file.open("game.data", ios::in);
    if (data_file.is_open())
    {
        if (getline(data_file, line1) && getline(data_file, line2))
        {
            score = stoi(line1);
            mode = (Mode)stoi(line2);
            data_file.close();
            return true;
        }
        data_file.close();
        return false;
    }
    return false;
}

bool is_exist(string file_name)
{
    fstream file;
    file.open(file_name, ios::in);
    if (file.is_open())
    {
        file.close();
        return true;
    }
    return false;
}

void display_menu(int n)
{
    cout << BOLD + " Welcome to Gem Cascading" + RESET << endl;
    switch (n)
    {
    case 0:
        cout << HIGHLIGHT + " New Game" + RESET << endl;
        if (old_game)
            cout << " Load Last Game" << endl;
        else 
            cout << DISABLE + " Load Last Game" + RESET << endl;
        cout << " Exit" << endl;
        break;
    case 1:
        cout <<  " New Game" << endl;
        cout << HIGHLIGHT + " Load Last Game" + RESET << endl;
        cout << " Exit" << endl;
        break;
    case 2:
        cout << " New Game" << endl;
        if (old_game)
            cout << " Load Last Game" << endl;
        else 
            cout << DISABLE + " Load Last Game" + RESET << endl;
        cout << HIGHLIGHT + " Exit" + RESET << endl;
        break;
    }
}

int main() 
{
    int i, j, num;
    char key, key1, key2;
    bool is_matched;
    vector<pair<int, pair<pair<int,int>,pair<int,int>>>> states;
    pair<int, pair<pair<int,int>,pair<int,int>>> best_state;
    srand(time(NULL));
    old_game = is_exist("table.csv") && is_exist("game.data");
    #ifdef _WIN32
        setNonCanonicalMode();
        clear();
        display_menu(counter);
        while (true)
        {
            if (keyPressed())
            {
                key = _getch();
                cout << "key: " << (int)key << endl;
                if (key == -32)
                {
                    key1 = _getch();
                    cout << "key1: " << key1 << endl;
                    if (key1 == 'H')
                    {
                        cout << "up" << endl;
                        counter = (3 + (counter - 1)) % 3;
                        if (counter == 1 && !old_game)
                            counter--;
                    }
                    else if (key1 == 'P')
                    {
                        counter = (3 + (counter + 1)) % 3;
                        if (counter == 1 && !old_game)
                            counter++;
                    }
                } else 
                {
                    if (key == 10 || key == 13)
                    {
                        if (counter == 0)
                        {
                            clear();
                            cout << "Making new game..." << endl;
                            Sleep(1 * MEGA);
                            for (i = 0; i < 8; i++)
                                for (j = 0; j < 8; j++)
                                    table[i][j] = blank;
                            for (i = 0; i < 8; i++)
                            {
                                fill_horizontal(i);
                                clear();
                                show("", false);
                                Sleep(0.25 * MEGA);
                            }
                            break;
                        } else if (counter == 1)
                        {
                            read_table();
                            read_data();
                            clear();
                            cout << "Loading game data..." << endl;
                            Sleep(1 * MEGA);
                            break;
                        } else if (counter == 2)
                        {
                            clear();
                            Sleep(.5 * MEGA);
                            return 0;
                        }
                    }
                }
                clear();
                display_menu(counter);
                Sleep(100);
            }
        }
        restoreTerminal();
    #else
        setNonCanonicalMode();
        clear();
        display_menu(counter);
        while (true)
        {
            if (keyPressed())
            {
                key = getchar();
                if (key == 27)
                {
                    key1 = getchar();
                    key2 = getchar();
                    if (key1 == '[')
                    {
                        if (key2 == 'A')
                        {
                            counter = (3 + (counter - 1)) % 3;
                            if (counter == 1 && !old_game)
                                counter--;
                        }
                        else if (key2 == 'B')
                        {
                            counter = (3 + (counter + 1)) % 3;
                            if (counter == 1 && !old_game)
                                counter++;
                        }
                    }
                } else 
                {
                    if (key == 10)
                    {
                        if (counter == 0)
                        {
                            clear();
                            cout << "Making new game..." << endl;
                            usleep(1 * MEGA);
                            for (i = 0; i < 8; i++)
                                for (j = 0; j < 8; j++)
                                    table[i][j] = blank;
                            for (i = 0; i < 8; i++)
                            {
                                fill_horizontal(i);
                                clear();
                                show("", false);
                                usleep(0.25 * MEGA);
                            }
                            break;
                        } else if (counter == 1)
                        {
                            read_table();
                            read_data();
                            clear();
                            cout << "Loading game data..." << endl;
                            usleep(1 * MEGA);
                            break;
                        } else if (counter == 2)
                        {
                            clear();
                            usleep(.5 * MEGA);
                            return 0;
                        }
                    }
                }
                clear();
                display_menu(counter);
                usleep(100000);
            }
        }
        restoreTerminal();
    #endif
    counter = 0;
    m.first = 0; m.second = 0;
    while (true)
    {
        make_stable();
        check_deadlock();
        save_table();
        is_m_selected = false;
        n.first = -1; n.second = -1;
        scored = 0;
        #ifdef _WIN32
            setNonCanonicalMode();
            clear();
            show("          use the arrow keys and select with Enter.", true);
            while (true)
            {
                if (keyPressed())
                {
                    key = _getch();
                    if (key == -32)
                    {
                        key1 = _getch();
                        if (is_m_selected)
                            switch (key1)
                            {
                                case 'H':
                                    if (m.first > 0)
                                    {
                                        n.first = m.first - 1;
                                        n.second = m.second;
                                    } 
                                    break;
                                case 'P':
                                    if (m.first < 7)
                                    {
                                        n.first = m.first + 1;
                                        n.second = m.second;
                                    } 
                                    break;
                                case 'K':
                                    if (m.second > 0)
                                    {
                                        n.first = m.first;
                                        n.second = m.second - 1;
                                    } 
                                    break;
                                case 'M':
                                    if (m.second < 7)
                                    {
                                        n.first = m.first;
                                        n.second = m.second + 1;
                                    } 
                                    break;
                            }
                        else
                            switch (key1)
                            {
                                case 'H':
                                    if (m.first > 0) m.first--;
                                    break;
                                case 'P':
                                    if (m.first < 7) m.first++;
                                    break;
                                case 'K':
                                    if (m.second > 0) m.second--;
                                    break;
                                case 'M':
                                    if (m.second < 7) m.second++;
                                    break;
                            }
                    } else 
                    {
                        if (key == 10 || key == 13)
                        {
                            if (mode == BOMB)
                            {
                                score -= 120;
                                scored -= 120;
                                break;
                            }
                            if (is_m_selected)
                            {
                                if (mode == ROCKET)
                                    score -= 100;
                                    scored -= 100;
                                break;
                            }
                            is_m_selected = true;
                            if (m.first > 0)
                            {
                                n.first = m.first - 1;
                                n.second = m.second;
                            } else
                            {
                                n.first = m.first + 1;
                                n.second = m.second;
                            }
                        } else if (key == 'b')
                        {
                            if (score >= 120)
                            {
                                mode = BOMB;
                                is_m_selected = false;
                            } else
                            {
                                clear();
                                show("      " + HIGHLIGHT + "not enough score!" + RESET, true);
                                Sleep(1 * MEGA);
                            }
                        } else if (key == 'r')
                        {
                            if (score >= 100)
                            {
                                mode = ROCKET;
                                is_m_selected = false;
                            } else
                            {
                                clear();
                                show("      " + HIGHLIGHT + "not enough score!" + RESET, true);
                                Sleep(1 * MEGA);
                            }
                        } else if (key == 'h')
                        {
                            if (score >= 70)
                            {
                                states = posible_actions();
                                is_m_selected = true;
                                best_state.first = 0;
                                for (i = 0; i < states.size(); i++)
                                    if (states[i].first > best_state.first)
                                        best_state = states[i];
                                m = best_state.second.first;
                                n = best_state.second.second;
                                score -= 70;
                                scored -= 70;
                            } else
                            {                                
                                clear();
                                show("      " + HIGHLIGHT + "not enough score!" + RESET, true);
                                Sleep(1 * MEGA);
                            }
                        } else if (key == 'c')
                        {
                            if (is_m_selected)
                                is_m_selected = false;
                            else
                                mode = NORMAL;
                        } else if (key == 's')
                        {
                            save_data();
                            save_table();
                            clear();
                            cout << "Saving the game..." << endl;
                            Sleep(1 * MEGA);
                            return 0;
                        }
                    }
                    clear();
                    if (scored)
                    {
                        show("      " + WARNING +  to_string(scored) + RESET, true);
                        Sleep(1 * MEGA);
                    } else
                        show("", true);
                    Sleep(10);
                }
            }
            restoreTerminal();
        #else
            setNonCanonicalMode();
            clear();
            show("          use the arrow keys and select with Enter.", true);
            while (true)
            {
                if (keyPressed())
                {
                    key = getchar();
                    if (key == 27)
                    {
                        key1 = getchar();
                        key2 = getchar();
                        if (key1 == '[')
                        {
                            if (is_m_selected)
                                switch (key2)
                                {
                                    case 'A':
                                        if (m.first > 0)
                                        {
                                            n.first = m.first - 1;
                                            n.second = m.second;
                                        } 
                                        break;
                                    case 'B':
                                        if (m.first < 7)
                                        {
                                            n.first = m.first + 1;
                                            n.second = m.second;
                                        } 
                                        break;
                                    case 'D':
                                        if (m.second > 0)
                                        {
                                            n.first = m.first;
                                            n.second = m.second - 1;
                                        } 
                                        break;
                                    case 'C':
                                        if (m.second < 7)
                                        {
                                            n.first = m.first;
                                            n.second = m.second + 1;
                                        } 
                                        break;
                                }
                            else
                                switch (key2)
                                {
                                    case 'A':
                                        if (m.first > 0) m.first--;
                                        break;
                                    case 'B':
                                        if (m.first < 7) m.first++;
                                        break;
                                    case 'D':
                                        if (m.second > 0) m.second--;
                                        break;
                                    case 'C':
                                        if (m.second < 7) m.second++;
                                        break;
                                }
                        }

                    } else 
                    {
                        if (key == 10)
                        {
                            if (mode == BOMB)
                            {
                                score -= 120;
                                scored -= 120;
                                break;
                            }
                            if (is_m_selected)
                            {
                                if (mode == ROCKET)
                                    score -= 100;
                                    scored -= 100;
                                break;
                            }
                            is_m_selected = true;
                            if (m.first > 0)
                            {
                                n.first = m.first - 1;
                                n.second = m.second;
                            } else
                            {
                                n.first = m.first + 1;
                                n.second = m.second;
                            }
                        } else if (key == 'b')
                        {
                            if (score >= 120)
                            {
                                mode = BOMB;
                                is_m_selected = false;
                            } else
                            {
                                clear();
                                show("      " + HIGHLIGHT + "not enough score!" + RESET, true);
                                usleep(1 * MEGA);
                            }
                        } else if (key == 'r')
                        {
                            if (score >= 100)
                            {
                                mode = ROCKET;
                                is_m_selected = false;
                            } else
                            {
                                clear();
                                show("      " + HIGHLIGHT + "not enough score!" + RESET, true);
                                usleep(1 * MEGA);
                            }
                        } else if (key == 'h')
                        {
                            if (score >= 70)
                            {
                                states = posible_actions();
                                is_m_selected = true;
                                best_state.first = 0;
                                for (i = 0; i < states.size(); i++)
                                    if (states[i].first > best_state.first)
                                        best_state = states[i];
                                m = best_state.second.first;
                                n = best_state.second.second;
                                score -= 70;
                                scored -= 70;
                            } else
                            {                                
                                clear();
                                show("      " + HIGHLIGHT + "not enough score!" + RESET, true);
                                usleep(1 * MEGA);
                            }
                        } else if (key == 'c')
                        {
                            if (is_m_selected)
                                is_m_selected = false;
                            else
                                mode = NORMAL;
                        } else if (key == 's')
                        {
                            save_data();
                            save_table();
                            clear();
                            cout << "Saving the game..." << endl;
                            usleep(1 * MEGA);
                            return 0;
                        }
                    }
                    clear();
                    if (scored)
                    {
                        show("      " + WARNING +  to_string(scored) + RESET, true);
                        usleep(1 * MEGA);
                    } else
                        show("", true);
                    usleep(10000);
                }
            }
            restoreTerminal();
        #endif
        scored = 0;
        switch (mode)
        {
            case NORMAL:
                swap(table[m.first][m.second], table[n.first][n.second]);
                clear();
                show("", false);
                this_thread::sleep_for(chrono::milliseconds(500));
                is_matched = false;
                if (m.first == n.first)
                {
                    num = check_column(m.second, 0, 8);
                    score += 10 * num;
                    scored += 10 * num;
                    is_matched = is_matched || num;
                    num = check_column(n.second, 0, 8);
                    score += 10 * num;
                    scored += 10 * num;
                    is_matched = is_matched || num;
                    num = check_row(m.first, 0, 8);
                    score += 10 * num;
                    scored += 10 * num;
                    is_matched = is_matched || num;
                } else 
                {
                    num = check_row(m.first, 0, 8);
                    score += 10 * num;
                    scored += 10 * num;
                    is_matched = is_matched || num;
                    num = check_row(n.first, 0, 8);
                    score += 10 * num;
                    scored += 10 * num;
                    is_matched = is_matched || num;
                    num = check_column(m.second, 0, 8);
                    score += 10 * num;
                    scored += 10 * num;
                    is_matched = is_matched || num;
                }
                if (!is_matched)
                {
                    clear();
                    show("          " + WARNING + "false swap!!" + RESET, false);
                    this_thread::sleep_for(chrono::milliseconds(1000));
                    swap(table[m.first][m.second], table[n.first][n.second]);
                }
                break;
            case BOMB:
                for (i = m.first - 1; i <= m.first + 1; i++)
                    for (j = m.second - 1; j <= m.second + 1; j++)
                        if (i >= 0 && i < 8 && j < 8 && j >= 0)
                        {
                            table[i][j] = blank;
                            score += 10;
                            scored += 10;
                        }
                break;
            case ROCKET:
                if (m.first == n.first)
                    for (i = 0; i < 8; i++)
                        table[m.first][i] = blank;
                else
                    for (i = 0; i < 8; i++)
                        table[i][m.second] = blank;
                score += 8 * 10;
                scored += 8 * 10;
                break;
        }
        mode = NORMAL;
        clear();
        if (scored)
        {
            show("      " + WARNING + "+" + to_string(scored) + RESET, false);
            this_thread::sleep_for(chrono::milliseconds(750));
        } else
            show("", false);
        this_thread::sleep_for(chrono::milliseconds(250));
    }
    return 0;
}

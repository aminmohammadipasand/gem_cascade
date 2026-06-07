#include <iostream>
#include <cstdlib>
#include <ctime>
#include <utility>
using namespace std;

/* TODO: deadlock, shuffle, bomb, rocket, hint, board */

typedef enum 
{
    BLANK = 0,
    RED = 31,
    GREEN,
    YELLOW,
    DBLUE,
    PINK,
    LBLUE
} Color;

class Position
{
    public:
        Color color;
        char shape = '@';
        bool operator==(Position& other) 
        {
            if (this->color == other.color && this->shape == other.shape)
                return true;
            return false;
        }
};

Position table[8][8];
Position blank = {.color = BLANK, .shape = ' '};
int score = 0;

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

Color gen_random_color()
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
            random_gem.color = gen_random_color();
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
    random_gem.color = gen_random_color();
    for (i = 0; i < 8; i++)
        if (table[i][col] == blank)
        {
            for (j = i; j > 0; j--)
                table[j][col] = table[j - 1][col];
            table[0][col] = random_gem;
            return (i < 7 && table[i + 1][col] == blank);
        }
    return false;
}

void show()
{
    int i, j;
    cout << "  ";
    for (j = 0; j < 8; j++)
        cout << j << " ";
    cout << endl;    
    for (i = 0; i < 8; i++)
    {
        cout << i << " ";
        for (j = 0; j < 8; j++)
            printf("\033[%dm%c\033[0m ", table[i][j].color, table[i][j].shape);
        cout << endl;
    }
    cout << endl;   
}

int main()
{
    int i, j, num, counter = 0;
    pair<int,int> m, n;
    bool flag, x;
    srand(time(NULL));
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++)
            table[i][j] = blank;
    for (i = 0; i < 8; i++)
        fill_horizontal(i);
    show();
    for (;;)
    {
        cout << "loop begins.\n";
        do
        {
            flag = false;
            for (i = 0; i < 8; i++)
            {
                num = check_column(i, 0, 8);
                score += (1 << counter) * 10 * num;
                num = check_row(i, 0, 8);
                score += (1 << counter) * 10 * num;
            }
            cout << "score: " << score << "\nafter check.\n";
            show();

            for (i = 0; i < 8; i++)
            {
                x = fill_horizontal(i);
                flag = flag || x;
            }
            cout << "flag: " << flag << "\nafter fill.\n";
            show();
            if (flag)
                counter++;
        } while (flag);
        counter = 0;
        cin >> m.first >> m.second;
        cin >> n.first >> n.second;
        swap(table[n.first][n.second], table[m.first][m.second]);
        cout << "after swap\n";
        show();
        if (m.first == n.first)
        {
            num = check_column(m.second, 0, 8);
            score += 10 * num;
            flag = num;
            num = check_column(n.second, 0, 8);
            score += 10 * num;
            flag = num || flag;
            num = check_row(m.first, 0, 8);
            score += 10 * num;
            flag = num || flag;
        }
        if (m.second == n.second)
        {
            num = check_row(m.first, 0, 8);
            score += 10 * num;
            flag = num;
            num = check_row(n.first, 0, 8);
            score += 10 * num;
            flag = num || flag;
            num = check_column(n.second, 0, 8);
            score += 10 * num;
            flag = num || flag;
        }
        if (!flag)
            swap(table[n.first][n.second], table[m.first][m.second]);
        else
            cout << "true swapping!!" << endl;
        cout << "after checking swap\n";
        show();
        cout << "score: " << score << endl;
    }
    return 0;
}

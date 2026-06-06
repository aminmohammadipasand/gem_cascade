#include <iostream>
#include <cstdlib>
#include <ctime>
#include <utility>
using namespace std;

typedef enum 
{
    EMPTY = 0,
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
Position blank = {.color = EMPTY, .shape = ' '};

int check_column(int col, int start, int stop)
{
    // cout << "check col: " << col << endl;
    int i, top, down, j, out = 0;
    for (i = start; i < stop; i++)
    {
        top = 0;
        down = 0;
        for (j = 1; i + j < 8 && table[i][col] == table[i + j][col]; j++)
            down++;
        if (down > 1)
        {
            for (j = 0; j <= down; j++)
                table[i + j][col] = blank;
            i += down;
            return down + 1;
        }
    }
    return 0;
}

int check_row(int row, int start, int stop)
{
    // cout << "check row: " << row << endl;
    int i, top, right, j, out = 0;
    for (i = start; i < stop; i++)
    {
        top = 0;
        right = 0;
        for (j = 1; i + j < 8 && table[row][i] == table[row][i + j]; j++)
            right++;
        if (right > 1)
        {
            for (j = 0; j <= right; j++)
                table[row][i + j] = blank;
            i += right;
            return right + 1;
        }
    }
    return 0;
}

Color gen_random_color()
{
    Color out = (Color)(rand() % 6 + 31);
    return out;
}

void fill_horizontal(int row)
{
    int i, j;
    Position random_gem;
    for (i = 0; i < 8; i++)
        if (table[row][i] == blank)
        {
            random_gem.color = gen_random_color();
            for (j = row; j > 0; j--)
                table[j][i] = table[j - 1][i];
            table[0][i] = random_gem;
        }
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
    int i, j;
    pair<int,int> m, n;
    bool flag, x, y;
    srand(time(NULL));
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++)
            table[i][j] = blank;
    for (i = 0; i < 8; i++)
        fill_horizontal(i);
    show();
    for (;;)
    {
        do
        {
            flag = false;
            for (i = 0; i < 8; i++)
            {
                x = check_column(i, 0, 8);
                y = check_row(i, 0, 8);
                flag = flag || x || y;
            }
            cout << "after check.\n";
            show();

            for (i = 0; i < 8; i++)
                fill_horizontal(i);
            cout << "after fill.\n";
            show();
        } while (flag);
        cin >> m.first >> m.second;
        cin >> n.first >> n.second;
        swap(table[n.first][n.second], table[m.first][m.second]);
        cout << "after swap\n";
        show();
        if (m.first == n.first)
        {
            x = check_column(m.second, 0, 8);
            x = check_column(n.second, 0, 8) || x;
            x = check_row(m.first, 0, 8) || x;
        }
        if (m.second == n.second)
        {
            x = check_row(m.first, 0, 8);
            x = check_row(n.first, 0, 8) || x;
            x = check_column(n.second, 0, 8) || x;
        }
        if (!x)
            swap(table[n.first][n.second], table[m.first][m.second]);
        else
            cout << "true swapping!!" << endl;
        cout << "after checking swap\n";
        show();
    }
    return 0;
}

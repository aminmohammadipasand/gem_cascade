#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <utility>
using namespace std;

/* TODO: bomb, rocket, hint, board */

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
        string display()
        {
            return "\033[" + to_string(this->color) + "m" + this->shape + "\033[0m";
        }
};

Position table[8][8];
Position blank = {.color = BLANK, .shape = ' '};
int score = 0, counter = 0;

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
    bool flag, x;
    int i, num;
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
        cout << "score: " << score << "\n";
        for (i = 0; i < 8; i++)
        {
            x = fill_horizontal(i);
            flag = flag || x;
        }
        cout << "flag: " << flag << "\n";
        if (flag)
            counter++;
    } while (flag);

}

void check_deadlock()
{
    vector<pair<int, pair<pair<int,int>,pair<int,int>>>> res;
    res = posible_actions();
    while (res.empty())
    {
        shuffle();
        make_stable();
        res = posible_actions();
    }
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
            cout << table[i][j].display() << " ";
        cout << endl;
    }
    cout << endl;   
}

int main()
{
    int i, j, num;
    pair<int,int> m, n;
    bool flag;
    srand(time(NULL));
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++)
            table[i][j] = blank;
    for (i = 0; i < 8; i++)
        fill_horizontal(i);
    for (;;)
    {
        cout << "loop begins.\n";
        cout << "1\n";
        show();
        make_stable();
        counter = 0;
        // stable status
        cout << "2\n";
        show();
        check_deadlock();
        cout << "3\n";
        show();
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

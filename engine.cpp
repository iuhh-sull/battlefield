#include <iomanip>
#include "engine.h"
#include "terrain.h"
#include "unit.h"
#include "actions.h"
#include "algorithms.h"
#include <vector>
#include <algorithm>

using namespace std;

// Forward declaration of auxiliary functions
void printHLine(ostream &os, int n);
string getDpSymbol(dp_mode dp);
Grid<int> getFieldCosts(const Field &field, Unit *u);
bool performMove(ostream &os, istream &is, Field &field, Unit *u);
bool performAction(Field &field, istream &is, ostream &os, Unit *u, Action act);
bool performAttack(ostream &os, istream &is, Field &field, Unit *u);
Grid<bool> getActableUnits(const Field &field);
pair<int, int> enemyMove(Field &field, Unit *u);
pair<int, int> findTarget(Field &field, Unit *u);

// load terrains and units into field
void loadMap(std::istream &is, Field &field)
{
    // Fill in your code here
    int NT, NU;
    is >> NT >> NU;
    is.ignore();
    for (int i = 0; i < NT; i++)
    {
        int row, col;
        char fld;
        TerrainType tp = PLAIN;
        is >> row >> col >> fld;
        is.ignore();
        switch (fld)
        {
        case 'P':
            tp = PLAIN;
            break;
        case 'M':
            tp = MOUNTAIN;
            break;
        case 'O':
            tp = OCEAN;
            break;
        case 'W':
            tp = MARSH;
            break;
        default:
            break;
        }
        field.setTerrain(tp, row, col);
    }
    for (int i = 0; i < NU; i++)
    {
        int row, col;
        char unt;
        bool sd;
        UnitType tp = SOLDIER;
        is >> row >> col >> unt;
        is.ignore();
        switch (unt)
        {
        case 'S':
            tp = SOLDIER;
            sd = true;
            break;
        case 'T':
            tp = TANK;
            sd = true;
            break;
        case 'B':
            tp = BEE;
            sd = false;
            break;
        case 'F':
            tp = FLIGHTER_JET;
            sd = true;
            break;
        case 'H':
            tp = HYDRALISK;
            sd = false;
            break;

        default:
            break;
        }
        field.setUnit(tp, sd, row, col);
    }
}

// Main loop for playing the game
void play(Field &field, istream &is, ostream &os)
{
    while (is)
    {
        // new turn
        field.fieldResetActable();
        // judge if there is any actable unit.
        bool flag = false, side_t = false, side_f = false; // 有无可操作对象，双方是否还有存活单位
        char ending;

        displayField(os, field);

        for (size_t i = 0; i < field.getHeight(); i++)
        {
            for (size_t j = 0; j < field.getWidth(); j++)
            {
                if (field.getUnit(i, j) != nullptr)
                {
                    if (field.getUnit(i, j)->getSide())
                    {
                        side_t = true;
                        continue;
                    }
                    if (!field.getUnit(i, j)->getSide())
                    {
                        side_f = true;
                        continue;
                    }
                    if (side_t && side_f)
                        break;
                }
            }
            if (side_t && side_f)
                break;
        }

        if (!side_f)
        {
            os << "Won" << endl;
            return;
        }
        else if (!side_t)
        {
            os << "Failed" << endl;
            return;
        }

        do
        {
            flag = false;
            side_t = false;
            side_f = false;
            Grid<bool> grd = getActableUnits(field);
            for (size_t i = 0; i < grd.numRows(); i++)
            {
                for (size_t j = 0; j < grd.numCols(); j++)
                {
                    if (grd[i][j])
                    {
                        flag = true;
                        break;
                    }
                }
                if (flag)
                    break;
            }
            // if not, end this turn.
            if (!flag)
            {
                os << "No more actable units." << endl;
                break;
            }

            Grid<bool> selectableRange = getActableUnits(field);
            displayField(os, field, selectableRange, DP_SELECT);

            // asking if end the turn or not
            do
            {
                os << "End this turn (y,n)?" << endl;
                if (!(is >> ending))
                    return;
                if (ending != 'y' && ending != 'n')
                    os << "Invalid input!" << endl;
            } while (ending != 'y' && ending != 'n');
            if (ending == 'y')
                break;

            int R, C, N; // 坐标行、列、操作选择（下标+1）
                         // select unit
            do
            {
                os << "Please select a unit:" << endl;
                if (!(is >> R >> C))
                    return;
                bool in_bounds = R >= 0 && C >= 0 && (size_t)R < field.getHeight() && (size_t)C < field.getWidth();
                if (!in_bounds || field.getUnit(R, C) == nullptr)
                {
                    os << "No unit at (" << R << ", " << C << ")!" << endl;
                }
                else if (field.getUnit(R, C)->getSide() == false)
                {
                    os << "Unit at (" << R << ", " << C << ") is an enemy!" << endl;
                }
                else if (!field.getUnit(R, C)->getActable())
                {
                    os << "Unit at (" << R << ", " << C << ") is not actable!" << endl;
                }
                else
                    break;
            } while (true);

            // select action
            vector<Action> act = getActions(field.getUnit(R, C));
            if (!field.getUnit(R, C)->getMoveActable())
            {
                act.erase(remove(act.begin(), act.end(), MOVE), act.end());
            }
            if (!field.getUnit(R, C)->getAttackActable())
            {
                act.erase(remove(act.begin(), act.end(), ATTACK), act.end());
            }
            for (size_t i = 0; i < act.size(); i++)
            {
                string action = "";
                Action ac = act[i];
                if (ac == MOVE)
                    action = "Move";
                else if (ac == ATTACK)
                    action = "Attack";
                else if (ac == SKIP)
                    action = "Skip";
                os << i + 1 << '.' << action << ' ';
            }
            os << endl;

            do
            {
                os << "Select your action:" << endl;
                if (!(is >> N))
                    return;
                if (N <= 0 || static_cast<size_t>(N) > act.size())
                    os << "Invalid action!" << endl;
            } while (N <= 0 || static_cast<size_t>(N) > act.size());
            // perform action
            // A function called performAction is defined below.
            // You can use it or define your own version.
            performAction(field, is, os, field.getUnit(R, C), act[N - 1]);

            //   // The following line is needed in task 1 and task2.
            //   // It avoids entering the next loop
            //   // when reaches the end of the input data.
            //   // Remove it in task 3 and task 4.
            //   if (is.eof()) break;
        } while (flag && ending != 'y');

        // 敌方回合
        bool has_unit = false;
        for (size_t r = 0; r < field.getHeight(); r++)
        {
            for (size_t c = 0; c < field.getWidth(); c++)
            {
                if (field.getUnit(r, c) != nullptr && field.getUnit(r, c)->getSide() == true)
                {
                    has_unit = true;
                    break;
                }
            }
            if (has_unit)
                break;
        }
        if (!has_unit)
        {
            displayField(os, field);
            os << "Failed" << endl;
            return;
        }

        for (int i = (int)field.getHeight() - 1; i >= 0; i--)
        {
            for (int j = (int)field.getWidth() - 1; j >= 0; j--)
            {
                has_unit = false;
                for (size_t r = 0; r < field.getHeight(); r++)
                {
                    for (size_t c = 0; c < field.getWidth(); c++)
                    {
                        if (field.getUnit(r, c) != nullptr && field.getUnit(r, c)->getSide() == true)
                        {
                            has_unit = true;
                            break;
                        }
                    }
                    if (has_unit)
                        break;
                }
                if (!has_unit)
                    break;
                if (field.getUnit(i, j) != nullptr && field.getUnit(i, j)->getSide() == false && field.getUnit(i, j)->getMoveActable())
                {
                    pair<int, int> target = enemyMove(field, field.getUnit(i, j));
                    if (target.first != -1 && target.second != -1)
                    {
                        moveUnit(field, field.getUnit(i, j), target.first, target.second);
                        field.getUnit(target.first, target.second)->moveActed();
                        pair<int, int> attack_target = findTarget(field, field.getUnit(target.first, target.second));
                        if (attack_target.first != -1)
                        {
                            field.attack(field, field.getUnit(target.first, target.second), field.getUnit(attack_target.first, attack_target.second));
                            if (field.getUnit(target.first, target.second) != nullptr)
                                field.getUnit(target.first, target.second)->attackActed();
                        }
                    }
                }
            }
        }
        for (int i = 0; i < (int)field.getHeight(); i++)
        {
            for (int j = 0; j < (int)field.getWidth(); j++)
            {
                if (field.getTerrain(i, j).getType() == MARSH)
                {
                    for (int row = max(0, i - 2); row < min(i + 3, (int)field.getHeight()); row++)
                    {
                        for (int col = max(0, j - 2); col < min(j + 3, (int)field.getWidth()); col++)
                        {
                            if (field.getUnit(row, col) != nullptr)
                            {
                                field.getUnit(row, col)->got_attacked(1);
                                if (field.getUnit(row, col)->getHP() <= 0)
                                    field.clearUnit(row, col);
                            }
                        }
                    }
                }
            }
        }
    }
}

// Display the field on the out stream os
void displayField(ostream &os, const Field &field, const Grid<bool> &grd, dp_mode dp)
{
    int height = field.getHeight();
    int width = field.getWidth();
    string dp_symbol = getDpSymbol(dp);

    os << endl;
    // Print the x coordinates
    os << "  ";
    for (int i = 0; i < width; i++)
        os << setw(3) << i << " ";
    os << endl;

    printHLine(os, width);
    for (int i = 0; i < height; i++)
    {
        os << setw(2) << i;
        for (int j = 0; j < width; j++)
        {
            os << '|';
            const Unit *u = field.getUnit(i, j);
            Terrain t = field.getTerrain(i, j);
            string sym;
            int width = 3;
            if (grd.inBounds(i, j) && grd[i][j])
            {
                os << setw(1) << dp_symbol;
                width -= 1;
            }

            if (u != nullptr)
            {
                sym += u->getSymbol();
                sym += to_string(u->getHP());
            }
            else
                sym += t.getSymbol();
            os << setw(width) << sym;
        }
        os << '|' << endl;
        printHLine(os, width);
    }
    os << endl;
}

// Print the horizontal line
void printHLine(ostream &os, int n)
{
    os << "  ";
    for (int i = 0; i < n; i++)
        os << "+---";
    os << "+" << endl;
}

// symbol used in displayField
string getDpSymbol(dp_mode dp)
{
    if (dp == DP_MOVE)
        return ".";
    if (dp == DP_ATTACK)
        return "*";
    if (dp == DP_SELECT)
        return "+";
    return " ";
}

bool performAction(Field &field, istream &is, ostream &os, Unit *u, Action act)
{
    switch (act)
    {
    case MOVE:
        if (performMove(os, is, field, u))
        {
            u->moveActed();
            return true;
        }
        return false;

    case ATTACK:
        if (performAttack(os, is, field, u))
        {
            u->attackActed();
            return true;
        }
        return false;

    case SKIP:
        return true;

    default:
        os << "(Action not implemented yet)" << endl;
        return false;
    }
}

// Perform the move action
// The implementation is incomplete
bool performMove(ostream &os, istream &is, Field &field, Unit *u)
{
    int R, C;
    // Display the reachable points
    Grid<bool> grd =
        searchReachable(getFieldCosts(field, u), u->getRow(), u->getCol(), u->getMovPoints());

    displayField(os, field, grd, DP_MOVE);
    do
    {
        os << "Please enter your destination:" << endl;
        if (!(is >> R >> C))
            return false;
        if (!grd.inBounds(R, C) || !grd[R][C])
        {
            os << "Not a valid destination" << endl;
        }
    } while (!grd.inBounds(R, C) || !grd[R][C]);
    moveUnit(field, u, R, C);

    return true;
}

// Perform the attack action
bool performAttack(ostream &os, istream &is, Field &field, Unit *u)
{
    int R, C;
    Grid<bool> grd = getAttackRange(field, u);
    displayField(os, field, grd, DP_ATTACK);
    do
    {
        os << "Please enter your target:" << endl;
        if (!(is >> R >> C))
            return false;
        if (!grd.inBounds(R, C) || !grd[R][C])
        {
            os << "Not a valid target" << endl;
        }
    } while (!grd.inBounds(R, C) || !grd[R][C]);
    if (u->getType() == FLIGHTER_JET && field.getUnit(R, C) == nullptr)
    {
        field.setUnit(SOLDIER, false, R, C);
    }
    Unit *target = field.getUnit(R, C);
    if (u->getType() == TANK && target == nullptr && field.getTerrain(R, C).getType() == MOUNTAIN)
    {
        field.clearTerrain(R, C);
        return true;
    }
    field.attack(field, u, target);
    return true;
}

// Convert field to costs
// The cost should depend on the terrain type and unit type
Grid<int> getFieldCosts(const Field &field, Unit *u)
{
    int h = field.getHeight();
    int w = field.getWidth();
    Grid<int> costs(h, w);

    for (int i = 0; i < h; i++)
    {
        for (int j = 0; j < w; j++)
        {
            if (u->getPosition() == LAND)
            {
                switch (field.getTerrain(i, j).getType())
                {
                case PLAIN:
                    costs[i][j] = 1;
                    break;
                case MOUNTAIN:
                    costs[i][j] = 100;
                    break;
                case OCEAN:
                    costs[i][j] = 100;
                    break;
                case MARSH:
                    costs[i][j] = 1;
                    break;
                default:
                    costs[i][j] = 100;
                }
                if (field.getUnit(i, j) != nullptr && field.getUnit(i, j) != u)
                    costs[i][j] = 100;
            }
            else if (u->getPosition() == AIR)
            {
                switch (field.getTerrain(i, j).getType())
                {
                case PLAIN:
                    costs[i][j] = 1;
                    break;
                case MOUNTAIN:
                    costs[i][j] = 100;
                    break;
                case OCEAN:
                    costs[i][j] = 1;
                    break;
                case MARSH:
                    costs[i][j] = 100;
                    break;
                default:
                    costs[i][j] = 100;
                }
                if (field.getUnit(i, j) != nullptr && field.getUnit(i, j) != u)
                    costs[i][j] = 100;
            }
        }
    }
    return costs;
}

Grid<bool> getAttackRange(const Field &field, Unit *u)
{
    int h = field.getHeight();
    int w = field.getWidth();
    Grid<bool> attack_range(h, w);
    int row = u->getRow();
    int col = u->getCol();

    switch (u->getType())
    {
    case SOLDIER:
    case BEE:
    case HYDRALISK:
        for (int i = 0; i < h; i++)
        {
            for (int j = 0; j < w; j++)
            {
                if ((i == row && abs(j - col) == 1) ||
                    (j == col && abs(i - row) == 1))
                {
                    attack_range[i][j] = true;
                }
            }
        }
        return attack_range;
    case TANK:
        for (int i = row; i < h; i++)
        {
            if (i == row)
                continue;
            attack_range[i][col] = true;
            if (field.getUnit(i, col) != nullptr || field.getTerrain(i, col).getType() != PLAIN)
                break;
        }
        for (int i = row; i >= 0; i--)
        {
            if (i == row)
                continue;
            attack_range[i][col] = true;
            if (field.getUnit(i, col) != nullptr || field.getTerrain(i, col).getType() != PLAIN)
                break;
        }
        for (int j = col; j < w; j++)
        {
            if (j == col)
                continue;
            attack_range[row][j] = true;
            if (field.getUnit(row, j) != nullptr || field.getTerrain(row, j).getType() != PLAIN)
                break;
        }
        for (int j = col; j >= 0; j--)
        {
            if (j == col)
                continue;
            attack_range[row][j] = true;
            if (field.getUnit(row, j) != nullptr || field.getTerrain(row, j).getType() != PLAIN)
                break;
        }
        return attack_range;
    case FLIGHTER_JET:
        if (row - 2 >= 0)
            attack_range[row - 2][col] = true;
        if (row + 2 < h)
            attack_range[row + 2][col] = true;
        if (col - 2 >= 0)
            attack_range[row][col - 2] = true;
        if (col + 2 < w)
            attack_range[row][col + 2] = true;
        return attack_range;
    }
}
Grid<bool> getActableUnits(const Field &field)
{
    int h = field.getHeight();
    int w = field.getWidth();
    Grid<bool> actable_units(h, w);
    for (int i = 0; i < h; i++)
    {
        for (int j = 0; j < w; j++)
        {
            if (field.getUnit(i, j) != nullptr && field.getUnit(i, j)->getSide() == true)
            {
                if (field.getUnit(i, j)->getActable())
                    actable_units[i][j] = true;
            }
        }
    }
    return actable_units;
}

int unitDistance(Unit *u, int row, int col)
{
    return abs(u->getRow() - row) + abs(u->getCol() - col);
}

pair<int, int> enemyMove(Field &field, Unit *u)
{
    Grid<bool> move_range = searchReachable(getFieldCosts(field, u), u->getRow(), u->getCol(), u->getMovPoints());
    pair<int, int> target = {-1, -1};
    int dist = 10000;
    for (size_t i = 0; i < field.getHeight(); i++)
    {
        for (size_t j = 0; j < field.getWidth(); j++)
        {
            if (move_range[i][j])
            {
                for (size_t r = 0; r < field.getHeight(); r++)
                {
                    for (size_t c = 0; c < field.getWidth(); c++)
                    {
                        if (field.getUnit(r, c) != nullptr && field.getUnit(r, c)->getSide() == true)
                        {
                            int cand_dist = abs((int)i - (int)r) + abs((int)j - (int)c);
                            if (target.first == -1 || cand_dist < dist)
                            {
                                target = {i, j};
                                dist = cand_dist;
                            }
                        }
                    }
                }
            }
        }
    }
    return target;
}

pair<int, int> findTarget(Field &field, Unit *u)
{
    Grid<bool> attack_range = getAttackRange(field, u);
    pair<int, int> target = {-1, -1};
    int dist = 10000;
    for (size_t i = 0; i < field.getHeight(); i++)
    {
        for (size_t j = 0; j < field.getWidth(); j++)
        {
            if (attack_range[i][j])
            {
                if (field.getUnit(i, j) != nullptr && field.getUnit(i, j)->getSide() == true)
                {
                    if (target.first == -1 || unitDistance(u, i, j) < dist)
                    {
                        target = {i, j};
                        dist = unitDistance(u, i, j);
                    }
                }
            }
        }
    }
    return target;
}

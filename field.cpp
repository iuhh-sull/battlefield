#include <cassert>
#include "field.h"

// Constructor
Field::Field(int h, int w)
    : units(h, w), terrains(h, w) {}

// Destructor
// Reclaim all the units
Field::~Field()
{
    for (size_t i = 0; i < units.numRows(); i++)
        for (size_t j = 0; j < units.numCols(); j++)
            if (units[i][j] != nullptr)
                delete units[i][j];
}

// Get the height of the field
size_t Field::getHeight() const
{
    return units.numRows();
}

// Get the width of the field
size_t Field::getWidth() const
{
    return units.numCols();
}

// Get the unit at row and col
Unit *Field::getUnit(int row, int col) const
{
    assert(units.inBounds(row, col));

    return units[row][col];
}

// Get the terrain at row and col
Terrain Field::getTerrain(int row, int col) const
{
    return terrains[row][col];
}
// Set the unit at row and col
void Field::setUnit(UnitType type, bool sd, int row, int col)
{
    if (!units.inBounds(row, col))
        return;
    if (units[row][col] != nullptr)
    {
        delete units[row][col];
    }
    units[row][col] = new Unit(type, sd, row, col);
}
// Set the terrain at row and col
void Field::setTerrain(TerrainType type, int row, int col)
{
    if (!terrains.inBounds(row, col))
        return;
    terrains[row][col].setType(type);
}

bool Field::moveUnit(int srow, int scol, int trow, int tcol)
{
    assert(units.inBounds(srow, scol));
    assert(units.inBounds(trow, tcol));
    if (srow == trow && scol == tcol)
        return true;
    units[trow][tcol] = units[srow][scol];
    units[srow][scol] = nullptr;
    units[trow][tcol]->move(trow, tcol);

    return true;
}

void Field::clearUnit(int row, int col)
{
    if (units[row][col] != nullptr)
    {
        delete units[row][col];
        units[row][col] = nullptr;
    }
}

void Field::clearTerrain(int row, int col)
{
    terrains[row][col].setType(PLAIN);
}

void Field::attack(Field &field, Unit *attacker, Unit *target)
{
    if (target == nullptr)
        return;
    if (attacker->getType() != FLIGHTER_JET)
    {
        target->got_attacked(attacker->getAtk());
        if (attacker->getType() == HYDRALISK)
        {
            target->disarmed();
        }
        if (attacker->getType() == TANK || attacker->getType() == HYDRALISK)
        {
            repel(field, attacker, target);
        }
        else if (target->getHP() <= 0)
        {
            field.clearUnit(target->getRow(), target->getCol());
        }
    }
    else
    {
        int sign = 1;
        int delta_row[5] = {1, 0, -1, 0}, delta_col[5] = {0, 1, 0, -1};
        if (target->getSide())
            sign = -1;
        target->got_attacked(sign * attacker->getAtk());
        for (int i = 0; i < 4; i++)
        {
            if (target->getRow() + delta_row[i] < 0 || target->getRow() + delta_row[i] >= (int)field.getHeight() || target->getCol() + delta_col[i] < 0 || target->getCol() + delta_col[i] >= (int)field.getWidth())
                continue;
            if (field.getUnit(target->getRow() + delta_row[i], target->getCol() + delta_col[i]) != nullptr)
                repel(field, target, field.getUnit(target->getRow() + delta_row[i], target->getCol() + delta_col[i]));
        }
        if (target->getHP() <= 0)
        {
            int row = target->getRow();
            int col = target->getCol();
            field.clearUnit(row, col);
        }
    }
}

void Field::repel(Field &field, Unit *attacker, Unit *target)
{
    if (attacker == nullptr || target == nullptr)
        return;
    if (attacker == target)
        return;
    int dr = target->getRow() - attacker->getRow();
    int dc = target->getCol() - attacker->getCol();

    if (dr != 0)
        dr = dr > 0 ? 1 : -1;
    if (dc != 0)
        dc = dc > 0 ? 1 : -1;
    if (dr == 0 && dc == 0)
        return;

    int nr = target->getRow() + dr;
    int nc = target->getCol() + dc;

    if (nr < 0 || nr >= (int)field.getHeight() || nc < 0 || nc >= (int)field.getWidth())
    {
        if (target->getHP() <= 0)
            field.clearUnit(target->getRow(), target->getCol());
        return;
    }
    if (field.getUnit(nr, nc) != nullptr)
    {
        target->got_attacked(1);
        field.getUnit(nr, nc)->got_attacked(1);
        if (field.getUnit(nr, nc)->getHP() <= 0)
            field.clearUnit(nr, nc);
        if (target->getHP() <= 0)
            field.clearUnit(target->getRow(), target->getCol());
        return;
    }
    else if (field.getTerrain(nr, nc).getType() == MOUNTAIN)
    {
        target->got_attacked(1);
        field.clearTerrain(nr, nc);
        if (target->getHP() <= 0)
            field.clearUnit(target->getRow(), target->getCol());
        return;
    }
    else if (field.getTerrain(nr, nc).getType() == OCEAN)
    {
        if (target->getPosition() == LAND)
            field.clearUnit(target->getRow(), target->getCol());
        else
        {
            moveUnit(target->getRow(), target->getCol(), nr, nc);
            if (target->getHP() <= 0)
                field.clearUnit(nr, nc);
        }
        return;
    }
    else if (field.getTerrain(nr, nc).getType() == MARSH)
    {
        if (target->getPosition() == LAND)
        {
            moveUnit(target->getRow(), target->getCol(), nr, nc);
            if (target->getHP() <= 0)
                field.clearUnit(nr, nc);
        }
        else if (target->getHP() <= 0)
            field.clearUnit(target->getRow(), target->getCol());
        return;
    }
    else if (field.getTerrain(nr, nc).getType() == PLAIN)
        moveUnit(target->getRow(), target->getCol(), nr, nc);

    if (target->getHP() <= 0)
        field.clearUnit(target->getRow(), target->getCol());

    return;
}

void Field::fieldResetActable()
{
    for (size_t i = 0; i < units.numRows(); i++)
    {
        for (size_t j = 0; j < units.numCols(); j++)
        {
            if (units[i][j] != nullptr)
            {
                units[i][j]->resetActable();
            }
        }
    }
}

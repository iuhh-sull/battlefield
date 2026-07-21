#ifndef FIELD_H_INCLUDED
#define FIELD_H_INCLUDED

#include "Grid.h"
#include "terrain.h"
#include "unit.h"

/* Battle field */
class Field
{
public:
    // Constructor
    Field(int h, int w);
    // Destructor
    ~Field();

    // Get the height and width of the field
    size_t getHeight() const;
    size_t getWidth() const;

    // Get the unit at row and col
    Unit *getUnit(int row, int col) const;

    // Get the terrain at row and col
    Terrain getTerrain(int row, int col) const;

    // Move a unit to a different coordinate
    // Return false if the target coordinate is already occupied
    bool moveUnit(int srow, int scol, int trow, int tcol);
    // set new units
    void setUnit(UnitType type, bool sd, int srow, int scol);
    void setTerrain(TerrainType type, int srow, int scol);
    void clearUnit(int row, int col);
    void clearTerrain(int row, int col);
    // unit performs attack action
    void attack(Field &field, Unit *attacker, Unit *target);
    void repel(Field &field, Unit *attacker, Unit *target);
    void fieldResetActable();

private:
    // Store the units
    Grid<Unit *> units;
    // Store the terrains
    Grid<Terrain> terrains;
};
#endif // FIELD_H_INCLUDED

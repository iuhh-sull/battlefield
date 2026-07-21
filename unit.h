#ifndef UNITS_H_INCLUDED
#define UNITS_H_INCLUDED

#include <string>
#include <vector>

/* Type of Units */
enum UnitType {SOLDIER, TANK, BEE, FLIGHTER_JET, HYDRALISK};
enum Position {LAND, AIR};

/* Class for units */
class Unit {
public:
    Unit(UnitType u, bool sd, int row, int col);

    // UnitType information
    std::string getSymbol() const;

    // Get the coordinate of the current unit
    int getRow() const;
    int getCol() const;
    UnitType getType() const;
    Position getPosition() const;
    int getHP() const;
    int getAtk() const;

    // Set the coordinates
    void setCoord(int row, int col);

    // unit performs move action
    void move(int row, int col);

    void got_attacked(int atk);

    // Check which side the unit belongs to
    bool getSide() const;

    // Get movement point, which depends on unit type
    int getMovPoints() const;

    bool getActable();
    bool getMoveActable() const;
    bool getAttackActable() const;
    void resetActable();
    void moveActed();
    void attackActed();
    void disarmed();

private:
    UnitType type;
    Position position;
    bool side, ifDisarm;
    int urow, ucol, hp, atk;
    std::vector<bool> actable; // move and attack
};

#endif // UNITS_H_INCLUDED

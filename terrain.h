#ifndef TERRAIN_H_INCLUDED
#define TERRAIN_H_INCLUDED

#include <string>

// TerrainType
enum TerrainType
{
    PLAIN,
    MOUNTAIN,
    OCEAN,
    MARSH
};

class Terrain
{
public:
    Terrain();
    void setType(TerrainType t);
    std::string getSymbol();
    TerrainType getType() const
    {
        return ttype;
    };

private:
    TerrainType ttype;
};

#endif // TERRAIN_H_INCLUDED

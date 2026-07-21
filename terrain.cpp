#include <cassert>
#include "terrain.h"

// Constructor
Terrain::Terrain()
    : ttype(PLAIN) {}

void Terrain::setType(TerrainType t)
{
    ttype = t;
}

std::string Terrain::getSymbol()
{
    switch (ttype)
    {
    case PLAIN:
        return "  ";
    case OCEAN:
        return "~~";
    case MOUNTAIN:
        return "/\\";
    case MARSH:
        return "\\/";
    default:
        break;
    }

    // assert(false);
    return "";
}
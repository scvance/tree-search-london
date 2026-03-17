#include <unordered_map>
#include <unordered_set>
#include <string>
#include <functional>
#include <vector>

#ifndef UTILS_H
#define UTILS_H

enum CardType
{
    CIRCLE,
    SQUARE,
    PENTAGON,
    TRIANGLE,
    RANDOM,
    RAILROAD
};

enum CardColor
{
    RED,
    BLUE
};

enum PencilColor
{
    RED_PENCIL,
    BLUE_PENCIL,
    GREEN_PENCIL,
    PURPLE_PENCIL,
    NONE_PENCIL // Added to handle cases where no pencil color is specified
};

enum Location
{
    TOP_LEFT_SMALL,
    TOP_LEFT_LARGE,
    TOP_MIDDLE,
    TOP_RIGHT_SMALL,
    TOP_RIGHT_LARGE,
    MIDDLE_LEFT,
    MIDDLE_MIDDLE,
    MIDDLE_RIGHT,
    BOTTOM_LEFT_SMALL,
    BOTTOM_LEFT_LARGE,
    BOTTOM_MIDDLE,
    BOTTOM_RIGHT_SMALL,
    BOTTOM_RIGHT_LARGE
};

struct Card
{
    CardType type;
    CardColor color;
    bool operator==(const Card &other) const
    {
        return this->type == other.type && this->color == other.color;
    }
};

inline void hash_combin(std::size_t &seed, std::size_t value)
{
    seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
}
// hash function for card
namespace std
{
    template <>
    struct hash<Card>
    {
        std::size_t operator()(const Card &c) const
        {
            size_t seed = 0;
            hash_combin(seed, std::hash<int>()(c.type));
            hash_combin(seed, std::hash<int>()(c.color));
            return seed;
        }
    };
}

struct Position
{
    int x, y;

    // Define equality operator for use in unordered_map
    bool operator==(const Position &other) const
    {
        return x == other.x && y == other.y;
    }
};

// Specialize std::hash for Position
namespace std
{
    template <>
    struct hash<Position>
    {
        std::size_t operator()(const Position &p) const
        {
            return std::hash<int>()(p.x) ^ (std::hash<int>()(p.y) << 1);
        }
    };
}

struct Score
{
    std::unordered_map<Location, int> locationScores;
    std::unordered_map<PencilColor, std::unordered_map<Location, int>> pencilColorScores;
    int riverCrossings;
    std::unordered_map<Position, std::vector<PencilColor>> pencilColorsUsed;
    Score() : riverCrossings(0) {};
};

extern std::unordered_map<std::string, CardType> cardTypeMap;
extern std::unordered_map<std::string, Location> locationMap;
extern std::unordered_map<std::string, PencilColor> pencilColorMap;
extern std::unordered_map<std::string, CardColor> cardColorMap;

#endif // UTILS_H
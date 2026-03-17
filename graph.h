#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>
#include "utils.h"
#include <unordered_set>
#include <unordered_map>
#include <functional>
#include <tuple>
#include <list>
#include <memory>

// Assume that Position, CardType, Location, PencilColor, Score, and Card
// are defined in utils.h (or elsewhere) and that they have proper operator== and hash functions.

// Definition of Node.
struct Node
{
    Position position;
    CardType cardType;
    bool isStart;
    bool isTourist;
    Location location;
    PencilColor color;
    bool operator==(const Node &rhs) const
    {
        return position == rhs.position &&
               cardType == rhs.cardType &&
               isStart == rhs.isStart &&
               isTourist == rhs.isTourist &&
               location == rhs.location &&
               color == rhs.color;
    }
};

// Definition of Edge.
struct Edge
{
    Node fromNode;
    Node toNode;
    bool blocked;
    PencilColor pencilColor;
    std::vector<int> blocksEdges; // List of indices of edges that this edge blocks.
    bool crossesRiver;
    bool operator==(const Edge &rhs) const
    {
        return fromNode == rhs.fromNode &&
               toNode == rhs.toNode &&
               blocked == rhs.blocked &&
               pencilColor == rhs.pencilColor &&
               blocksEdges == rhs.blocksEdges &&
               crossesRiver == rhs.crossesRiver;
    }
    Edge(const Node &from, const Node &to, bool blocked, PencilColor pencilColor,
         const std::vector<int> &blocksEdges, bool crossesRiver)
        : fromNode(from), toNode(to), blocked(blocked), pencilColor(pencilColor),
          blocksEdges(blocksEdges), crossesRiver(crossesRiver) {}
    Edge() : blocked(false), pencilColor(NONE_PENCIL), crossesRiver(false) {} // Default constructor

    std::string toString()
    {
        return "Edge from (" + std::to_string(fromNode.position.x) + ", " + std::to_string(fromNode.position.y) +
               ") to (" + std::to_string(toNode.position.x) + ", " + std::to_string(toNode.position.y) +
               "), blocked: " + std::to_string(blocked) +
               ", pencilColor: " + std::to_string(pencilColor) +
               ", crossesRiver: " + std::to_string(crossesRiver);
    }
};

// Utility function for better hashing.
inline void hash_combine(std::size_t &seed, std::size_t value)
{
    seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
}

// Improved hash function for Node.
namespace std
{
    template <>
    struct hash<Node>
    {
        size_t operator()(const Node &node) const
        {
            size_t seed = 0;
            hash_combine(seed, hash<int>()(node.position.x));
            hash_combine(seed, hash<int>()(node.position.y));
            hash_combine(seed, hash<CardType>()(node.cardType));
            hash_combine(seed, hash<bool>()(node.isStart));
            hash_combine(seed, hash<bool>()(node.isTourist));
            hash_combine(seed, hash<Location>()(node.location));
            hash_combine(seed, hash<PencilColor>()(node.color));
            return seed;
        }
    };

    // Hash function for std::vector<int>.
    template <>
    struct hash<std::vector<int>>
    {
        size_t operator()(const std::vector<int> &vec) const
        {
            size_t seed = vec.size();
            for (const int &i : vec)
            {
                hash_combine(seed, hash<int>()(i));
            }
            return seed;
        }
    };

    // Improved hash function for Edge.
    template <>
    struct hash<Edge>
    {
        size_t operator()(const Edge &edge) const
        {
            size_t seed = 0;
            size_t node1_hash = hash<Node>()(edge.fromNode);
            size_t node2_hash = hash<Node>()(edge.toNode);
            if (node1_hash > node2_hash)
                std::swap(node1_hash, node2_hash);
            hash_combine(seed, node1_hash);
            hash_combine(seed, node2_hash);
            hash_combine(seed, hash<bool>()(edge.crossesRiver));
            return seed;
        }
    };
}

class Graph
{
private:
    std::string filename;
    int numRedCardsPlayed;
    Score gameScore;
    // Use a list to hold edges so that pointers remain valid.
    std::list<std::shared_ptr<Edge>> edges;
    std::list<Node> nodes;
    std::vector<std::string> colors;
    // lastMoves now stores shared pointers.
    std::vector<std::shared_ptr<Edge>> lastMoves;
    std::unordered_map<std::shared_ptr<Edge>, PencilColor> edgeToColor;
    std::vector<PencilColor> pencilColorsUsed;
    Node currentNode;
    // Map from Node to a set of shared_ptr<Edge>.
    std::unordered_map<Node, std::unordered_set<std::shared_ptr<Edge>>> graphNodes;
    std::vector<Card> playedCards;
    std::unordered_map<Card, bool> availableCards;
    PencilColor currColor;
    int colorsFinished = 0; // Track how many colors have been played.

public:
    Graph(std::string filename);
    void loadGraph();
    std::string displayGraph();

    std::unordered_set<std::shared_ptr<Edge>> getValidMoves(Position position, Card card);
    // Return edges container.
    std::list<std::shared_ptr<Edge>> getEdges() const { return edges; }

    void setColors(const std::vector<std::string> &colors) { this->colors = colors; }

    bool makeMove(std::shared_ptr<Edge> edge, bool confirmed = false, bool actuallyPlaying = false, bool isNull = false);
    void useEdge(std::shared_ptr<Edge> edge);
    void updateScore(const Edge &edge, bool increaseScore = true);
    void ensureAllMoves();
    void resetScore() { gameScore = Score(); }
    void resetAvailableCards();
    void startGame();
    int calculateScore();
    void drawCard(Card card);
    void removeCard(Card card);
    std::tuple<std::shared_ptr<Edge>, int> findBestMove(Card &card, int depth = 1, int maxDepth = 5);
    void undoMove();
    int getColorsFinished() const { return colorsFinished; }

    std::vector<std::shared_ptr<Edge>>
    getLastMoves() const
    {
        return lastMoves;
    }
};

#endif // GRAPH_H

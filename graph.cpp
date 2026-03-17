#include "graph.h"
#include "utils.h"
#include <string>
#include <iostream>
#include "json.hpp"
#include <fstream>
#include <list>
#include <tuple>
#include <memory>
#include <algorithm>

using json = nlohmann::json;

// Function to parse a Node from JSON.
Node parseNode(const json &j)
{
    // Convert the "color" value from JSON.
    PencilColor color = j["color"] == "null" ? NONE_PENCIL : pencilColorMap[j["color"]];
    return Node{
        {j["xy"][0], j["xy"][1]},   // Position
        cardTypeMap[j["type"]],     // CardType
        j["start"].get<bool>(),     // isStart
        j["tourist"].get<bool>(),   // isTourist
        locationMap[j["location"]], // Location
        color};
}

// Function to parse an Edge from JSON; returns a shared_ptr<Edge>.
std::shared_ptr<Edge> parseEdge(const json &j)
{
    return std::make_shared<Edge>(
        parseNode(j["node1"]),
        parseNode(j["node2"]),
        j["blocked"].get<bool>(),
        NONE_PENCIL, // Default pencilColor; can be updated later.
        j["blocks_edges"].get<std::vector<int>>(),
        j["crosses_river"].get<bool>());
}

void Graph::loadGraph()
{
    std::ifstream file(filename);
    if (!file)
    {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return;
    }
    json j;
    file >> j;

    // Parse nodes.
    for (const auto &nodeJson : j["nodes"])
    {
        nodes.push_back(parseNode(nodeJson));
    }

    // Parse edges.
    for (const auto &edgeJson : j["edges"])
    {
        auto edge = parseEdge(edgeJson);
        edges.push_back(edge);
        // Insert shared pointers into graphNodes for both endpoints.
        graphNodes[edge->fromNode].insert(edge);
        graphNodes[edge->toNode].insert(edge);
    }

    std::cout << "Loaded " << nodes.size() << " nodes and " << edges.size() << " edges from " << filename << std::endl;
}

Graph::Graph(std::string filename) : filename(filename), numRedCardsPlayed(0), gameScore(Score())
{
    loadGraph();
    playedCards = {};
    pencilColorsUsed = {};
    currColor = NONE_PENCIL;
    currentNode = Node(); // Initialize currentNode to an empty Node.
}

void Graph::startGame()
{
    if (colors.empty())
    {
        std::cout << "Error: No colors set for the game." << std::endl;
        return;
    }
    std::string firstColor = colors[0];
    PencilColor initialColor = pencilColorMap[firstColor];
    currColor = initialColor;
    playedCards.clear();
    for (auto &node : nodes)
    {
        if (node.color == initialColor && node.isStart)
        {
            currentNode = node;
            break;
        }
    }
    gameScore.locationScores[currentNode.location] = 1;
    resetAvailableCards();
    std::cout << "Current Node: (" << currentNode.position.x << ", " << currentNode.position.y
              << ") with color " << firstColor << std::endl
              << std::endl;
}

std::unordered_set<std::shared_ptr<Edge>> Graph::getValidMoves(Position position, Card card)
{
    Node posNode;
    if (position == currentNode.position)
    {
        posNode = currentNode;
    }
    else
    {
        // Find the node at the given position.
        auto it = std::find_if(nodes.begin(), nodes.end(), [&position](const Node &node)
                               { return node.position == position; });
        if (it != nodes.end())
        {
            posNode = *it;
        }
        else
        {
            return {}; // No valid node found at this position.
        }
    }

    std::unordered_set<std::shared_ptr<Edge>> validMoves;
    std::unordered_set<std::shared_ptr<Edge>> possibleEdges = graphNodes[posNode];
    for (auto &edge : possibleEdges)
    {
        if (((edge->fromNode.position == position && (edge->toNode.cardType == card.type || card.type == RANDOM || edge->toNode.cardType == RANDOM)) ||
             (edge->toNode.position == position && (edge->fromNode.cardType == card.type || card.type == RANDOM || edge->fromNode.cardType == RANDOM))) &&
            !edge->blocked)
        {
            // std::cout << edge->toString() << std::endl
            //           << std::endl;
            validMoves.insert(edge);
        }
    }
    return validMoves;
}

bool Graph::makeMove(std::shared_ptr<Edge> edge, bool confirmed, bool actuallyPlaying, bool isNull)
{
    if (actuallyPlaying && edge != nullptr)
    {
        if (edgeToColor.find(edge) == edgeToColor.end())
        {
            edgeToColor[edge] = currColor;
            std::cout << "Current Color: " << currColor << std::endl;
        }
    }
    if (!confirmed)
    {
        std::unordered_set<std::shared_ptr<Edge>> validMoves = getValidMoves(currentNode.position, playedCards.back());
        if (validMoves.find(edge) != validMoves.end())
        {
            lastMoves.push_back(edge);
            useEdge(edge);
            pencilColorsUsed.push_back(currColor);
            updateScore(*edge);
            return true;
        }
    }
    else
    {
        if (!isNull)
        {
            lastMoves.push_back(edge);
            useEdge(edge);
            pencilColorsUsed.push_back(currColor);
            updateScore(*edge);
        }
        if (numRedCardsPlayed == 5 && actuallyPlaying)
        {
            colorsFinished += 1;
            std::string currColorStr = colors[colorsFinished % (colors.size() + 1)];
            std::cout << "Current Color: " << currColorStr << std::endl;
            int currColorIndex = std::find(colors.begin(), colors.end(), currColorStr) - colors.begin();
            if (currColorIndex < colors.size())
            {
                currColor = pencilColorMap[colors[currColorIndex]];
                // find the start node that matches the next color
                playedCards.clear();
                for (auto &node : nodes)
                {
                    if (node.color == currColor && node.isStart)
                    {
                        currentNode = node;
                        break;
                    }
                }
                gameScore.locationScores[currentNode.location] = 1;
                resetAvailableCards();
                numRedCardsPlayed = 0; // Reset red cards played for the next color.
            }
            else
            {
                currColor = pencilColorMap[colors[0]]; // Reset to the first color.
            }
        }
        return true;
    }
    return false; // Move is not valid.
}

void Graph::useEdge(std::shared_ptr<Edge> edge)
{
    // Update the current node to the destination of the edge.
    if (edge->fromNode.position == currentNode.position)
    {
        currentNode = edge->toNode;
    }
    else if (edge->toNode.position == currentNode.position)
    {
        currentNode = edge->fromNode;
    }

    // For each index in blocksEdges, mark the corresponding edge as blocked.
    for (int i = 0; i < edge->blocksEdges.size(); ++i)
    {
        // Using std::next with edges.begin() since edges is a list.
        auto it = std::next(edges.begin(), edge->blocksEdges[i]);
        if (it != edges.end())
            (*it)->blocked = true;
    }
    edge->blocked = true;
    edge->pencilColor = currColor;
}

void Graph::undoMove()
{
    if (lastMoves.empty())
    {
        return; // No moves to undo.
    }
    auto lastMove = lastMoves.back();
    lastMoves.pop_back();

    // Unblock the edges that were blocked by the last move.
    for (int i = 0; i < lastMove->blocksEdges.size(); ++i)
    {
        auto it = std::next(edges.begin(), lastMove->blocksEdges[i]);
        if (it != edges.end())
            (*it)->blocked = false;
    }
    lastMove->blocked = false;
    lastMove->pencilColor = NONE_PENCIL; // Reset the pencil color.

    // Reset the current node to the previous position.
    updateScore(*lastMove, false); // Update the score to reflect the undone move.
    if (lastMove->fromNode.position == currentNode.position)
    {
        currentNode = lastMove->toNode;
    }
    else if (lastMove->toNode.position == currentNode.position)
    {
        currentNode = lastMove->fromNode;
    }
}

std::tuple<std::shared_ptr<Edge>, int> Graph::findBestMove(Card &card, int depth, int maxDepth)
{
    // Mark the card as used.
    availableCards[card] = false;

    // Get the valid moves from the current position.
    auto validMoves = getValidMoves(currentNode.position, card);
    validMoves.insert(nullptr);

    // Always consider "no move" (pass) as an option.
    int baseScore = calculateScore();
    int bestScore = baseScore;
    std::shared_ptr<Edge> bestMove = nullptr; // nullptr indicates pass

    // Iterate over each valid move.
    for (auto edge : validMoves)
    {
        if (edge != nullptr)
        {
            makeMove(edge, true);
        }
        int newScore = calculateScore();

        // If depth allows, look ahead recursively.
        if (depth < maxDepth && numRedCardsPlayed < 5)
        {
            for (auto &[nextCard, isAvailable] : availableCards)
            {
                if (isAvailable)
                {
                    Card nextCopy = nextCard; // Make a copy (keys in the map are const)
                    drawCard(nextCard);
                    auto [unused, nextMoveScore] = findBestMove(nextCopy, depth + 1, maxDepth);
                    newScore = std::max(newScore, nextMoveScore);
                    removeCard(nextCard);
                    availableCards[nextCard] = true;
                }
            }
        }

        // Update the best move if this move gives a better score.
        if (newScore > bestScore)
        {
            bestScore = newScore;
            bestMove = edge;
        }
        if (edge != nullptr)
        {
            undoMove();
            ensureAllMoves();
        }
    }

    return {bestMove, bestScore};
}

void Graph::drawCard(Card card)
{
    playedCards.push_back(card);
    if (card.color == RED)
    {
        numRedCardsPlayed++;
    }
}

void Graph::removeCard(Card card)
{
    // For simplicity, just pop the last card.
    if (!playedCards.empty())
    {
        playedCards.pop_back();
        if (card.color == RED)
        {
            numRedCardsPlayed--;
            // std::cout << "Red Cards Played: " << numRedCardsPlayed << std::endl;
        }
    }
}

int Graph::calculateScore()
{
    int touristScores[11] = {0, 1, 2, 4, 6, 8, 11, 14, 17, 21, 25}; // this is based on the game
    std::unordered_map<PencilColor, std::unordered_set<Node>> seenNodes;

    int score = 0;
    int most_location = 0;
    int num_locations = 0;
    int numTourists = 0;
    resetScore();
    for (const auto &move : lastMoves)
    {
        PencilColor color = move->pencilColor;
        if (move->crossesRiver)
        {
            gameScore.riverCrossings++;
        }
        if (seenNodes[color].find(move->fromNode) == seenNodes[color].end())
        {
            if (move->fromNode.isTourist)
            {
                // technically this is a bug bc we should not be counting the same tourist twice for the same color
                numTourists++;
            }
            gameScore.pencilColorsUsed[move->fromNode.position].push_back(color);
            gameScore.pencilColorScores[color][move->fromNode.location]++;
            gameScore.locationScores[move->fromNode.location]++;
            seenNodes[color].insert(move->fromNode);
        }
        if (seenNodes[color].find(move->toNode) == seenNodes[color].end())
        {
            if (move->toNode.isTourist)
            {
                numTourists++;
            }
            gameScore.pencilColorsUsed[move->toNode.position].push_back(color);
            gameScore.pencilColorScores[color][move->fromNode.location]++;
            gameScore.locationScores[move->toNode.location]++;
            seenNodes[color].insert(move->toNode);
        }
    }
    // Count the number of unique locations visited per color
    std::vector<int> mostLocations;
    std::vector<int> numLocations;
    for (const auto &location : gameScore.pencilColorScores)
    {
        // this .second seems wrong considering location should be a map
        // if there is a bug it might be here
        most_location = 0;
        num_locations = 0;
        for (const auto &locationScore : location.second)
        {
            if (locationScore.second > 0)
            {
                num_locations++;
            }
            if (locationScore.second > most_location)
            {
                most_location = locationScore.second;
            }
        }
        mostLocations.push_back(most_location);
        numLocations.push_back(num_locations);
    }

    if (numTourists > 10)
    {
        numTourists = 10; // Cap the number of tourists to 10
    }
    for (int i = 0; i < mostLocations.size(); i++)
    {
        if (mostLocations[i] > 0)
        {
            score += mostLocations[i] * numLocations[i];
        }
    }

    // This might also be buggy.
    for (const auto &position : gameScore.pencilColorsUsed)
    {
        switch (position.second.size())
        {
        case 2:
            score += 2;
            break;
        case 3:
            score += 5;
            break;
        case 4:
            score += 9;
            break;
        default:
            break;
        }
    }
    score += gameScore.riverCrossings * 2; // Example scoring for river crossings.
    score += touristScores[numTourists];
    return score;
}

void Graph::updateScore(const Edge &edge, bool increaseScore)
{
    // Determine which node in the edge corresponds to the current node
    const Node *relevantNode = nullptr;
    if (edge.fromNode.position == currentNode.position)
    {
        relevantNode = &edge.fromNode;
    }
    else if (edge.toNode.position == currentNode.position)
    {
        relevantNode = &edge.toNode;
    }
    else
    {
        return; // Edge is not connected to the current node, do nothing
    }

    Position relevantPosition = relevantNode->position;
    Location relevantLocation = relevantNode->location;

    if (increaseScore)
    {
        // Check if the current color is already in the pencilColorsUsed map for this position
        auto &colors = gameScore.pencilColorsUsed[relevantPosition];
        if (std::find(colors.begin(), colors.end(), currColor) == colors.end())
        {
            gameScore.locationScores[relevantLocation]++; // Increment only if color is not already present
        }

        if (edge.crossesRiver)
        {
            gameScore.riverCrossings++;
        }

        colors.push_back(currColor); // Add the current color
    }
    else
    {
        gameScore.locationScores[relevantLocation]--;

        if (edge.crossesRiver)
        {
            gameScore.riverCrossings--;
        }

        // Remove the last used color from pencilColorsUsed
        auto &colors = gameScore.pencilColorsUsed[relevantPosition];
        auto it = std::find(colors.begin(), colors.end(), pencilColorsUsed.back());
        if (it != colors.end())
        {
            colors.erase(it);
        }
    }
}

void Graph::resetAvailableCards()
{
    availableCards = {{{CIRCLE, RED}, true}, {{SQUARE, RED}, true}, {{PENTAGON, RED}, true}, {{TRIANGLE, RED}, true}, {{CIRCLE, BLUE}, true}, {{SQUARE, BLUE}, true}, {{PENTAGON, BLUE}, true}, {{TRIANGLE, BLUE}, true}, {{RANDOM, RED}, true}, {{RANDOM, BLUE}, true}}; //, {{RAILROAD, BLUE}, true}};
}

void Graph::ensureAllMoves()
{
    for (auto edge : lastMoves)
    {
        edge->blocked = true;
        edgeToColor.find(edge) == edgeToColor.end() ? edge->pencilColor = currColor : edge->pencilColor = edgeToColor[edge];
        for (int i = 0; i < edge->blocksEdges.size(); ++i)
        {
            auto it = std::next(edges.begin(), edge->blocksEdges[i]);
            if (it != edges.end())
                (*it)->blocked = true;
        }
    }
}
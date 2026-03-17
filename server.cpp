#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <tuple>
#include <boost/asio.hpp>
#include "json.hpp"
#include "graph.h"
#include <arpa/inet.h> // for htonl and ntohl

using namespace boost::asio;
using json = nlohmann::json;

void removeCard(std::vector<json> &availableCards, const std::string &cardType, const std::string &color)
{
    availableCards.erase(std::remove_if(availableCards.begin(), availableCards.end(),
                                        [&cardType, &color](const json &card)
                                        { return card["type"] == cardType && card["color"] == color; }),
                         availableCards.end());
}

void resetDeck(std::vector<json> &availableCards)
{
    availableCards.clear();
    // Reinitialize the deck with all cards.
    availableCards.push_back({{"type", "CIRCLE"}, {"icon", "○"}, {"color", "red"}});
    availableCards.push_back({{"type", "CIRCLE"}, {"icon", "●"}, {"color", "blue"}});
    availableCards.push_back({{"type", "SQUARE"}, {"icon", "□"}, {"color", "red"}});
    availableCards.push_back({{"type", "SQUARE"}, {"icon", "■"}, {"color", "blue"}});
    availableCards.push_back({{"type", "TRIANGLE"}, {"icon", "△"}, {"color", "red"}});
    availableCards.push_back({{"type", "TRIANGLE"}, {"icon", "▲"}, {"color", "blue"}});
    availableCards.push_back({{"type", "PENTAGON"}, {"icon", "⬠"}, {"color", "red"}});
    availableCards.push_back({{"type", "PENTAGON"}, {"icon", "✪"}, {"color", "blue"}});
    availableCards.push_back({{"type", "RANDOM"}, {"icon", "?"}, {"color", "red"}});
    availableCards.push_back({{"type", "RANDOM"}, {"icon", "?"}, {"color", "blue"}});
    availableCards.push_back({{"type", "RAILROAD"}, {"icon", "R"}, {"color", "black"}}); // Add railroad card
}

class GraphServer
{
private:
    io_context io;
    ip::tcp::acceptor acceptor;

public:
    GraphServer(int port) : acceptor(io, ip::tcp::endpoint(ip::tcp::v4(), port))
    {
        std::cout << "Server running on port " << port << std::endl;
        acceptConnections();
    }

    // Helper: Convert CardType to string.
    std::string cardTypeToString(CardType type)
    {
        switch (type)
        {
        case CIRCLE:
            return "CIRCLE";
        case SQUARE:
            return "SQUARE";
        case PENTAGON:
            return "PENTAGON";
        case TRIANGLE:
            return "TRIANGLE";
        case RANDOM:
            return "RANDOM";
        case RAILROAD:
            return "RAILROAD";
        default:
            return "UNKNOWN";
        }
    }

    // Build the graph JSON from the current graph state.
    json buildGraphJson(Graph &graph)
    {
        json graphJson;
        graphJson["edges"] = json::array();

        std::unordered_map<PencilColor, std::string> pencilColorToString = {
            {RED_PENCIL, "red"},
            {BLUE_PENCIL, "blue"},
            {GREEN_PENCIL, "green"},
            {PURPLE_PENCIL, "purple"},
            {NONE_PENCIL, "black"}};

        for (const auto &edge : graph.getEdges())
        {
            json edgeJson;
            // Build detailed "from" node
            json fromNodeJson;
            fromNodeJson["position"] = {
                {"x", edge->fromNode.position.x},
                {"y", edge->fromNode.position.y}};
            fromNodeJson["cardType"] = cardTypeToString(edge->fromNode.cardType);
            fromNodeJson["isTourist"] = edge->fromNode.isTourist;
            fromNodeJson["color"] = pencilColorToString[edge->fromNode.color];
            // Build detailed "to" node
            json toNodeJson;
            toNodeJson["position"] = {
                {"x", edge->toNode.position.x},
                {"y", edge->toNode.position.y}};
            toNodeJson["cardType"] = cardTypeToString(edge->toNode.cardType);
            toNodeJson["isTourist"] = edge->toNode.isTourist;
            toNodeJson["color"] = pencilColorToString[edge->toNode.color];

            edgeJson["from"] = fromNodeJson;
            edgeJson["to"] = toNodeJson;
            edgeJson["blocked"] = edge->blocked;
            edgeJson["pencilColor"] = pencilColorToString[edge->pencilColor];

            graphJson["edges"].push_back(edgeJson);
        }
        return graphJson;
    }

    // Accept connections and persist communication with each client.
    void acceptConnections()
    {
        while (true)
        {
            ip::tcp::socket socket(io);
            acceptor.accept(socket);
            std::cout << "Client connected!" << std::endl;

            // Load initial graph from file.
            Graph graph("graph.json");

            // Define available cards (the server’s list).
            std::vector<json> availableCards;
            resetDeck(availableCards);

            // Start a persistent loop for communication.
            while (true)
            {
                // Build final JSON to send: includes both graph and available cards.
                json finalJson;
                finalJson["graph"] = buildGraphJson(graph);
                finalJson["cards"] = availableCards;

                std::string serialized = finalJson.dump(-1); // compact JSON
                uint32_t out_size = htonl(serialized.size());
                boost::system::error_code ec;
                boost::asio::write(socket, boost::asio::buffer(&out_size, sizeof(out_size)), ec);
                if (ec)
                {
                    std::cout << "Error sending message size: " << ec.message() << std::endl;
                    break;
                }
                boost::asio::write(socket, boost::asio::buffer(serialized), ec);
                if (ec)
                {
                    std::cout << "Error sending message: " << ec.message() << std::endl;
                    break;
                }
                std::cout << "Sent updated graph and cards (" << serialized.size() << " bytes)." << std::endl;

                if (graph.getColorsFinished() == 4)
                {
                    std::cout << "Game finished!" << std::endl;
                    break; // End the game if all colors are finished.
                }

                // Wait for a message from the client.
                char size_buf[4];
                size_t len = boost::asio::read(socket, boost::asio::buffer(size_buf, 4), ec);
                if (ec)
                {
                    std::cout << "Error reading message size (client may have closed connection): " << ec.message() << std::endl;
                    break;
                }
                if (len < 4)
                {
                    std::cout << "Incomplete message size received, closing connection." << std::endl;
                    break;
                }
                uint32_t in_size = ntohl(*reinterpret_cast<uint32_t *>(size_buf));
                std::vector<char> in_buf(in_size);
                len = boost::asio::read(socket, boost::asio::buffer(in_buf.data(), in_size), ec);
                if (ec)
                {
                    std::cout << "Error reading message: " << ec.message() << std::endl;
                    break;
                }
                std::string in_message(in_buf.begin(), in_buf.end());
                json selJson = json::parse(in_message);

                if (selJson.find("selectedCard") != selJson.end())
                {
                    std::string selectedCard = selJson["selectedCard"];
                    std::string selectedColor = selJson["color"];
                    int numColorsFinished = graph.getColorsFinished();
                    removeCard(availableCards, selectedCard, selectedColor);
                    Card card = {cardTypeMap[selectedCard], cardColorMap[selectedColor]};
                    graph.drawCard(card);
                    auto [bestMove, bestScore] = graph.findBestMove(card, 1, 5);
                    if (bestMove != nullptr)
                    {
                        std::cout << "Best move found: " << bestMove->fromNode.position.x << ", " << bestMove->fromNode.position.y << " to "
                                  << bestMove->toNode.position.x << ", " << bestMove->toNode.position.y << " With score: " << bestScore << std::endl;
                        graph.makeMove(bestMove, true, true);
                    }
                    else
                    {
                        graph.makeMove(bestMove, true, true, true);
                    }
                    if (graph.getColorsFinished() != numColorsFinished)
                    {
                        int score = graph.calculateScore();
                        std::cout << "SCORE: " << score << std::endl
                                  << std::endl;
                        resetDeck(availableCards);
                    }
                }
                else
                {
                    graph.setColors(selJson["colors"].get<std::vector<std::string>>());
                    graph.startGame();
                }
            }

            socket.close();
            std::cout << "Client disconnected." << std::endl;
        }
    }
};

int main()
{
    GraphServer server(8080);
    return 0;
}

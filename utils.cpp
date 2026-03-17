#include "utils.h"

// Mapping functions
std::unordered_map<std::string, CardType> cardTypeMap = {
    {"CIRCLE", CIRCLE},
    {"SQUARE", SQUARE},
    {"PENTAGON", PENTAGON},
    {"TRIANGLE", TRIANGLE},
    {"RANDOM", RANDOM},
    {"RAILROAD", RAILROAD}};

std::unordered_map<std::string, Location> locationMap = {
    {"TOP_LEFT_SMALL", TOP_LEFT_SMALL},
    {"TOP_LEFT_LARGE", TOP_LEFT_LARGE},
    {"TOP_MIDDLE", TOP_MIDDLE},
    {"TOP_RIGHT_SMALL", TOP_RIGHT_SMALL},
    {"TOP_RIGHT_LARGE", TOP_RIGHT_LARGE},
    {"MIDDLE_LEFT", MIDDLE_LEFT},
    {"MIDDLE_MIDDLE", MIDDLE_MIDDLE},
    {"MIDDLE_RIGHT", MIDDLE_RIGHT},
    {"BOTTOM_LEFT_SMALL", BOTTOM_LEFT_SMALL},
    {"BOTTOM_LEFT_LARGE", BOTTOM_LEFT_LARGE},
    {"BOTTOM_MIDDLE", BOTTOM_MIDDLE},
    {"BOTTOM_RIGHT_SMALL", BOTTOM_RIGHT_SMALL},
    {"BOTTOM_RIGHT_LARGE", BOTTOM_RIGHT_LARGE}};

std::unordered_map<std::string, PencilColor> pencilColorMap = {
    {"red", RED_PENCIL},
    {"blue", BLUE_PENCIL},
    {"green", GREEN_PENCIL},
    {"purple", PURPLE_PENCIL}};

std::unordered_map<std::string, CardColor> cardColorMap = {
    {"red", RED},
    {"blue", BLUE}};
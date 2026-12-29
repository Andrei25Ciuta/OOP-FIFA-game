#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "game.h"

// Returns the data file to use: the path given as argument if there is one,
// otherwise the first of teams.txt / ../teams.txt (when run from a build folder) that opens
std::string findDataFile(int argc, char* argv[]) {
    if (argc > 1) {
        return argv[1];   // an explicit path is used as it is (a wrong path gives a clear error)
    }

    std::vector<std::string> candidates = {"teams.txt", "../teams.txt"};

    for (const auto& path : candidates) {
        std::ifstream file(path);
        if (file) {
            return path;
        }
    }
    throw std::runtime_error("teams.txt not found (looked in the current folder and one folder up)");
}

int main(int argc, char* argv[]) {
    try {
        Game game(findDataFile(argc, argv));
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
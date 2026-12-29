//
// Reading and writing the teams data file (teams.txt)
//
// File format (one record per line, fields separated by ';', lines starting with # are ignored):
//   TEAM;<team name>
//   GK;<name>;<shooting>;<passing>;<dribbling>;<defending>;<saving>
//   DEF;<name>;<shooting>;<passing>;<dribbling>;<defending>
//   MID;<name>;<shooting>;<passing>;<dribbling>;<defending>
//   FWD;<name>;<shooting>;<passing>;<dribbling>;<defending>
// Every player line belongs to the closest TEAM line above it.
//

#ifndef FIFA_GAME_DATA_H
#define FIFA_GAME_DATA_H

#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "team.h"

// Teams live on the heap so their addresses stay stable (a Match keeps references to them)
using TeamList = std::vector<std::unique_ptr<Team>>;

// Splits a line on ';'
inline std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, ';')) {
        parts.push_back(part);
    }
    return parts;
}

inline int toInt(const std::string& text) {
    try {
        size_t used = 0;
        int value = std::stoi(text, &used);
        if (used != text.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return value;
    } catch (const std::exception&) {
        throw std::runtime_error("'" + text + "' is not a number");
    }
}

// Builds a player from the fields of one line: code, name, stats...
inline std::unique_ptr<Player> makePlayer(const std::vector<std::string>& f) {
    const std::string& code = f[0];
    const std::string& name = f[1];

    if (code == "GK") {
        if (f.size() != 7) {
            throw std::runtime_error("a goalkeeper needs 5 stats");
        }
        return std::make_unique<Goalkeeper>(name, toInt(f[2]), toInt(f[3]), toInt(f[4]),
                                            toInt(f[5]), toInt(f[6]));
    }

    if (code != "DEF" && code != "MID" && code != "FWD") {
        throw std::runtime_error("unknown position '" + code + "'");
    }
    if (f.size() != 6) {
        throw std::runtime_error("an outfield player needs 4 stats");
    }

    int shooting = toInt(f[2]);
    int passing = toInt(f[3]);
    int dribbling = toInt(f[4]);
    int defending = toInt(f[5]);

    if (code == "DEF") return std::make_unique<Defender>(name, shooting, passing, dribbling, defending);
    if (code == "MID") return std::make_unique<Midfielder>(name, shooting, passing, dribbling, defending);
    return std::make_unique<Forward>(name, shooting, passing, dribbling, defending);
}

// Loads all teams from the file; errors mention the file and the line number
inline TeamList loadTeams(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open file: " + path);
    }

    TeamList teams;
    std::string line;
    int lineNo = 0;

    while (std::getline(in, line)) {
        lineNo++;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();   // files saved on Windows end lines with \r\n
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }

        try {
            std::vector<std::string> f = splitLine(line);

            if (f[0] == "TEAM") {
                if (f.size() != 2 || f[1].empty()) {
                    throw std::runtime_error("TEAM needs a name");
                }
                teams.push_back(std::make_unique<Team>(f[1]));
            } else {
                if (teams.empty()) {
                    throw std::runtime_error("player found before the first TEAM line");
                }
                if (f.size() < 2 || f[1].empty()) {
                    throw std::runtime_error("player needs a name");
                }
                teams.back()->addPlayer(makePlayer(f));
            }
        } catch (const std::exception& e) {
            throw std::runtime_error(path + ", line " + std::to_string(lineNo) + ": " + e.what());
        }
    }

    return teams;
}

// Writes all teams back to the file (used after every transfer)
inline void saveTeams(const std::string& path, const TeamList& teams) {
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("Cannot write file: " + path);
    }

    out << "# Format: TEAM;name  then  POS;name;shooting;passing;dribbling;defending[;saving for GK]\n";

    for (const auto& team : teams) {
        out << "\nTEAM;" << team->name() << "\n";
        for (int i = 0; i < team->size(); i++) {
            const Player& p = team->playerAt(i);
            out << p.positionCode() << ";" << p.name() << ";" << p.shooting() << ";"
                << p.passing() << ";" << p.dribbling() << ";" << p.defending();
            if (const auto* gk = dynamic_cast<const Goalkeeper*>(&p)) {
                out << ";" << gk->saving();
            }
            out << "\n";
        }
    }

    if (!out) {
        throw std::runtime_error("Error while writing file: " + path);
    }
}

#endif //FIFA_GAME_DATA_H
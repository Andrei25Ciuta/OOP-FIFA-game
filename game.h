//
// The main menu: play a match between two teams, view squads, transfer players
//

#ifndef FIFA_GAME_GAME_H
#define FIFA_GAME_GAME_H

#include <iostream>
#include <stdexcept>
#include <string>
#include "data.h"
#include "match.h"

class Game {
private:
    static constexpr int MIN_SQUAD = 9;    // a team cannot sell below this size
    static constexpr int MAX_SQUAD = 14;   // a team cannot buy above this size

    TeamList teams_;
    std::string path_;   // the data file, rewritten after every transfer

    // Reads an integer in [lo, hi], asking again on invalid input
    static int readInt(const std::string& prompt, int lo, int hi) {
        while (true) {
            std::cout << prompt;
            int value = 0;
            if (!(std::cin >> value)) {
                if (std::cin.eof()) {
                    throw std::runtime_error("Input closed");   // avoids an infinite loop
                }
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << "Please type a number.\n";
                continue;
            }
            if (value < lo || value > hi) {
                std::cout << "Choose a number between " << lo << " and " << hi << ".\n";
                continue;
            }
            return value;
        }
    }

    // Lists the teams and asks for one. Returns its index, or -1 if the user cancelled.
    // The team at index 'exclude' cannot be chosen (use -1 for no exclusion).
    int chooseTeam(const std::string& prompt, int exclude = -1) const {
        for (int i = 0; i < static_cast<int>(teams_.size()); i++) {
            std::cout << (i + 1) << ") " << teams_[i]->name()
                      << " (overall " << teams_[i]->averageOverall() << ")"
                      << (i == exclude ? "  [already chosen]" : "") << "\n";
        }

        while (true) {
            int choice = readInt(prompt + " (0 = cancel): ", 0, static_cast<int>(teams_.size()));
            if (choice == 0) {
                return -1;
            }
            if (choice - 1 == exclude) {
                std::cout << "Pick a different team.\n";
                continue;
            }
            return choice - 1;
        }
    }

    // Moves one player between teams, or throws std::invalid_argument if the rules forbid it
    void transferPlayer(Team& from, int index, Team& to) {
        const Player& player = from.playerAt(index);

        if (from.size() <= MIN_SQUAD) {
            throw std::invalid_argument(from.name() + " cannot go below " + std::to_string(MIN_SQUAD) + " players");
        }
        if (player.isGoalkeeper() && from.goalkeeperCount() == 1) {
            throw std::invalid_argument(from.name() + " needs at least one goalkeeper");
        }
        if (to.size() >= MAX_SQUAD) {
            throw std::invalid_argument(to.name() + " cannot have more than " + std::to_string(MAX_SQUAD) + " players");
        }

        to.addPlayer(from.removePlayer(index));   // ownership moves from one team to the other
    }

    void playMatch() {
        int user = chooseTeam("Your team");
        if (user < 0) return;
        int cpu = chooseTeam("Opponent", user);
        if (cpu < 0) return;

        try {
            Match match(*teams_[user], *teams_[cpu]);
            match.play();
        } catch (const std::invalid_argument& e) {
            std::cout << "Cannot start the match: " << e.what() << "\n";
        }
    }

    void viewTeam() const {
        int index = chooseTeam("View team");
        if (index < 0) return;
        teams_[index]->printSquad();
        std::cout << "Average overall: " << teams_[index]->averageOverall() << "\n";
    }

    void transfer() {
        int from = chooseTeam("Sell a player from");
        if (from < 0) return;

        Team& source = *teams_[from];
        source.printSquad();
        int pick = readInt("Player to transfer (0 = cancel): ", 0, source.size());
        if (pick == 0) return;

        int to = chooseTeam("Transfer to", from);
        if (to < 0) return;

        std::string playerName = source.playerAt(pick - 1).name();   // copy: the player is about to move

        try {
            transferPlayer(source, pick - 1, *teams_[to]);
        } catch (const std::invalid_argument& e) {
            std::cout << "Transfer refused: " << e.what() << "\n";
            return;
        }

        std::cout << playerName << " moved from " << source.name() << " to " << teams_[to]->name() << ".\n";

        try {
            saveTeams(path_, teams_);
        } catch (const std::runtime_error& e) {
            std::cout << "Warning: the transfer was done but could not be saved: " << e.what() << "\n";
        }
    }

public:
    explicit Game(const std::string& path) : teams_(loadTeams(path)), path_(path) {
        if (teams_.size() < 2) {
            throw std::runtime_error("The data file needs at least two teams");
        }
        for (const auto& team : teams_) {
            if (team->size() < MIN_SQUAD) {
                throw std::runtime_error(team->name() + " has fewer than " + std::to_string(MIN_SQUAD) + " players");
            }
            if (team->goalkeeperCount() < 1) {
                throw std::runtime_error(team->name() + " has no goalkeeper");
            }
        }
    }

    void run() {
        while (true) {
            std::cout << "\n===== FIFA GAME =====\n"
                      << "1) Play a match\n"
                      << "2) View a team\n"
                      << "3) Transfer a player\n"
                      << "4) Quit\n";

            switch (readInt("> ", 1, 4)) {
                case 1: playMatch(); break;
                case 2: viewTeam();  break;
                case 3: transfer();  break;
                case 4: return;
            }
        }
    }
};

#endif //FIFA_GAME_GAME_H
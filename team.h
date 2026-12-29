//
// Created by andre on 12/28/2026.
//

#ifndef FIFA_GAME_TEAM_H
#define FIFA_GAME_TEAM_H

#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "player.h"

class Team {
private:
    std::string name_;
    std::vector<std::unique_ptr<Player>> players_;   // the team owns its players

public:
    explicit Team(const std::string& name) : name_(name) {}

    const std::string& name() const {
        return name_;
    }

    void addPlayer(std::unique_ptr<Player> player) {
        if (!player) {
            throw std::invalid_argument("Cannot add a null player!");
        }
        players_.push_back(std::move(player));
    }

    // Takes a player out of the team and hands the ownership to the caller (used for transfers)
    std::unique_ptr<Player> removePlayer(int index) {
        if (index < 0 || index >= size()) {
            throw std::out_of_range("Invalid player index!");
        }
        std::unique_ptr<Player> player = std::move(players_[index]);
        players_.erase(players_.begin() + index);
        return player;
    }

    int size() const {
        return static_cast<int>(players_.size());
    }

    // Read-only access to the player at the given index
    const Player& playerAt(int index) const {
        if (index < 0 || index >= size()) {
            throw std::out_of_range("Invalid player index!");
        }
        return *players_[index];
    }

    // Returns the team's goalkeeper, or nullptr if there is none
    const Goalkeeper* goalkeeper() const {
        for (const auto& p : players_) {
            if (const auto* gk = dynamic_cast<const Goalkeeper*>(p.get())) {
                return gk;
            }
        }
        return nullptr;
    }

    int goalkeeperCount() const {
        int count = 0;
        for (const auto& p : players_) {
            if (p->isGoalkeeper()) {
                count++;
            }
        }
        return count;
    }

    int averageOverall() const {
        if (players_.empty()) {
            throw std::logic_error("Cannot compute the average of an empty team!");
        }

        int sum = 0;
        for (const auto& p : players_) {
            sum += p->overall();   // polymorphism: each player uses its own formula
        }
        return sum / static_cast<int>(players_.size());
    }

    // Average defending stat of the outfield players (0 if there are none)
    double averageDefending() const {
        int sum = 0;
        int count = 0;
        for (const auto& p : players_) {
            if (!p->isGoalkeeper()) {
                sum += p->defending();
                count++;
            }
        }
        return count ? static_cast<double>(sum) / count : 0.0;
    }

    void print() const {
        std::cout << name_ << "\n";

        if (players_.empty()) {
            std::cout << "(no players)\n\n";
            return;
        }

        for (const auto& p : players_) {
            std::cout << p->name() << " Overall: " << p->overall() << "\n";
        }

        std::cout << "Average overall: " << averageOverall() << "\n";
        std::cout << "\n";
    }

    // Numbered squad list (numbers start at 1), used by the menus
    void printSquad() const {
        std::cout << "--- " << name_ << " ---\n";
        for (int i = 0; i < size(); i++) {
            const Player& p = *players_[i];
            std::cout << std::right << std::setw(2) << (i + 1) << ") "
                      << std::left << std::setw(4) << p.positionCode()
                      << std::setw(16) << p.name()
                      << "overall " << p.overall() << "\n";
        }
        std::cout << std::right;
    }
};

#endif //FIFA_GAME_TEAM_H
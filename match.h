//
// Created by andre on 12/28/2026.
//

#ifndef FIFA_GAME_MATCH_H
#define FIFA_GAME_MATCH_H

#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "team.h"

enum class Zone { Defense = 1, Midfield, Attack };   // where the ball currently is
enum class Action { Shoot = 1, Pass, Dribble };      // what the ball carrier can do

class Match {
private:
    Team& home_;   // references: the match uses the teams, it does not own them
    Team& away_;
    int homeGoals_ = 0;
    int awayGoals_ = 0;
    int minute_ = 0;

    bool homeHasBall_ = true;
    int carrierIndex_ = 0;   // index of the ball carrier inside the attacking team
    Zone zone_ = Zone::Defense;

    std::mt19937 rng_{std::random_device{}()};   // random number generator
    std::vector<std::string> goalLog_;           // one line per goal, for the final summary

    // True if the team has at least one player who is not a goalkeeper
    static bool hasOutfieldPlayer(const Team& team) {
        for (int i = 0; i < team.size(); i++) {
            if (!team.playerAt(i).isGoalkeeper()) {
                return true;
            }
        }
        return false;
    }

    const Team& attackers() const {
        return homeHasBall_ ? home_ : away_;
    }

    const Team& defenders() const {
        return homeHasBall_ ? away_ : home_;
    }

    // Random number in [0, 1)
    double roll() {
        return std::uniform_real_distribution<double>(0.0, 1.0)(rng_);
    }

    // Random outfield player index, different from 'exclude' (use -1 for no exclusion)
    int pickOutfield(const Team& team, int exclude) {
        std::vector<int> candidates;
        for (int i = 0; i < team.size(); i++) {
            if (i != exclude && !team.playerAt(i).isGoalkeeper()) {
                candidates.push_back(i);
            }
        }
        if (candidates.empty()) {
            return exclude;   // only one outfield player: the ball stays with him
        }
        std::uniform_int_distribution<int> pick(0, static_cast<int>(candidates.size()) - 1);
        return candidates[pick(rng_)];
    }

    // Gives the ball to a team, resets the zone and picks a random outfield carrier
    void giveBall(bool toHome) {
        homeHasBall_ = toHome;
        zone_ = Zone::Defense;
        carrierIndex_ = pickOutfield(attackers(), -1);
    }

    // Moves the ball one zone closer to the opponent's goal
    void advanceZone() {
        if (zone_ == Zone::Defense) {
            zone_ = Zone::Midfield;
        } else if (zone_ == Zone::Midfield) {
            zone_ = Zone::Attack;
        }
    }

    static const char* zoneName(Zone zone) {
        switch (zone) {
            case Zone::Defense:  return "own half";
            case Zone::Midfield: return "midfield";
            case Zone::Attack:   return "attacking third";
        }
        return "";
    }

    // The ball carrier shoots: goal, saved by the keeper, or off target.
    // Afterwards the other team gets the ball.
    void shoot() {
        const Player& shooter = carrier();
        const Goalkeeper* gk = defenders().goalkeeper();

        // Base chance depends on how close to goal the shot is taken
        double base = 0.0;
        switch (zone_) {
            case Zone::Defense:  base = 0.03; break;
            case Zone::Midfield: base = 0.12; break;
            case Zone::Attack:   base = 0.35; break;
        }

        // A better shooter raises the chance, a better keeper lowers it
        int saving = gk ? gk->saving() : 30;   // default if the team has no goalkeeper
        double chance = base * (shooter.shooting() / 70.0) * (100.0 / (saving + 20));
        chance = std::clamp(chance, 0.01, 0.8);

        double r = roll();
        std::cout << "  " << shooter.name() << " shoots!\n";

        if (r < chance) {
            if (homeHasBall_) {
                homeGoals_++;
            } else {
                awayGoals_++;
            }
            std::cout << "  *** GOAL! " << shooter.name() << " scores for "
                      << attackers().name() << "! ***\n";
            goalLog_.push_back(std::to_string(minute_) + "' " + shooter.name()
                               + " (" + attackers().name() + ")");
        } else if (r < chance + (1.0 - chance) * 0.5) {
            // Half of the misses are saves
            std::cout << "  " << (gk ? gk->name() : std::string("The defence")) << " stops it!\n";
        } else {
            std::cout << "  Off target...\n";
        }

        // Must come last: it changes the ball carrier and the zone
        giveBall(!homeHasBall_);
    }

    // The ball carrier passes to a teammate: success moves the ball on, failure loses it
    void pass() {
        const Player& passer = carrier();
        int target = pickOutfield(attackers(), carrierIndex_);

        // A better passer and weaker opponents make the pass easier
        double chance = 0.6 + (passer.passing() - defenders().averageDefending()) / 200.0;
        chance = std::clamp(chance, 0.15, 0.9);

        if (roll() < chance) {
            carrierIndex_ = target;
            std::cout << "  " << passer.name() << " passes to " << carrier().name() << ".\n";
            if (roll() < 0.6) {
                advanceZone();   // sometimes the pass breaks the lines
            }
        } else {
            std::cout << "  " << passer.name() << "'s pass is intercepted!\n";
            giveBall(!homeHasBall_);
        }
    }

    // The ball carrier tries to beat his marker
    void dribble() {
        const Player& dribbler = carrier();

        double chance = 0.45 + (dribbler.dribbling() - defenders().averageDefending()) / 200.0;
        chance = std::clamp(chance, 0.10, 0.80);

        if (roll() < chance) {
            std::cout << "  " << dribbler.name() << " beats his marker!\n";
            advanceZone();
        } else {
            std::cout << "  " << dribbler.name() << " loses the ball!\n";
            giveBall(!homeHasBall_);
        }
    }

    // Asks the user what the ball carrier should do (the user plays the home team)
    Action askUser() {
        std::cout << "  1) Shoot   2) Pass   3) Dribble\n  > ";
        int choice = 0;
        while (!(std::cin >> choice) || choice < 1 || choice > 3) {
            if (std::cin.eof()) {
                return Action::Pass;   // input ended: avoid an infinite loop
            }
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            std::cout << "  Choose 1, 2 or 3 > ";
        }
        return static_cast<Action>(choice);
    }

    // Simple AI for the away team: the closer to goal, the more likely it shoots
    Action chooseCpu() {
        double r = roll();
        if (zone_ == Zone::Attack) {
            return r < 0.7 ? Action::Shoot : Action::Pass;
        }
        if (zone_ == Zone::Midfield) {
            return r < 0.2 ? Action::Shoot : (r < 0.65 ? Action::Pass : Action::Dribble);
        }
        return r < 0.6 ? Action::Pass : Action::Dribble;
    }

    void resolve(Action action) {
        switch (action) {
            case Action::Shoot:   shoot();   break;
            case Action::Pass:    pass();    break;
            case Action::Dribble: dribble(); break;
        }
    }

    void printSummary() const {
        std::cout << "\n===== FULL TIME =====\n";
        printScore();
        for (const auto& goal : goalLog_) {
            std::cout << "  " << goal << "\n";
        }
    }

public:
    Match(Team& home, Team& away) : home_(home), away_(away) {
        // Comparing addresses: are both references the same object?
        if (&home_ == &away_) {
            throw std::invalid_argument("A team cannot play against itself!");
        }
        // giveBall needs an outfield player to pick
        if (!hasOutfieldPlayer(home_) || !hasOutfieldPlayer(away_)) {
            throw std::invalid_argument("Both teams need at least one outfield player!");
        }
        giveBall(true);   // the home team kicks off
    }

    int homeGoals() const { return homeGoals_; }
    int awayGoals() const { return awayGoals_; }
    int minute() const { return minute_; }

    // The player who currently has the ball
    const Player& carrier() const {
        return attackers().playerAt(carrierIndex_);
    }

    void printScore() const {
        std::cout << home_.name() << " " << homeGoals_ << " - " << awayGoals_
                  << " " << away_.name() << " (" << minute_ << "')\n";
    }

    // Prints the minute, the score, who has the ball and where
    void printStatus() const {
        std::cout << "\n[" << minute_ << "'] "
                  << home_.name() << " " << homeGoals_ << " - " << awayGoals_
                  << " " << away_.name() << "\n";
        std::cout << attackers().name() << " have the ball: " << carrier().name()
                  << " (" << zoneName(zone_) << ")\n";
    }

    // Plays the whole match: the user controls the home team, the CPU the away team
    void play() {
        bool halfTimeShown = false;

        while (minute_ < 90) {
            if (!halfTimeShown && minute_ >= 45) {
                std::cout << "\n----- HALF TIME: " << homeGoals_ << " - " << awayGoals_ << " -----\n";
                halfTimeShown = true;
            }

            printStatus();
            Action action = homeHasBall_ ? askUser() : chooseCpu();
            resolve(action);

            minute_ += 2 + static_cast<int>(rng_() % 4);   // every action takes 2-5 minutes
        }

        minute_ = 90;
        printSummary();
    }
};

#endif //FIFA_GAME_MATCH_H
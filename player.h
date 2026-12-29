//
// Created by andre on 12/21/2026.
//

#ifndef FIFA_GAME_PLAYER_H
#define FIFA_GAME_PLAYER_H

#include <stdexcept>
#include <string>

static constexpr int MIN_STAT = 1;
static constexpr int MAX_STAT = 99;

class Player {
private:
    std::string name_;
    int shooting_;
    int passing_;
    int dribbling_;
    int defending_;

protected:
    // Throws if a stat is outside [MIN_STAT, MAX_STAT]
    void checkStat(int value, const std::string& what) const {
        if (value < MIN_STAT || value > MAX_STAT) {
            throw std::invalid_argument("Invalid " + what + " stat!");
        }
    }

public:
    Player(const std::string& name, int shooting, int passing, int dribbling, int defending):
        name_(name), shooting_(shooting), passing_(passing), dribbling_(dribbling), defending_(defending) {

        checkStat(shooting_, "shooting");
        checkStat(passing_, "passing");
        checkStat(dribbling_, "dribbling");
        checkStat(defending_, "defending");
    }

    const std::string& name() const { return name_; }
    int shooting() const { return shooting_; }
    int passing() const { return passing_; }
    int dribbling() const { return dribbling_; }
    int defending() const { return defending_; }

    virtual ~Player() = default;

    // Every position rates its players with its own formula
    virtual int overall() const = 0;

    // Short position code used in the data file and in the menus (FWD, MID, DEF, GK)
    virtual std::string positionCode() const = 0;

    // Goalkeepers override this; used to keep them out of the attack
    virtual bool isGoalkeeper() const { return false; }
};

class Forward : public Player {
public:
    using Player::Player;

    // Weights: shooting 3, dribbling 2, passing 1 (sum 6)
    int overall() const override {
        return (shooting() * 3 + dribbling() * 2 + passing()) / 6;
    }

    std::string positionCode() const override { return "FWD"; }
};

class Midfielder : public Player {
public:
    using Player::Player;

    // Weights: passing 3, dribbling 2, defending 1 (sum 6)
    int overall() const override {
        return (passing() * 3 + dribbling() * 2 + defending()) / 6;
    }

    std::string positionCode() const override { return "MID"; }
};

class Defender : public Player {
public:
    using Player::Player;

    // Weights: defending 3, passing 2, dribbling 1 (sum 6)
    int overall() const override {
        return (defending() * 3 + passing() * 2 + dribbling()) / 6;
    }

    std::string positionCode() const override { return "DEF"; }
};

class Goalkeeper : public Player {
private:
    int saving_;

public:
    Goalkeeper(const std::string& name, int shooting, int passing, int dribbling, int defending, int saving):
        Player(name, shooting, passing, dribbling, defending), saving_(saving) {
        checkStat(saving_, "saving");
    }

    int saving() const { return saving_; }

    // Weights: saving 4, passing 1, defending 1 (sum 6)
    int overall() const override {
        return (saving() * 4 + passing() + defending()) / 6;
    }

    std::string positionCode() const override { return "GK"; }
    bool isGoalkeeper() const override { return true; }
};

#endif //FIFA_GAME_PLAYER_H
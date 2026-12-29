\# FIFA Game



A turn-based football game for the terminal, written in C++17 with an object-oriented design.



You pick a team from the 2001-2002 season (Real Madrid, Manchester United, Arsenal,

FC Barcelona, Juventus, Bayer Leverkusen, Bayern Munich, Liverpool) and play a 90-minute match

against another one. When your team has the ball, you decide what the player does:

\*\*shoot\*\*, \*\*pass\*\* or \*\*dribble\*\*. The result depends on the players' stats, the zone of the

pitch and the opposing goalkeeper, so a shot can be a goal, a save or off target.

The other team is controlled by the computer.



\## Transfer market

\- Sell a player to the market, sign a free player, or move a player directly to another team.

\- Every team has fixed squad slots, one per position. A player can only take a vacant slot

&#x20; of his own position.

\- If a player leaves and later comes back, he returns to exactly the same slot.

\- A team with vacant slots cannot play a match.

\- Transfers are not saved: the data file is never modified.



\## Data

Teams, players and the market are loaded from `teams.txt`, a plain text file you can edit

(add teams, change stats, add free agents).



\## OOP concepts used

\- Inheritance and polymorphism: `Player` (abstract) with `Forward`, `Midfielder`,

&#x20; `Defender` and `Goalkeeper`, each with its own `overall()` formula

\- Encapsulation and validation in constructors (stats must be between 1 and 99)

\- Composition and ownership with `std::unique\_ptr` (`Team`, `Market`)

\- Exceptions for invalid data and invalid transfers



\## Build and run

```

g++ -std=c++17 -o game main.cpp

./game

```



\## Project structure

| File | Purpose |

|---|---|

| `player.h` | Player classes |

| `team.h` | Team with position slots |

| `market.h` | Transfer market |

| `match.h` | Match simulation |

| `data.h` | Loading `teams.txt` |

| `game.h` | Menus |

| `main.cpp` | Entry point |


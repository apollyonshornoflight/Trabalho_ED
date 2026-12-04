# Championship Simulator in C - Data structure practical assignment

Developed by **Nickolas Barreiros da Silva** and **Alexandre Miguel Brunelli Costa**, this project implements a championship simulation system in C.

The program reads two CSV files, times.csv and partidas.csv, containing information about the participating teams and their respective matches.

After processing the input data, the program generates a championship report in CSV format (campeonatos.csv), displaying the scores of each team.

## Authors

| Nickolas Barreiros da Silva | 20252bsi0313 |
| Alexandre Miguel Brunelli Costa | 20252bsi0135 |

## Used Technologies
- C
- Git
- Makefile

## System Structure

```text
.
├── cenarios/                          # Folder containing different match scenarios
├── .gitignore                         # Specifies files to be ignored by Git
├── Makefile                           # Automates compilation and execution
├── league.c / league.h                # ADT for updating team data based on match results
├── main.c                             # Entry point: reads files and calls ADT functions
├── match.c / match.h                  # ADT for match structure creation and data access
├── matchlist.c / matchlist.h          # ADT for match lists and nodes, including insertion and data access
├── partidas.csv                       # Contains data about championship matches
├── team.c / team.h                    # ADT for team structure creation and data access
├── teamlist.c / teamlist.h            # ADT for team lists and nodes, including insertion and data access
└── times.csv                          # Initial data of participating teams
```
## How to Build and Run

```bash
make          # compiles everything and generates the "campeonato" executable
make run      # compiles and runs the program
make clean    # removes object files, dependency files and the executable
```

The program must be run in the same folder as `times.csv` and `partidas.csv`, since it opens both files by relative path. The standings are written to `classificacao.csv` in that same folder (the file is created or overwritten on each run, and is ignored by Git).

## Input and Output Format

**times.csv** — one team per line, with a header line that is skipped:

```text
ID,Nome
0,JAVAlis
1,ESCorpiões
```

**partidas.csv** — one match per line, with a header line that is skipped:

```text
ID,Time1,Time2,GolsTime1,GolsTime2
0,0,9,2,2
1,1,8,0,5
```

**classificacao.csv** (generated) — the final standings, one team per line, already in ranking order:

```text
Pos,ID,Time,V,E,D,GM,GS,S,PG
```

| Column | Meaning |
|--------|---------|
| Pos | Position in the standings |
| ID | Team ID |
| Time | Team name |
| V / E / D | Wins / Draws / Losses |
| GM / GS | Goals scored / Goals conceded |
| S | Goal difference (GM - GS) |
| PG | Points (3 per win + 1 per draw) |

Besides the table, the program prints a championship summary: number of matches played, champion (or leader, if the championship is not over), best attack, best defense and biggest win.

## Main ADT's

All ADTs are **opaque types**: the header (`.h`) only exposes the `typedef` and the function prototypes, while the `struct` definition stays hidden in the `.c` file. This way, the rest of the program can only access the data through the functions of each ADT.

### Team (`team.c / team.h`)
Represents a team and its statistics: ID, name, wins, draws, losses, goals scored and goals conceded.

- `team_create` allocates the team, makes its own copy of the name and sets the 5 statistics to zero.
- `team_result(t, scored, conceded)` updates a team after a match: it decides if it was a win, draw or loss and adds the goals.
- `team_goal_diff` and `team_points` are derived values, calculated when requested instead of being stored.
- `team_compare_rank(ta, tb)` returns 1 if `ta` ranks before `tb` and 0 otherwise, using the tiebreak criteria in this order: points, number of wins, goal difference, goals scored and, finally, the lowest ID.
- `team_free` frees the name and the team itself.

### TeamList (`teamlist.c / teamlist.h`)
A **doubly linked list** of teams, which keeps pointers to `head`, `tail` and the `size`.

- `tl_append` inserts at the end (used when loading `times.csv`, keeping the file order).
- `tl_insert_ordered` inserts a team in the right position according to `team_compare_rank`, so the list always reflects the standings.
- `tl_find_by_id` searches a team by its ID.
- `tl_first`, `tl_next` and `tl_node_team` allow other modules to walk through the list without knowing how the nodes are built.
- `tl_free` frees the list **and** the teams inside it, while `tl_free_without_teams` frees only the list and its nodes.

### Match (`match.c / match.h`)
Represents a match: match ID, IDs of the two teams and the goals of each one. It has a creation function (`Match_Create`), getters (`match_id`, `id_t1`, `id_t2`, `goals_t1`, `goals_t2`) and `match_free`. The getters are NULL-safe and return -1 when receiving a NULL pointer.

### MatchList (`matchlist.c / matchlist.h`)
A **singly linked list** of matches. It has functions to create, check if it is empty, insert (`ml_insert`), find a match by ID (`ml_find_match`), traverse (`ml_first`, `ml_next`, `ml_node_match`) and free (`ml_free`, which also frees every match inside it).

### League (`league.c / league.h`)
Module that connects the lists, without owning any data structure of its own:

- `league_update_data(ml, tl)` walks through all matches and updates the statistics of the two teams involved in each one.
- `league_ordered_list(tl)` builds and returns a new `TeamList` already sorted by the standings criteria, and frees the original list.


## Main implementation decisions

- **Opaque types and encapsulation:** `main.c` never touches the fields of a `struct`. Everything goes through the ADT functions, so the internal representation of each type can be changed without affecting the rest of the code.
- **Statistics are updated, not stored twice:** points and goal difference are computed from the wins, draws and goals, so there is no risk of having inconsistent values.
- **Sorting by ordered insertion:** instead of sorting an array, each team is inserted in the correct position of a new doubly linked list (`tl_insert_ordered`). This is an insertion sort with O(n²) cost, which is more than enough for a championship with 10 teams. The doubly linked list makes it simple to insert a node in the middle of the list.
- **Deterministic ranking:** the last tiebreak criterion is the team ID, so two teams are never considered equal and the standings are always the same for the same input.
- **Memory ownership:** after `league_ordered_list`, the new list is the only owner of the teams. The original list only has its nodes freed (`tl_free_without_teams`), which avoids freeing the same team twice. At the end of the program, only `ordered_list` and `match_list` are freed.
- **Champion or leader:** the first team of the standings is shown as "Campeão" only when all 45 matches (10 teams, round robin, single leg: 10 * 9 / 2) were played. Otherwise it is shown as "Líder". If no match was played, the program only prints a warning.
- **Invalid data is skipped, not fatal:** a match that references a team ID that does not exist is ignored in the statistics and reported on `stderr`, with the match number where the problem happened.
- **Robust CSV reading:** the header line is discarded, blank lines are skipped and the name field accepts accents and spaces. The format also accepts files with Windows line endings (`\r\n`), and names are limited to 49 characters.
- **Alignment with accents (UTF-8):** `printf` aligns columns by counting bytes, but a character like "õ" uses 2 bytes. Because of that, `main.c` has a helper (`utf8_len`) that counts real characters and adjusts the column width, so the table stays aligned.
- **Error handling and cleanup:** every allocation and file opening is checked. When something fails, the program reports the error and frees everything that was already allocated before returning an error code.
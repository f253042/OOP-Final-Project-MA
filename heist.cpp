#include "heist.h"
#include <cctype>
#include <limits>
#include <sstream>

// Split a pipe-delimited data row and trim surrounding whitespace.
// This helper keeps the text-file parsing consistent across required data files.
static int splitPipeRow(const string& line, string fields[], int maxFields)
{
    int field = 0;
    for (size_t i = 0; i < line.size() && field < maxFields; ++i)
    {
        if (line[i] == '|') ++field;
        else fields[field] += line[i];
    }
    for (int i = 0; i < maxFields; ++i)
    {
        size_t first = fields[i].find_first_not_of(" \t\r\n");
        size_t last = fields[i].find_last_not_of(" \t\r\n");
        if (first == string::npos) fields[i].clear();
        else fields[i] = fields[i].substr(first, last - first + 1);
    }
    return field;
}

//  Structures and exceptions 
Tile::Tile(char letter, bool state) : tileLetter(letter), filled(state) {}
bool Tile::operator==(const Tile& other) const { return tileLetter == other.tileLetter; }
bool Tile::operator!=(const Tile& other) const { return !(*this == other); }
bool Tile::operator<(const Tile& other) const { return tileLetter < other.tileLetter; }
Clue::Clue(char letter, int position, WordRow row) : clueLetter(letter), cluePosition(position), clueRow(row) {}
Location::Location() : locName(""), letterClueLoc(' '), boardPosLoc(0), locRow(Word1), locSearchFlag(false) {}

GameException::GameException(const string& msg) : message(" " + msg) {}
string GameException::what() const { return message; }

//  Character hierarchy
Character::Character(const string& name, const string& role, const string& nation, bool culprit)
    : characterName(name), characterRole(role), nationality(nation), isCulprit(culprit),
      clueRowChar(Word2), letterClueChar(' '), boardPosChar(0) {}
Character::~Character() {}
string Character::getName() const { return characterName; }
string Character::getRole() const { return characterRole; }
string Character::getNationality() const { return nationality; }
bool Character::getIsCulprit() const { return isCulprit; }
void Character::setCulprit(bool value) { isCulprit = value; }
void Character::setCharacterClue(WordRow row, char letter, int position)
{
    clueRowChar = row;
    letterClueChar = letter;
    boardPosChar = position;
}
WordRow Character::getCharacterClueRow() const { return clueRowChar; }
char Character::getCharacterClueLetter() const { return letterClueChar; }
int Character::getCharacterCluePosition() const { return boardPosChar; }

ostream& operator<<(ostream& out, const Character& person)
{
    out << person.characterName << " | " << person.characterRole << " | " << person.nationality;
    return out;
}
istream& operator>>(istream& in, Character& person)
{
    getline(in, person.characterName, '|');
    getline(in, person.characterRole, '|');
    getline(in, person.nationality);
    return in;
}

Victim::Victim(const string& name, const string& nation) : Character(name, "Business Owner (Victim)", nation, false) {}
void Victim::display() const { cout << characterName << " - " << characterRole << " - " << nationality << " (not a suspect)\n"; }

Suspect::Suspect(const string& name, const string& role, const string& nation)
    : Character(name, role, nation, false) {}
Suspect::~Suspect() {}

Detective::Detective(const string& name, int credit)
    : Character(name, "Detective", "Unknown", false), credibility(credit), turns(0) {}
void Detective::display() const { cout << "Detective: " << characterName << " | Credibility: " << credibility << " | Turns: " << turns << "\n"; }
int Detective::getCredibility() const { return credibility; }
int Detective::getTurns() const { return turns; }
void Detective::setTurns(int value) { turns = value; }
void Detective::reduceCredibility(int amount) { credibility -= amount; if (credibility < 0) credibility = 0; }
void Detective::addLocationLetter(char letter) { collectedLocationLetters += letter; }
void Detective::addCharacterLetter(char letter) { collectedCharacterLetters += letter; }

BusinessRelations::BusinessRelations(const string& name, const string& role, const string& nation)
    : Character(name, role, nation, false), Suspect(name, role, nation) {}
void BusinessRelations::display() const { cout << characterName << " - " << characterRole << " (" << nationality << ")\n"; }

HouseHelp::HouseHelp(const string& name, const string& role, const string& nation)
    : Character(name, role, nation, false), Suspect(name, role, nation) {}
void HouseHelp::display() const { cout << characterName << " - " << characterRole << " (" << nationality << ")\n"; }

CloseRelations::CloseRelations(const string& name, const string& role, const string& nation)
    : Character(name, role, nation, false), Suspect(name, role, nation) {}
void CloseRelations::display() const { cout << characterName << " - " << characterRole << " (" << nationality << ")\n"; }

Partner::Partner(const string& name, const string& nation)
    : Character(name, "Partner", nation, false),
      Suspect(name, "Partner", nation), BusinessRelations(name, "Partner", nation) {}
void Partner::display() const { cout << characterName << " - Business Partner (" << nationality << ")\n"; }

PA::PA(const string& name, const string& nation)
    : Character(name, "PA", nation, false),
      Suspect(name, "PA", nation),
      BusinessRelations(name, "PA", nation),
      CloseRelations(name, "PA", nation) {}
void PA::display() const { cout << characterName << " - PA (" << nationality << ", business + close relations)\n"; }

Cook::Cook(const string& name, const string& nation)
    : Character(name, "Cook", nation, false), Suspect(name, "Cook", nation), HouseHelp(name, "Cook", nation) {}
void Cook::display() const { cout << characterName << " - Cook (" << nationality << ")\n"; }
Guard::Guard(const string& name, const string& nation)
    : Character(name, "Guard", nation, false), Suspect(name, "Guard", nation), HouseHelp(name, "Guard", nation) {}
void Guard::display() const { cout << characterName << " - Guard (" << nationality << ")\n"; }
Servant::Servant(const string& name, const string& nation)
    : Character(name, "Servant", nation, false), Suspect(name, "Servant", nation), HouseHelp(name, "Servant", nation) {}
void Servant::display() const { cout << characterName << " - Servant (" << nationality << ")\n"; }
Child::Child(const string& name, const string& nation)
    : Character(name, "Child", nation, false), Suspect(name, "Child", nation), CloseRelations(name, "Child", nation) {}
void Child::display() const { cout << characterName << " - Owner's Child (" << nationality << ")\n"; }

//  Tile and location stream operators 
ostream& operator<<(ostream& out, const Tile& tile)
{
    if (tile.filled) out << tile.tileLetter;
    else out << '_';
    return out;
}
istream& operator>>(istream& in, Tile& tile)
{
    char c;
    in >> c;
    if (in) { tile.tileLetter = c; tile.filled = true; }
    return in;
}
ostream& operator<<(ostream& out, const Location& location)
{
    out << location.locName << " | Letter: " << location.letterClueLoc
        << " | Position: " << location.boardPosLoc;
    return out;
}
istream& operator>>(istream& in, Location& location)
{
    in >> location.locName >> location.letterClueLoc >> location.boardPosLoc;
    return in;
}

//  TileRack 
TileRack::TileRack(int maxSize) : maximum(maxSize) {}

TileRack::TileRack(const TileRack& other)
    : tiles(other.tiles), positions(other.positions), maximum(other.maximum) {}

TileRack& TileRack::operator=(const TileRack& other)
{
    if (this != &other)
    {
        tiles = other.tiles;
        positions = other.positions;
        maximum = other.maximum;
    }
    return *this;
}

TileRack::~TileRack() {}

void TileRack::addTile(char letter, int position)
{
    if (tiles.size() >= maximum) throw GameException("Tile rack is full.");
    tiles.add(Tile(letter, true));
    positions.add(position);
}

void TileRack::display() const
{
    cout << "\nCollected tiles: ";
    for (int i = 0; i < tiles.size(); ++i)
        cout << tiles.at(i).tileLetter << "(position " << positions.at(i) << ") ";
    if (tiles.size() == 0) cout << "Empty";
    cout << "\n";
}

int TileRack::size() const { return tiles.size(); }

void TileRack::removeTile(int position)
{
    for (int i = 0; i < positions.size(); ++i)
    {
        if (positions.at(i) == position)
        {
            tiles.removeAt(i);
            positions.removeAt(i);
            return;
        }
    }
    throw GameException("No tile is stored at that position.");
}

bool TileRack::isFull() const { return tiles.size() >= maximum; }
bool TileRack::isEmpty() const { return tiles.size() == 0; }

TileRack TileRack::operator+(const TileRack& other) const
{
    TileRack merged(tiles.size() + other.tiles.size() + 1);
    for (int i = 0; i < tiles.size(); ++i) merged.addTile(tiles.at(i).tileLetter, positions.at(i));
    // The space is represented as a clue separator in the merged rack.
    merged.addTile(' ', 0);
    for (int i = 0; i < other.tiles.size(); ++i) merged.addTile(other.tiles.at(i).tileLetter, other.positions.at(i));
    return merged;
}

ostream& operator<<(ostream& out, const TileRack& rack)
{
    for (int i = 0; i < rack.tiles.size(); ++i) out << rack.tiles.at(i).tileLetter << ' ';
    return out;
}

//  Cottage 
Cottage::Cottage(const Cottage& other) : locations(other.locations) {}

Cottage& Cottage::operator=(const Cottage& other)
{
    if (this != &other) locations = other.locations;
    return *this;
}

Cottage::~Cottage() {}

Cottage::Cottage()
{
    // Read the required location records from the pipe-delimited locations.txt file.
    // The locations are aggregated as separately stored Location objects in DynamicArray.
    ifstream file("locations.txt");
    if (!file) throw GameException("locations.txt is missing or cannot be opened.");
    string line; getline(file, line); // header
    while (getline(file, line))
    {
        string fields[10] = {}; splitPipeRow(line, fields, 10);
        if (fields[0].empty()) continue;
        Location loc;
        loc.locName = fields[0];
        loc.boardPosLoc = atoi(fields[1].c_str());
        locations.add(loc);
    }
    if (locations.size() != 7) throw GameException("locations.txt must contain seven location records.");
}

Clue Cottage::searchLocation(int index, bool& firstVisit)
{
    if (index < 0 || index >= locations.size()) throw GameException("Invalid location selection.");
    Location& loc = locations.at(index);
    firstVisit = !loc.locSearchFlag;
    loc.locSearchFlag = true;
    return Clue(loc.letterClueLoc, loc.boardPosLoc, loc.locRow);
}

void Cottage::setLocationClue(int index, char letter, int position)
{
    if (index < 0 || index >= locations.size()) throw GameException("Invalid location clue index.");
    Location& location = locations.at(index);
    location.letterClueLoc = letter;
    location.boardPosLoc = position;
    location.locRow = Word1;
}

void Cottage::displayLocations() const
{
    cout << "\n------ COTTAGE LOCATIONS ------\n";
    for (int i = 0; i < locations.size(); ++i)
        cout << "[" << i + 1 << "] " << locations.at(i).locName
             << (locations.at(i).locSearchFlag ? "  (Searched)" : "  (Not searched)") << "\n";
}
int Cottage::getLocationCount() const { return locations.size(); }

//  Scrabble 
Scrabble::Scrabble(const Scrabble& other)
    : rows{other.rows[0], other.rows[1]}, targetWords{other.targetWords[0], other.targetWords[1]} {}

Scrabble& Scrabble::operator=(const Scrabble& other)
{
    if (this != &other)
    {
        rows[0] = other.rows[0];
        rows[1] = other.rows[1];
        targetWords[0] = other.targetWords[0];
        targetWords[1] = other.targetWords[1];
    }
    return *this;
}

Scrabble::~Scrabble() {}

Scrabble::Scrabble()
{
    for (int i = 0; i < 7; ++i) rows[0].add(Tile());
    for (int i = 0; i < 8; ++i) rows[1].add(Tile());
    targetWords[0] = "";
    targetWords[1] = "";
}

void Scrabble::loadTargets(const string& word1, const string& word2)
{
    targetWords[0] = word1;
    targetWords[1] = word2;
}

void Scrabble::placeClue(const Clue& clue)
{
    int row = (clue.clueRow == Word1) ? 0 : 1;
    if (clue.cluePosition < 1 || clue.cluePosition > rows[row].size())
        throw GameException("Invalid board position.");
    Tile& slot = rows[row].at(clue.cluePosition - 1);
    if (slot.filled) throw GameException("That board position is already filled.");
    slot.tileLetter = clue.clueLetter;
    slot.filled = true;
}

void Scrabble::displayBoard() const
{
    cout << "\n========== SCRABBLE BOARD ==========\n";
    cout << "Word 1 (Locations): ";
    for (int i = 0; i < rows[0].size(); ++i) cout << "[" << rows[0].at(i) << "]";
    cout << "\nWord 2 (Characters): ";
    for (int i = 0; i < rows[1].size(); ++i) cout << "[" << rows[1].at(i) << "]";
    cout << "\n====================================\n";
}

bool Scrabble::isComplete(WordRow row) const
{
    int r = (row == Word1) ? 0 : 1;
    for (int i = 0; i < rows[r].size(); ++i) if (!rows[r].at(i).filled) return false;
    return true;
}

string Scrabble::getFormedWord(WordRow row) const
{
    int r = (row == Word1) ? 0 : 1;
    string word = "";
    for (int i = 0; i < rows[r].size(); ++i)
        if (rows[r].at(i).filled) word += rows[r].at(i).tileLetter;
        else word += '_';
    return word;
}

bool Scrabble::checkWord(WordRow row, const string& answer) const
{
    int r = (row == Word1) ? 0 : 1;
    if (!isComplete(row)) throw GameException("The selected word row is not complete.");
    if (answer.length() != targetWords[r].length()) return false;
    for (unsigned int i = 0; i < answer.length(); ++i)
        if (toupper(answer[i]) != toupper(targetWords[r][i])) return false;
    return true;
}

ostream& operator<<(ostream& out, const Scrabble& board)
{
    out << "Word 1: " << board.getFormedWord(Word1) << "\n";
    out << "Word 2: " << board.getFormedWord(Word2);
    return out;
}
istream& operator>>(istream& in, Scrabble& board)
{
    string firstRow, secondRow;
    if (in >> firstRow >> secondRow)
    {
        if (firstRow.length() != 7 || secondRow.length() != 8)
        {
            in.setstate(ios::failbit);
            return in;
        }
        board.rows[0].clear();
        board.rows[1].clear();
        for (int i = 0; i < 7; ++i) board.rows[0].add(Tile(firstRow[i], firstRow[i] != '_'));
        for (int i = 0; i < 8; ++i) board.rows[1].add(Tile(secondRow[i], secondRow[i] != '_'));
    }
    return in;
}

//  Leader / Score Board 
void LeaderScoreBoard::addScore(const string& detective, const string& result, int credibility,
                                int turnsLeft, const string& culprit)
{
    ofstream file("leader/scoreBoard.txt", ios::app);
    if (!file) throw GameException("Cannot open leader/scoreBoard.txt for writing.");
    time_t now = time(NULL);
    tm localTime;
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif
    char date[20];
    strftime(date, sizeof(date), "%d-%m-%y", &localTime);
    file << detective << " | " << result << " | " << credibility << " | "
         << turnsLeft << " | " << culprit << " | " << date << "\n";
}

void LeaderScoreBoard::displayScores() const
{
    ifstream file("leader/scoreBoard.txt");
    cout << "\n========== LEADER / SCORE BOARD ==========\n";
    if (!file) throw GameException("leader/scoreBoard.txt is missing or cannot be opened.");
    string line;
    if (getline(file, line)) cout << line << "\n"; // header
    while (getline(file, line))
    {
        int pipes = 0;
        for (size_t i = 0; i < line.size(); ++i) if (line[i] == '|') ++pipes;
        if (pipes != 5) throw GameException("leader/scoreBoard.txt contains a corrupted record.");
        cout << line << "\n";
    }
    cout << "==========================================\n";
}

//  GameEngine Singleton 
GameEngine* GameEngine::instance = NULL;

GameEngine::GameEngine()
    : state(Menu), detective(NULL), cottage(NULL), board(NULL),
      locationRack(NULL), characterRack(NULL), victim(NULL),
      turnsLeft(25), maximumTurns(25), wrongTurnPenalty(5), wrongWordPenalty(10),
      startingCredibility(100), selectedProfile(0)
{
    for (int i = 0; i < 7; ++i) suspects[i] = NULL;
    for (int r = 0; r < 7; ++r) for (int c = 0; c < 7; ++c) locationProfileLetters[r][c] = ' ';
    for (int r = 0; r < 7; ++r) for (int c = 0; c < 8; ++c) characterProfileLetters[r][c] = ' ';
    for (int i = 0; i < 8; ++i) { interviewed[i] = false; characterLetters[i] = ' '; characterPositions[i] = i + 1; }
    for (int i = 0; i < 7; ++i) locationsSearched[i] = false;
    acceptedWords[0] = acceptedWords[1] = false;
    loadData();
}

GameEngine& GameEngine::getInstance()
{
    if (instance == NULL) instance = new GameEngine();
    return *instance;
}

void GameEngine::loadData()
{
    // Read the project rules from rules.txt; the manual specifies safe defaults.
    // Invalid or missing rule values do not prevent a new case from starting.
    maximumTurns = 25;
    startingCredibility = 100;
    wrongTurnPenalty = 5;
    wrongWordPenalty = 10;
    ifstream rules("rules.txt");
    if (rules)
    {
        string key;
        while (rules >> key)
        {
            if (key == "Max_Turns")
            {
                int value;
                if (rules >> value && value > 0) maximumTurns = value;
            }
            else if (key == "Starting_Credibility")
            {
                int value;
                if (rules >> value && value > 0) startingCredibility = value;
            }
            else if (key == "Wrong_Turn_Penalty")
            {
                int value;
                if (rules >> value && value > 0) wrongTurnPenalty = value;
            }
            else if (key == "Wrong_Word_Penalty")
            {
                int value;
                if (rules >> value && value > 0) wrongWordPenalty = value;
            }
            string rest;
            getline(rules, rest);
        }
    }

    // Load seven culprit profiles and their two words from clue.txt.
    const string roleOrder[7] = {"Cook", "Guard", "Servant", "Partner_1", "Partner_2", "PA", "Child"};
    ifstream clues("clue.txt");
    if (!clues) throw GameException("clue.txt is missing or cannot be opened.");
    string line; getline(clues, line); // header
    bool profileSeen[7] = {false,false,false,false,false,false,false};
    int profileCount = 0;
    while (getline(clues, line))
    {
        string f[4] = {}; splitPipeRow(line, f, 4);
        if (f[0].empty()) continue;
        int profile = -1;
        for (int i = 0; i < 7; ++i) if (f[0] == roleOrder[i]) profile = i;
        if (profile < 0 || profileSeen[profile]) throw GameException("clue.txt contains an invalid or duplicate role.");
        profileSeen[profile] = true;
        suspectRoles[profile] = f[0];
        profileWord1[profile] = f[1]; profileWord2[profile] = f[2];
        if (f[1].length() != 7 || f[2].length() != 8) throw GameException("clue.txt words must be 7 and 8 letters long.");
        // The business owner is interviewed first and is not one of the seven suspect rows.
        characterProfileLetters[profile][0] = f[2][0];
        ++profileCount;
    }
    if (profileCount != 7) throw GameException("clue.txt must contain seven culprit profiles.");

    // characters.txt contains exactly seven suspect records; the victim is stored separately.
    ifstream chars("characters.txt");
    if (!chars) throw GameException("characters.txt is missing or cannot be opened.");
    getline(chars, line); // header
    const string interviewRoleOrder[8] = {"Business Owner", "Cook", "Guard", "Servant", "Child", "Partner_1", "Partner_2", "PA"};
    int row = 0;
    bool roleSeen[7] = {false,false,false,false,false,false,false};
    while (chars && getline(chars, line))
    {
        string f[13] = {}; splitPipeRow(line, f, 13);
        if (f[0].empty()) continue;
        if (f[1].empty() || f[2].empty()) throw GameException("characters.txt contains a malformed suspect record.");
        int roleIndex = -1, interviewIndex = -1;
        for (int i = 0; i < 7; ++i) if (f[1] == roleOrder[i]) roleIndex = i;
        for (int i = 1; i < 8; ++i) if (f[1] == interviewRoleOrder[i]) interviewIndex = i;
        if (roleIndex < 0 || interviewIndex < 1 || roleSeen[roleIndex]) throw GameException("characters.txt contains an invalid or duplicate suspect role.");
        roleSeen[roleIndex] = true;
        suspectNames[roleIndex] = f[0]; suspectNations[roleIndex] = f[2];
        int pos = atoi(f[3].c_str());
        if (pos < 2 || pos > 8) throw GameException("characters.txt contains an invalid W2Pos.");
        characterPositions[interviewIndex] = pos;
        for (int profile = 0; profile < 7; ++profile)
            characterProfileLetters[profile][interviewIndex] = f[4 + profile].empty() ? ' ' : f[4 + profile][0];
        ++row;
    }
    if (row != 7) throw GameException("characters.txt must contain seven suspect records.");
    characterPositions[0] = 1;

    // Load the seven location records and their seven profile-specific clue letters.
    ifstream locs("locations.txt");
    if (!locs) throw GameException("locations.txt is missing or cannot be opened.");
    getline(locs, line); // header
    row = 0;
    while (locs && getline(locs, line) && row < 7)
    {
        string f[10] = {}; splitPipeRow(line, f, 10);
        if (f[0].empty()) continue;
        int pos = atoi(f[1].c_str());
        if (pos != row + 1) throw GameException("locations.txt positions must be 1 through 7 in order.");
        for (int profile = 0; profile < 7; ++profile)
            locationProfileLetters[profile][row] = f[2 + profile].empty() ? ' ' : f[2 + profile][0];
        ++row;
    }
    if (row != 7) throw GameException("locations.txt must contain seven location records.");

    // Confirm that the two file-based letter matrices match all target words.
    for (int profile = 0; profile < 7; ++profile)
    {
        for (int i = 0; i < 7; ++i)
            if (locationProfileLetters[profile][i] != profileWord1[profile][i]) throw GameException("locations.txt clue letters do not match clue.txt.");
        for (int i = 0; i < 8; ++i)
            if (characterProfileLetters[profile][i] != profileWord2[profile][i]) throw GameException("characters.txt clue letters do not match clue.txt.");
    }
}

void GameEngine::selectCulprit()
{
    selectedProfile = rand() % 7;
    culpritRole = suspectRoles[selectedProfile];
    culpritName = suspectNames[selectedProfile];
    board->loadTargets(profileWord1[selectedProfile], profileWord2[selectedProfile]);

    // Selected-profile clue letters are loaded from characters.txt and locations.txt.
    for (int i = 0; i < 8; ++i) characterLetters[i] = characterProfileLetters[selectedProfile][i];
    for (int i = 0; i < 7; ++i) locationsSearched[i] = false;

    // Mark the selected suspect in runtime objects; the file's culprit column stays zero.
    for (int i = 0; i < 7; ++i) if (suspects[i]) suspects[i]->setCulprit(i == selectedProfile);
}

void GameEngine::clearGame()
{
    delete detective; detective = NULL;
    delete cottage; cottage = NULL;
    delete board; board = NULL;
    delete locationRack; locationRack = NULL;
    delete characterRack; characterRack = NULL;
    delete victim; victim = NULL;
    for (int i = 0; i < 7; ++i) { delete suspects[i]; suspects[i] = NULL; }
}

void GameEngine::startNewGame()
{
    clearGame();
    cout << "\nEnter detective name (no spaces; use _ or . instead): ";
    getline(cin, detectiveName);
    while (detectiveName.empty() || detectiveName.find(' ') != string::npos)
    {
        cout << "Invalid name. Enter a non-empty name without spaces: ";
        getline(cin, detectiveName);
    }

    detective = new Detective(detectiveName, startingCredibility);
    cottage = new Cottage();
    board = new Scrabble();
    locationRack = new TileRack(7);
    characterRack = new TileRack(8);
    victim = new Victim("Mr_Leonardo", "French");

    // Construct all seven concrete suspect objects using the role hierarchy.
    for (int i = 0; i < 7; ++i)
    {
        if (suspectRoles[i] == "Cook") suspects[i] = new Cook(suspectNames[i], suspectNations[i]);
        else if (suspectRoles[i] == "Guard") suspects[i] = new Guard(suspectNames[i], suspectNations[i]);
        else if (suspectRoles[i] == "Servant") suspects[i] = new Servant(suspectNames[i], suspectNations[i]);
        else if (suspectRoles[i] == "Partner_1" || suspectRoles[i] == "Partner_2") suspects[i] = new Partner(suspectNames[i], suspectNations[i]);
        else if (suspectRoles[i] == "PA") suspects[i] = new PA(suspectNames[i], suspectNations[i]);
        else suspects[i] = new Child(suspectNames[i], suspectNations[i]);
    }

    // Store each person's Word 2 clue in that Character object.
    // The victim is position 1; suspect records retain their file-defined positions.
    victim->setCharacterClue(Word2, characterLetters[0], characterPositions[0]);
    for (int i = 0; i < 7; ++i)
    {
        int interviewIndex = (i == 0) ? 1 : (i == 1) ? 2 : (i == 2) ? 3 :
                             (i == 3) ? 5 : (i == 4) ? 6 : (i == 5) ? 7 : 4;
        suspects[i]->setCharacterClue(Word2, characterLetters[interviewIndex],
                                      characterPositions[interviewIndex]);
    }

    turnsLeft = maximumTurns;
    for (int i = 0; i < 8; ++i) interviewed[i] = false;
    for (int i = 0; i < 7; ++i) locationsSearched[i] = false;
    acceptedWords[0] = acceptedWords[1] = false;
    state = Playing;
    selectCulprit();

    cout << "\nCase initialized. One of the seven suspects stole the locker.\n";
    cout << "Starting credibility: " << detective->getCredibility() << " | Maximum turns: " << turnsLeft << "\n";
    gameLoop();
}

void GameEngine::visitLocation()
{
    cottage->displayLocations();
    cout << "Choose location number (0 to cancel): ";
    int choice;
    if (!(cin >> choice))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw GameException("Invalid location menu input.");
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (choice == 0) return;
    if (choice < 1 || choice > 7) throw GameException("Invalid location menu choice.");

    bool firstVisit = false;
    Clue locationClue = cottage->searchLocation(choice - 1, firstVisit);
    if (!firstVisit)
    {
        cout << "This location has already been searched. Search it again? (Y/N): ";
        char answer;
        cin >> answer;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (answer != 'Y' && answer != 'y') return;
    }

    locationsSearched[choice - 1] = true;
    char letter = locationProfileLetters[selectedProfile][choice - 1];
    cottage->setLocationClue(choice - 1, letter, choice);
    locationClue.clueLetter = letter;
    locationClue.cluePosition = choice;
    locationClue.clueRow = Word1;
    if (firstVisit)
    {
        board->placeClue(locationClue);
        locationRack->addTile(letter, choice);
        detective->addLocationLetter(letter);
    }
    cout << "Clue from " << choice << ": " << letter << " -> board position " << choice << "\n";
}

void GameEngine::interviewPerson()
{
    const char* names[8] = {"Mr_Leonardo","Mr_Enzo","Mr_Lukas","Mr_Toby","Ms_Celine","Ms_Rulana","Mr_Dmitry","Mr_Jad"};
    const char* roles[8] = {"Business Owner","Cook","Guard","Servant","Child","Partner_1","Partner_2","PA"};
    const int thresholds[8] = {80,0,0,0,75,50,50,35};
    cout << "\n------ PEOPLE TO INTERVIEW ------\n";
    for (int i = 0; i < 8; ++i)
        cout << "[" << i + 1 << "] " << names[i] << " - " << roles[i]
             << (interviewed[i] ? " (Interviewed)" : " (Not interviewed)") << "\n";
    cout << "Choose person (0 to cancel): ";
    int choice;
    if (!(cin >> choice))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw GameException("Invalid interview menu input.");
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (choice == 0) return;
    if (choice < 1 || choice > 8) throw GameException("Invalid interview selection.");
    int i = choice - 1;
    if (interviewed[i])
    {
        cout << "This person has already been interviewed. Interview again? (Y/N): ";
        char answer;
        cin >> answer;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (answer != 'Y' && answer != 'y') return;
        cout << "Previously collected clue: " << characterLetters[i]
             << " -> board position " << characterPositions[i] << "\n";
        return;
    }
    if (detective->getCredibility() < thresholds[i])
        throw GameException("Your credibility is too low to interview this person.");

    Clue clue(characterLetters[i], characterPositions[i], Word2);
    board->placeClue(clue);
    characterRack->addTile(characterLetters[i], characterPositions[i]);
    detective->addCharacterLetter(characterLetters[i]);
    interviewed[i] = true;
    cout << "Interview clue collected: " << characterLetters[i]
         << " -> position " << characterPositions[i] << "\n";

    // Runtime polymorphism displays the concrete person through a Character pointer.
    // The mapping connects interview-menu order to the seven suspect objects.
    Character* person = (i == 0) ? static_cast<Character*>(victim) :
        static_cast<Character*>(suspects[(i == 1) ? 0 : (i == 2) ? 1 : (i == 3) ? 2 :
                                (i == 4) ? 6 : (i == 5) ? 3 : (i == 6) ? 4 : 5]);
    if (person) person->display();
}

void GameEngine::formWord()
{
    cout << "\n[1] Form Word 1 (locations)\n[2] Form Word 2 (characters)\nChoose: ";
    int row;
    if (!(cin >> row))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw GameException("Invalid word-row input.");
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (row != 1 && row != 2) throw GameException("Choose row 1 or 2.");
    WordRow selected = (row == 1) ? Word1 : Word2;
    if (!board->isComplete(selected))
        throw GameException("Collect all letters in this row before forming its word.");

    // A completed row can be re-entered until it is correct or the case ends.
    // Each incorrect word applies only the specified credibility penalty.
    bool firstAttempt = true; // The game menu has already counted the first attempt.
    while (state == Playing && detective->getCredibility() > 0 && turnsLeft > 0)
    {
        if (!firstAttempt)
        {
            --turnsLeft;
            detective->setTurns(detective->getTurns() + 1);
        }
        firstAttempt = false;
        cout << "Board letters: " << board->getFormedWord(selected) << "\nEnter the word: ";
        string answer;
        getline(cin, answer);
        if (board->checkWord(selected, answer))
        {
            acceptedWords[row - 1] = true;
            cout << "Correct! Word accepted.\n";
            if (acceptedWords[0] && acceptedWords[1])
                cout << "Both words are solved. The profile points to role: " << culpritRole << "\n";
            return;
        }
        cout << "Incorrect word. -" << wrongWordPenalty << " credibility.\n";
        detective->reduceCredibility(wrongWordPenalty);
    }
}

void GameEngine::accuseSuspect()
{
    if (!acceptedWords[0] || !acceptedWords[1])
        throw GameException("Solve both words before making an accusation.");
    cout << "\n------ ACCUSE A SUSPECT ------\n";
    for (int i = 0; i < 7; ++i) cout << "[" << i + 1 << "] " << suspectNames[i] << " (" << suspectRoles[i] << ")\n";
    cout << "Your accusation (1-7): ";
    int choice; cin >> choice; cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (choice < 1 || choice > 7) throw GameException("Invalid accusation choice.");
    if (suspectRoles[choice - 1] == culpritRole && suspectNames[choice - 1] == culpritName)
        finishGame(true);
    else
    {
        cout << "Wrong accusation! -" << wrongTurnPenalty << " credibility.\n";
        detective->reduceCredibility(wrongTurnPenalty);
    }
}

void GameEngine::finishGame(bool won)
{
    state = won ? Won : Lost;
    cout << "\n====================================\n";
    cout << (won ? "             YOU WIN!\n" : "             YOU LOSE!\n");
    cout << "Culprit: " << culpritName << " (" << culpritRole << ")\n";
    cout << "Credibility left: " << detective->getCredibility() << "\n";
    cout << "Turns used: " << detective->getTurns() << "\n";
    cout << "====================================\n";
    scoreBoard.addScore(detectiveName, won ? "WIN" : "LOSE", detective->getCredibility(), turnsLeft, culpritRole);
}

void GameEngine::gameLoop()
{
    bool word1Accepted = false, word2Accepted = false;
    while (state == Playing && turnsLeft > 0 && detective->getCredibility() > 0)
    {
        cout << "\n========== THE LOCKER HEIST ==========\n";
        cout << "Detective: " << detectiveName << " | Credibility: " << detective->getCredibility()
             << " | Turns left: " << turnsLeft << "\n";
        cout << "[1] Visit a Location\n[2] Interview a Person\n[3] View Scrabble Board (free)\n"
             << "[4] Form a Word\n[5] Accuse a Suspect\n[6] Quit\nSelect: ";
        int choice;
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a number.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        try
        {
            if (choice == 1) { --turnsLeft; detective->setTurns(detective->getTurns() + 1); visitLocation(); }
            else if (choice == 2) { --turnsLeft; detective->setTurns(detective->getTurns() + 1); interviewPerson(); }
            else if (choice == 3) board->displayBoard();
            else if (choice == 4)
            {
                --turnsLeft; detective->setTurns(detective->getTurns() + 1);
                formWord();
                if (board->isComplete(Word1) && board->isComplete(Word2))
                {
                    word1Accepted = board->checkWord(Word1, board->getFormedWord(Word1));
                    word2Accepted = board->checkWord(Word2, board->getFormedWord(Word2));
                }
            }
            else if (choice == 5) { --turnsLeft; detective->setTurns(detective->getTurns() + 1); accuseSuspect(); }
            else if (choice == 6) { --turnsLeft; detective->setTurns(detective->getTurns() + 1); state = Lost; finishGame(false); break; }
            else throw GameException("Invalid game menu option.");
        }
        catch (const GameException& error)
        {
            cout << error.what() << "\n";
            detective->reduceCredibility(wrongTurnPenalty);
        }

        // Only force a loss if the case is still active after the action.
        // This preserves a win already achieved on the final available turn.
        if (state == Playing && (detective->getCredibility() <= 0 || turnsLeft <= 0))
        {
            finishGame(false);
            break;
        }
        (void)word1Accepted;
        (void)word2Accepted;
    }
}

void GameEngine::showTextFile(const string& filename) const
{
    ifstream file(filename.c_str());
    cout << "\n";
    if (!file) throw GameException(filename + " is missing or cannot be opened.");
    string line;
    while (getline(file, line)) cout << line << "\n";
}

void GameEngine::run()
{
    srand(static_cast<unsigned int>(time(NULL)));
    cout << "============================================\n";
    cout << "          THE LOCKER HEIST - OOP\n";
    cout << "============================================\n";
    showTextFile("about.txt");

    int choice = 0;
    while (choice != ExitGame)
    {
        cout << "\n============== MAIN MENU ==============\n";
        cout << "[1] New Game\n[2] View Leader/Score Board\n[3] About\n[4] Rules\n[5] Exit\nSelect: ";
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Enter a valid number.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        try
        {
            if (choice == NewGame) startNewGame();
            else if (choice == ScoreBoard) scoreBoard.displayScores();
            else if (choice == About) showTextFile("about.txt");
            else if (choice == Rules) showTextFile("rules.txt");
            else if (choice == ExitGame) { state = Exit; cout << "Thank you for playing.\n"; }
            else cout << "Invalid menu choice.\n";
        }
        catch (const GameException& error) { cout << error.what() << "\n"; }
    }
}

GameEngine::~GameEngine()
{
    clearGame();
    instance = NULL;
}

ostream& operator<<(ostream& out, const GameEngine& engine)
{
    out << "Game state: " << engine.state;
    return out;
}

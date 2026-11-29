#ifndef HEIST_H
#define HEIST_H

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <iomanip>

using namespace std;


enum GameState { Menu, Playing, Won, Lost, Exit };
enum MenuChoice { NewGame = 1, ScoreBoard = 2, About = 3, Rules = 4, ExitGame = 5 };
enum WordRow { Word1, Word2 };

struct Tile
{
    char tileLetter;
    bool filled;

    Tile(char letter = ' ', bool state = false);
    bool operator==(const Tile& other) const;
    bool operator!=(const Tile& other) const;
    bool operator<(const Tile& other) const;
};

struct Clue
{
    char clueLetter;
    int cluePosition;
    WordRow clueRow;

    Clue(char letter = ' ', int position = 0, WordRow row = Word1);
};

struct Location
{
    string locName;
    char letterClueLoc;
    int boardPosLoc;
    WordRow locRow;
    bool locSearchFlag;

    Location();
};

// Class : GameException
class GameException
{
private:
    string message;
public:
    GameException(const string& msg);
    string what() const;
};

//Class : DynamicArray
template <class T>
class DynamicArray
{
private:
    T* data;
    int count;
    int capacity;

    void grow()
    {
        int newCapacity = (capacity == 0) ? 2 : capacity * 2;
        T* fresh = new T[newCapacity];
        for (int i = 0; i < count; ++i) fresh[i] = data[i];
        delete[] data;
        data = fresh;
        capacity = newCapacity;
    }

public:
    DynamicArray() : data(NULL), count(0), capacity(0) {}

    DynamicArray(const DynamicArray& other) : data(NULL), count(other.count), capacity(other.capacity)
    {
        if (capacity > 0) data = new T[capacity];
        for (int i = 0; i < count; ++i) data[i] = other.data[i];
    }

    ~DynamicArray() { delete[] data; }

    DynamicArray& operator=(const DynamicArray& other)
    {
        if (this != &other)
        {
            T* fresh = (other.capacity > 0) ? new T[other.capacity] : NULL;
            for (int i = 0; i < other.count; ++i) fresh[i] = other.data[i];
            delete[] data;
            data = fresh;
            count = other.count;
            capacity = other.capacity;
        }
        return *this;
    }

    void add(const T& value)
    {
        if (count == capacity) grow();
        data[count++] = value;
    }

    // Returns the number of currently stored elements.
    int size() const { return count; }

    T& at(int index)
    {
        if (index < 0 || index >= count) throw GameException("Invalid dynamic-array index.");
        return data[index];
    }

    const T& at(int index) const
    {
        if (index < 0 || index >= count) throw GameException("Invalid dynamic-array index.");
        return data[index];
    }

    void clear() { count = 0; }

    void removeAt(int index)
    {
        if (index < 0 || index >= count) throw GameException("Invalid dynamic-array removal index.");
        for (int i = index; i < count - 1; ++i) data[i] = data[i + 1];
        --count;
    }
};

/*Class: Character
   Abstract parent for every person in the mystery. */
class Character
{
protected:
    string characterName;
    string characterRole;
    string nationality;
    bool isCulprit;
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;

public:
    Character(const string& name, const string& role, const string& nation, bool culprit = false);
    virtual ~Character();

    // GameEngine utilizes this virtual function for runtime polymorphism.
    virtual void display() const = 0;

    string getName() const;
    string getRole() const;
    string getNationality() const;
    bool getIsCulprit() const;
    void setCulprit(bool value);
    void setCharacterClue(WordRow row, char letter, int position);
    WordRow getCharacterClueRow() const;
    char getCharacterClueLetter() const;
    int getCharacterCluePosition() const;

    friend class GameEngine;
    friend ostream& operator<<(ostream& out, const Character& person);
    friend istream& operator>>(istream& in, Character& person);
};

/* Class : Victim
   Represents the business owner, who is interviewed but never accused. */
class Victim : public Character
{
public:
    Victim(const string& name, const string& nation);
    void display() const;
};

/* Class : Suspect
   Virtual base for all seven possible culprits. */
class Suspect : public virtual Character
{
public:
    Suspect(const string& name, const string& role, const string& nation);
    virtual ~Suspect();
};

/* Class: Detective
   Represents the player and stores game statistics. */
class Detective : public Character
{
private:
    int credibility;
    int turns;
    string collectedLocationLetters;
    string collectedCharacterLetters;

public:
    // Starts a new detective with the standard project values.
    // GameEngine updates turns while the Detective stores the count.
    Detective(const string& name = "Agent", int credit = 100);
    void display() const;
    int getCredibility() const;
    int getTurns() const;
    void setTurns(int value);
    void reduceCredibility(int amount);
    void addLocationLetter(char letter);
    void addCharacterLetter(char letter);
};

// Class : BusinessRelations
class BusinessRelations : public virtual Suspect
{
public:
    // Builds the business-relations branch of the diamond.
    // PA and Partner utilize this shared branch.
    BusinessRelations(const string& name, const string& role, const string& nation);
    void display() const;
};

/* Class : HouseHelp
   Suspect branch for cook, guard, and servant. */
class HouseHelp : public virtual Suspect
{
public:
    HouseHelp(const string& name, const string& role, const string& nation);
    void display() const;
};

/* Class : CloseRelations
   Suspect branch for the owner's child and PA. */
class CloseRelations : public virtual Suspect
{
public:
    CloseRelations(const string& name, const string& role, const string& nation);
    void display() const;
};

/* Class : Partner
   Concrete business partner suspect. */
class Partner : public BusinessRelations
{
public:
    Partner(const string& name, const string& nation);
    void display() const;
};

/* Class Begin: PA
   Inherits two virtual Suspect branches to demonstrate the diamond solution. */
class PA : public BusinessRelations, public CloseRelations
{
public:
    // Initializes one shared virtual Suspect/Character base.
    // This constructor resolves the diamond inheritance explicitly.
    PA(const string& name, const string& nation);
    void display() const;
};

/* Class : Cook
   Concrete house-help suspect. */
class Cook : public HouseHelp
{
public:
    Cook(const string& name, const string& nation);
    void display() const;
};

/* Class B: Guard
   Concrete house-help suspect. */
class Guard : public HouseHelp
{
public:
    Guard(const string& name, const string& nation);
    void display() const;
};

/* Class : Servant
   Concrete house-help suspect. */
class Servant : public HouseHelp
{
public:
    Servant(const string& name, const string& nation);
    void display() const;
};

/* Class : Child
   Concrete close-relations suspect. */
class Child : public CloseRelations
{
public:
    Child(const string& name, const string& nation);
    void display() const;
};

/* Class : TileRack
   Stores collected clue tiles independently of the board. */
class TileRack
{
private:
    DynamicArray<Tile> tiles;
    DynamicArray<int> positions;
    int maximum;

public:
    TileRack(int maxSize = 8);
    TileRack(const TileRack& other);
    TileRack& operator=(const TileRack& other);
    ~TileRack();
    void addTile(char letter, int position);
    void removeTile(int position);
    bool isFull() const;
    bool isEmpty() const;
    void display() const;
    int size() const;
    TileRack operator+(const TileRack& other) const;
    friend ostream& operator<<(ostream& out, const TileRack& rack);
};

/* Class : Cottage
   Owns the seven searchable locations using DynamicArray<Location>. */
class Cottage
{
private:
    DynamicArray<Location> locations;

public:
    // Loads the seven locations from locations.txt.
    Cottage();
    // Copies locations including each searched-state flag.
    Cottage(const Cottage& other);
    // Replaces locations with a deep copy of another cottage.
    Cottage& operator=(const Cottage& other);
    // Releases owned location storage through the DynamicArray destructor.
    ~Cottage();
    // Searches a location by its menu index and returns its clue.
    Clue searchLocation(int index, bool& firstVisit);
    void setLocationClue(int index, char letter, int position);
    void displayLocations() const;
    int getLocationCount() const;
};

/* Class : Scrabble
   Holds two independent rows of clue tiles and validates word completion. */
class Scrabble
{
private:
    DynamicArray<Tile> rows[2];
    string targetWords[2];

public:
    // Initializes 7 and 8 empty tile positions for the two puzzle words.
    // Target words are loaded from the selected profile in clue.txt.
    Scrabble();
    // Copies both board rows and the target words.
    Scrabble(const Scrabble& other);
    // Replaces both board rows and target words with independent copies.
    Scrabble& operator=(const Scrabble& other);
    // Releases both row arrays through their member destructors.
    ~Scrabble();
    // Loads the two correct words for a randomly selected culprit profile.
    // The words are utilized only for validation after board completion.
    void loadTargets(const string& word1, const string& word2);
    // Places a clue letter at its one-based board position.
    void placeClue(const Clue& clue);
    // Prints both board rows, displaying blanks for missing tiles.
    // Viewing the board does not utilize a game turn.
    void displayBoard() const;
    // Returns true when all positions in the selected row are filled.
    // The caller utilizes this before asking the player to form a word.
    bool isComplete(WordRow row) const;
    // Builds the visible row word in position order.
    string getFormedWord(WordRow row) const;
    // Checks a typed word against the selected profile's target.
    bool checkWord(WordRow row, const string& answer) const;
    friend ostream& operator<<(ostream& out, const Scrabble& board);
    friend istream& operator>>(istream& in, Scrabble& board);
};

/* Class : LeaderScoreBoard
   Persists game outcomes between program sessions. */
class LeaderScoreBoard
{
public:
    // Appends a completed game to the persistent scoreboard file.
    void addScore(const string& detective, const string& result, int credibility,
        int turnsLeft, const string& culprit);
    // Displays all stored score records from the scoreboard file.
    // Missing files are reported without crashing the game.
    void displayScores() const;
};

//Class: GameEngine
class GameEngine
{
private:
    static GameEngine* instance;
    GameState state;
    Detective* detective;
    Cottage* cottage;
    Scrabble* board;
    TileRack* locationRack;
    TileRack* characterRack;
    LeaderScoreBoard scoreBoard;
    Victim* victim;
    Suspect* suspects[7];
    string suspectNames[7];
    string suspectRoles[7];
    string suspectNations[7];
    char characterLetters[8];
    int characterPositions[8];
    char locationProfileLetters[7][7];
    char characterProfileLetters[7][8];
    string profileWord1[7];
    string profileWord2[7];
    bool interviewed[8];
    bool locationsSearched[7];
    bool acceptedWords[2];
    string culpritRole;
    string culpritName;
    string detectiveName;
    int turnsLeft;
    int maximumTurns;
    int wrongTurnPenalty;
    int wrongWordPenalty;
    int startingCredibility;
    int selectedProfile;

    // Private constructor ensures that only one engine can exist.
    GameEngine();

    // Reads character metadata and clue profile data from text files.
    void loadData();
    // Selects one of the seven suspect profiles and configures the board.
    // The selected profile determines the letters and positions used.
    void selectCulprit();
    // Runs one new detective case from initialization to completion.
    void startNewGame();
    // Runs the repeated action menu while the case remains active.
    // Each action except board viewing consumes one turn.
    void gameLoop();
    // Handles one location visit and transfers its clue to the board.
    void visitLocation();
    // Handles interviews and credibility restrictions for all eight people.
    void interviewPerson();
    // Lets the player submit a completed row as a word.
    void formWord();
    // Lets the player accuse one of the seven suspects.
    // The game is won only when the selected suspect is the culprit.
    void accuseSuspect();
    // Ends a case, reports its result, and saves the scoreboard record.
    void finishGame(bool won);
    // Displays the project rules or about text from its data file.
    void showTextFile(const string& filename) const;
    // Clears all heap objects created for the previous case.
    void clearGame();

public:
    // Returns the only GameEngine instance.
    // The program utilizes this Singleton accessor from main().
    static GameEngine& getInstance();
    // Displays the main menu and routes the selected menu action.
    void run();
    ~GameEngine();

    friend ostream& operator<<(ostream& out, const GameEngine& engine);
};

ostream& operator<<(ostream& out, const Tile& tile);
istream& operator>>(istream& in, Tile& tile);
ostream& operator<<(ostream& out, const Location& location);
istream& operator>>(istream& in, Location& location);
istream& operator>>(istream& in, Character& person);
istream& operator>>(istream& in, Scrabble& board);
ostream& operator<<(ostream& out, const Character& person);
ostream& operator<<(ostream& out, const Scrabble& board);
ostream& operator<<(ostream& out, const TileRack& rack);

#endif

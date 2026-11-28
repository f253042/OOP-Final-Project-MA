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
    // Stores a readable error message for the caller.
    // Every error is prefixed as required by the project manual.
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

    // Grows allocated storage while preserving existing elements.
    // This function utilizes doubling to reduce repeated allocations.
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
    // Initializes an empty array with no allocated elements.
    // The array will utilize memory only when an item is added.
    DynamicArray() : data(NULL), count(0), capacity(0) {}

    // Copies every element into separately allocated storage.
    // This deep copy utilizes the copy constructor of T where needed.
    DynamicArray(const DynamicArray& other) : data(NULL), count(other.count), capacity(other.capacity)
    {
        if (capacity > 0) data = new T[capacity];
        for (int i = 0; i < count; ++i) data[i] = other.data[i];
    }

    // Releases all memory owned by this dynamic array.
    // This destructor utilizes delete[] to match the allocation.
    ~DynamicArray() { delete[] data; }

    // Replaces current contents with a deep copy of another array.
    // Self-assignment is checked before utilizing the source data.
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

    // Adds one element, expanding storage when required.
    // The caller can utilize this method for any supported type.
    void add(const T& value)
    {
        if (count == capacity) grow();
        data[count++] = value;
    }

    // Returns the number of currently stored elements.
    // The count lets game classes utilize the array safely.
    int size() const { return count; }

    // Provides checked access to an existing element.
    // Invalid indices utilize the project's custom exception.
    T& at(int index)
    {
        if (index < 0 || index >= count) throw GameException("Invalid dynamic-array index.");
        return data[index];
    }

    // Provides read-only checked access to an existing element.
    // Const objects can utilize this overload without modification.
    const T& at(int index) const
    {
        if (index < 0 || index >= count) throw GameException("Invalid dynamic-array index.");
        return data[index];
    }

    // Removes all elements but retains allocated capacity.
    // This permits the same array to be utilized again.
    void clear() { count = 0; }

    // Removes an element while shifting later values into its place.
    // The caller utilizes this operation to maintain a compact dynamic array.
    void removeAt(int index)
    {
        if (index < 0 || index >= count) throw GameException("Invalid dynamic-array removal index.");
        for (int i = index; i < count - 1; ++i) data[i] = data[i + 1];
        --count;
    }
};

// Class : Character
class Character
{
protected:
    string characterName;
    string characterRole;
    string nationality;
    bool isCulprit;
    // Each person carries the clue metadata used to populate Word 2.
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;

public:
    // Initializes shared identity information for all people.
    // Derived classes utilize this constructor through inheritance.
    Character(const string& name, const string& role, const string& nation, bool culprit = false);
    virtual ~Character();

    // Requires every concrete character type to provide its own display.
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

// Class: Victim
class Victim : public Character
{
public:
    // Creates the non-suspect owner character.
    // The owner utilizes the shared Character identity fields.
    Victim(const string& name, const string& nation);
    void display() const;
};

//Class: Suspect
class Suspect : public virtual Character
{
public:
    // Initializes a suspect's shared Character subobject.
    // Virtual inheritance lets PA utilize only one Suspect/Character base.
    Suspect(const string& name, const string& role, const string& nation);
    virtual ~Suspect();
};

//Class : Detective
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

// Class : HouseHelp
class HouseHelp : public virtual Suspect
{
public:
    // Builds the house-help branch for its derived roles.
    // Derived classes utilize this common display implementation.
    HouseHelp(const string& name, const string& role, const string& nation);
    void display() const;
};

// Class : CloseRelations
class CloseRelations : public virtual Suspect
{
public:
    // Builds the close-relations branch of the diamond.
    // PA utilizes this alongside BusinessRelations.
    CloseRelations(const string& name, const string& role, const string& nation);
    void display() const;
};

// Class : Partner
class Partner : public BusinessRelations
{
public:
    // Creates a partner with the supplied identity.
    // Partner utilizes the BusinessRelations branch.
    Partner(const string& name, const string& nation);
    void display() const;
};

//Class : PA
class PA : public BusinessRelations, public CloseRelations
{
public:
    // Initializes one shared virtual Suspect/Character base.
    // This constructor resolves the diamond inheritance explicitly.
    PA(const string& name, const string& nation);
    void display() const;
};

//Class Begin: Cook
class Cook : public HouseHelp
{
public:
    // Creates the cook suspect.
    // The object utilizes HouseHelp for shared role behavior.
    Cook(const string& name, const string& nation);
    void display() const;
};

// Class : Guard
class Guard : public HouseHelp
{
public:
    // Creates the guard suspect.
    // The object utilizes HouseHelp for shared role behavior.
    Guard(const string& name, const string& nation);
    void display() const;
};

//Class : Servant
class Servant : public HouseHelp
{
public:
    // Creates the servant suspect.
    // The object utilizes HouseHelp for shared role behavior.
    Servant(const string& name, const string& nation);
    void display() const;
};

// Class : Child
class Child : public CloseRelations
{
public:
    // Creates the owner's child suspect.
    // The object utilizes CloseRelations for shared behavior.
    Child(const string& name, const string& nation);
    void display() const;
};

// Class Begin: TileRack
class TileRack
{
private:
    /* Earlier raw-DMA logic retained as comments after template refactoring:
       Tile* rawTiles = new Tile[maximum];
       // addTile would assign rawTiles[count++] and destructor would delete[] rawTiles.
       The current implementation uses DynamicArray<Tile> instead. */
    DynamicArray<Tile> tiles;
    DynamicArray<int> positions;
    int maximum;

public:
    // Creates a rack with a fixed maximum capacity.
    // Each clue position is stored alongside its tile.
    TileRack(int maxSize = 8);
    // Deep-copies the stored tiles and their board positions.
    // The copy utilizes DynamicArray copy constructors for independent storage.
    TileRack(const TileRack& other);
    // Replaces this rack with an independent copy of another rack.
    // Assignment utilizes DynamicArray deep-copy assignment.
    TileRack& operator=(const TileRack& other);
    // Releases owned dynamic-array storage through its member destructors.
    // TileRack utilizes automatic cleanup of both DynamicArray members.
    ~TileRack();
    // Adds one tile and its matching board position.
    // A full rack utilizes GameException to reject the operation.
    void addTile(char letter, int position);
    // Removes a tile matching the supplied board position.
    // TileRack utilizes the same position record to remove the corresponding tile.
    void removeTile(int position);
    // Reports whether the rack has reached its maximum capacity.
    // GameEngine utilizes this check before adding more clues.
    bool isFull() const;
    // Reports whether the rack currently has no stored clues.
    // GameEngine utilizes this check before attempting rack operations.
    bool isEmpty() const;
    // Displays all collected tiles and their assigned positions.
    // The detective utilizes this to review collected evidence.
    void display() const;
    int size() const;
    TileRack operator+(const TileRack& other) const;
    friend ostream& operator<<(ostream& out, const TileRack& rack);
};

// Class: Cottage
class Cottage
{
private:
    /* Earlier raw-DMA logic retained as comments after template refactoring:
       Location* rawLocations = new Location[7];
       // Each searched location was stored in rawLocations[index].
       The current implementation uses DynamicArray<Location> instead. */
    DynamicArray<Location> locations;

public:
    // Loads the seven locations from locations.txt.
    // The object utilizes safe defaults if the file cannot be read.
    Cottage();
    // Copies locations including each searched-state flag.
    // The copy utilizes DynamicArray deep copying for separate ownership.
    Cottage(const Cottage& other);
    // Replaces locations with a deep copy of another cottage.
    // Assignment utilizes DynamicArray deep-copy assignment.
    Cottage& operator=(const Cottage& other);
    // Releases owned location storage through the DynamicArray destructor.
    // Cottage utilizes automatic cleanup of its dynamic-array member.
    ~Cottage();
    // Searches a location by its menu index and returns its clue.
    // Repeated searches are controlled by the searched flag.
    Clue searchLocation(int index, bool& firstVisit);
    void setLocationClue(int index, char letter, int position);
    void displayLocations() const;
    int getLocationCount() const;
};

// Class Begin: Scrabble
class Scrabble
{
private:
    /* Earlier jagged raw-DMA logic retained as comments after template refactoring:
       Tile* rawRow1 = new Tile[7];
       Tile* rawRow2 = new Tile[8];
       The current implementation uses two DynamicArray<Tile> rows instead. */
    DynamicArray<Tile> rows[2];
    string targetWords[2];

public:
    // Initializes 7 and 8 empty tile positions for the two puzzle words.
    // Target words are loaded from the selected profile in clue.txt.
    Scrabble();
    // Copies both board rows and the target words.
    // The rows utilize DynamicArray deep-copy constructors.
    Scrabble(const Scrabble& other);
    // Replaces both board rows and target words with independent copies.
    // Assignment utilizes DynamicArray deep-copy assignment.
    Scrabble& operator=(const Scrabble& other);
    // Releases both row arrays through their member destructors.
    // Scrabble utilizes automatic cleanup of its DynamicArray rows.
    ~Scrabble();
    // Loads the two correct words for a randomly selected culprit profile.
    // The words are utilized only for validation after board completion.
    void loadTargets(const string& word1, const string& word2);
    // Places a clue letter at its one-based board position.
    // Invalid or occupied positions utilize GameException.
    void placeClue(const Clue& clue);
    // Prints both board rows, displaying blanks for missing tiles.
    // Viewing the board does not utilize a game turn.
    void displayBoard() const;
    // Returns true when all positions in the selected row are filled.
    // The caller utilizes this before asking the player to form a word.
    bool isComplete(WordRow row) const;
    // Builds the visible row word in position order.
    // The result is utilized for display and comparison.
    string getFormedWord(WordRow row) const;
    // Checks a typed word against the selected profile's target.
    // Comparison is case-insensitive and returns a Boolean result.
    bool checkWord(WordRow row, const string& answer) const;
    friend ostream& operator<<(ostream& out, const Scrabble& board);
    friend istream& operator>>(istream& in, Scrabble& board);
};

// Class : LeaderScoreBoard
class LeaderScoreBoard
{
public:
    // Appends a completed game to the persistent scoreboard file.
    // The method utilizes a stable pipe-separated record format.
    void addScore(const string& detective, const string& result, int credibility,
                  int turnsLeft, const string& culprit);
    // Displays all stored score records from the scoreboard file.
    // Missing files are reported without crashing the game.
    void displayScores() const;
};

// Class : GameEngine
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
    // The static accessor utilizes this object for the complete session.
    GameEngine();

    // Reads character metadata and clue profile data from text files.
    // Defaults are retained if a file cannot be opened.
    void loadData();
    // Selects one of the seven suspect profiles and configures the board.
    // The selected profile determines the letters and positions used.
    void selectCulprit();
    // Runs one new detective case from initialization to completion.
    // The main menu utilizes this method for each New Game request.
    void startNewGame();
    // Runs the repeated action menu while the case remains active.
    // Each action except board viewing consumes one turn.
    void gameLoop();
    // Handles one location visit and transfers its clue to the board.
    // The location rack utilizes the clue as a record of collected evidence.
    void visitLocation();
    // Handles interviews and credibility restrictions for all eight people.
    // The character rack utilizes the collected character clue.
    void interviewPerson();
    // Lets the player submit a completed row as a word.
    // Wrong answers utilize the configured credibility penalty.
    void formWord();
    // Lets the player accuse one of the seven suspects.
    // The game is won only when the selected suspect is the culprit.
    void accuseSuspect();
    // Ends a case, reports its result, and saves the scoreboard record.
    // The game engine utilizes this method for both win and loss states.
    void finishGame(bool won);
    // Displays the project rules or about text from its data file.
    // This utility utilizes a fallback message when a file is unavailable.
    void showTextFile(const string& filename) const;
    // Clears all heap objects created for the previous case.
    // New games utilize this method to avoid leaking old state.
    void clearGame();

public:
    // Returns the only GameEngine instance.
    // The program utilizes this Singleton accessor from main().
    static GameEngine& getInstance();
    // Displays the main menu and routes the selected menu action.
    // The driver utilizes this method to run the full application.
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

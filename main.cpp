#include "heist.h"


int main()
{
    try
    {
        GameEngine::getInstance().run();
    }
    catch (const GameException& error)
    {
        cout << error.what() << endl;
    }
    system("pause");
}

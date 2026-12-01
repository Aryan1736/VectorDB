#include "Server.hpp"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    bool demoMode = false;

    if(const char* modeEnv = std::getenv("VECTORDB_MODE"))
    {
        std::string m(modeEnv);
        if(m == "demo" || m == "DEMO" || m == "1" || m == "true")
            demoMode = true;
    }

    for(int i = 1; i < argc; i++)
    {
        if(std::strcmp(argv[i], "--demo") == 0)
            demoMode = true;
        else if(std::strcmp(argv[i], "--full") == 0)
            demoMode = false;
    }

    int port = 8080;
    if(const char* portEnv = std::getenv("PORT"))
    {
        try
        {
            int p = std::stoi(portEnv);
            if(p > 0 && p <= 65535)
                port = p;
        }
        catch(...)
        {
        }
    }

    std::cout << "[VectorLab] Starting in "
              << (demoMode ? "DEMO (model-free)" : "FULL (Ollama)")
              << " mode on port " << port << "\n";

    Server server(demoMode);
    server.start(port);

    return 0;
}

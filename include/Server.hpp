#pragma once

#include "VectorDB.hpp"
#include "DocumentDB.hpp"
#include "OllamaClient.hpp"
#include "RAGEngine.hpp"

class Server
{
private:

    VectorDB db;
    RAGEngine rag;
    OllamaClient ollama;
    bool demoMode;

public:

    explicit Server(bool demo = false);

    void start(
        int port = 8080
    );
};

#pragma once

#include "DocumentDB.hpp"
#include "OllamaClient.hpp"
#include <string>
#include <vector>

class RAGEngine
{
private:

    DocumentDB db;

    OllamaClient ollama;

public:

    struct AskResult
    {
        std::string answer;
        std::vector<std::pair<float, DocItem>> contexts;
    };

    RAGEngine();

    int addDocument(
        const std::string& title,
        const std::string& text
    );

    std::vector<std::pair<float, DocItem>>
    retrieveWithScores(
        const std::string& question,
        int k = 3
    );

    std::vector<std::pair<float, DocItem>>
    retrieveByEmbedding(
        const std::vector<float>& qEmb,
        int k = 3
    );

    std::vector<DocItem>
    retrieve(
        const std::string& question,
        int k = 3
    );

    AskResult askWithContexts(
        const std::string& question,
        int k = 3
    );

    AskResult askDemo(
        const std::string& question,
        int k = 3
    );

    std::string ask(
        const std::string& question,
        int k = 3
    );

    void loadDemoCorpus();

    void clearDocuments();

    std::vector<DocItem> allDocuments();

    bool removeDocument(int id);

    size_t documentCount();

    int documentDims() const;
};

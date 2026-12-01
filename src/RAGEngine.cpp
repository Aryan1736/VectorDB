#include "RAGEngine.hpp"

#include "Chunker.hpp"
#include "DemoData.hpp"

#include <sstream>

RAGEngine::RAGEngine()
{
}

int RAGEngine::addDocument(
    const std::string& title,
    const std::string& text
)
{
    auto chunks =
        Chunker::chunkText(
            text,
            200,
            30
        );

    int inserted = 0;

    for(size_t i = 0; i < chunks.size(); i++)
    {
        auto emb =
            ollama.embed(
                chunks[i]
            );

        if(emb.empty())
            continue;

        std::string chunkTitle =
            title +
            " [chunk " +
            std::to_string(i + 1) +
            "]";

        db.insert(
            chunkTitle,
            chunks[i],
            emb
        );

        inserted++;
    }

    return inserted;
}

std::vector<std::pair<float, DocItem>>
RAGEngine::retrieveWithScores(
    const std::string& question,
    int k
)
{
    if(db.size() == 0)
        return {};

    auto qEmb =
        ollama.embed(
            question
        );

    if(qEmb.empty())
        return {};

    return db.search(
        qEmb,
        k
    );
}

std::vector<std::pair<float, DocItem>>
RAGEngine::retrieveByEmbedding(
    const std::vector<float>& qEmb,
    int k
)
{
    if(db.size() == 0 || qEmb.empty())
        return {};

    return db.search(
        qEmb,
        k
    );
}

std::vector<DocItem>
RAGEngine::retrieve(
    const std::string& question,
    int k
)
{
    auto results =
        retrieveWithScores(
            question,
            k
        );

    std::vector<DocItem> docs;

    for(auto& [dist, doc] : results)
    {
        docs.push_back(doc);
    }

    return docs;
}

RAGEngine::AskResult
RAGEngine::askWithContexts(
    const std::string& question,
    int k
)
{
    auto results =
        retrieveWithScores(
            question,
            k
        );

    if(results.empty())
    {
        return
        {
            "I couldn't find relevant information in the indexed documents to answer this question. Try uploading a document containing the information you're looking for.",
            {}
        };
    }

    std::stringstream prompt;

    prompt
        << "You are a strict document-grounded assistant. Answer the question using ONLY the provided context below.\n"
        << "Rules:\n"
        << "- Use ONLY facts explicitly stated in the Context. Do NOT use any pretrained or external knowledge.\n"
        << "- Do NOT guess, assume, or extrapolate beyond what is written in the Context.\n"
        << "- You may summarize, explain, compare, and synthesize information across the provided context chunks.\n"
        << "- If the provided Context does not contain enough information to answer the question, respond with: \"I couldn't find relevant information in the indexed documents to answer this question.\"\n\n";

    prompt
        << "Context:\n";

    for(size_t i = 0; i < results.size(); i++)
    {
        const auto& doc = results[i].second;
        prompt
            << "[" << (i + 1) << "] "
            << doc.title << ":\n"
            << doc.text
            << "\n\n";
    }

    prompt
        << "Question:\n"
        << question
        << "\n\nAnswer:";

    return
    {
        ollama.generate(prompt.str()),
        std::move(results)
    };
}

RAGEngine::AskResult
RAGEngine::askDemo(
    const std::string& question,
    int k
)
{
    auto emb = findPresetEmbedding(question, "doc");
    if(emb.empty())
        emb = findPresetEmbedding(question);

    if(emb.empty())
    {
        return
        {
            "Demo Mode uses precomputed embeddings. Please select a supported preset document query to explore retrieval.",
            {}
        };
    }

    auto results = retrieveByEmbedding(emb, k);

    if(results.empty())
    {
        return
        {
            "No relevant chunks were retrieved from the sample document corpus. Try resetting the demo corpus.",
            {}
        };
    }

    return
    {
        "AI generation is disabled in the public demo. Retrieval is running using precomputed embeddings.",
        std::move(results)
    };
}

std::string
RAGEngine::ask(
    const std::string& question,
    int k
)
{
    return askWithContexts(
        question,
        k
    ).answer;
}

void RAGEngine::loadDemoCorpus()
{
    db.clear();
    loadDemoDocuments(db);
}

void RAGEngine::clearDocuments()
{
    db.clear();
}

std::vector<DocItem>
RAGEngine::allDocuments()
{
    return db.all();
}

bool
RAGEngine::removeDocument(int id)
{
    return db.remove(id);
}

size_t
RAGEngine::documentCount()
{
    return db.size();
}

int
RAGEngine::documentDims() const
{
    return db.getDims();
}

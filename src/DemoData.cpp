#include "DemoData.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace
{

std::string toLowerTrim(const std::string& s)
{
    size_t start = 0;
    while (start < s.size() && std::isspace((unsigned char)s[start]))
        start++;

    size_t end = s.size();
    while (end > start && std::isspace((unsigned char)s[end - 1]))
        end--;

    std::string out;
    out.reserve(end - start);
    for (size_t i = start; i < end; i++)
        out += (char)std::tolower((unsigned char)s[i]);
    return out;
}

// Builds a deterministic 16D embedding from a base prototype and small per-item variation.
std::vector<float> makeVec16(
    const std::vector<float>& proto,
    int idx,
    float spread = 0.04f)
{
    std::vector<float> v = proto;
    for (int d = 0; d < 16; d++)
    {
        float wave = std::sin((float)(idx * 7 + d * 13) * 0.6180339f);
        v[d] = std::clamp(v[d] + wave * spread, 0.03f, 0.99f);
    }
    return v;
}

struct SeedSpec
{
    const char* text;
    const char* category;
    std::vector<float> proto;
};

} // namespace

void loadDemoData(VectorDB& db)
{
    // 6 semantic categories x 20 items = 120 curated 16D vectors.
    // Category prototypes occupy distinct primary subspaces with realistic cross-domain overlap.
    const std::vector<float> pCsAlgo   = {0.92f,0.90f,0.88f,0.85f, 0.22f,0.20f,0.16f,0.14f, 0.08f,0.08f,0.08f,0.08f, 0.10f,0.10f,0.10f,0.10f};
    const std::vector<float> pCsGraph  = {0.88f,0.93f,0.84f,0.89f, 0.28f,0.24f,0.18f,0.16f, 0.08f,0.08f,0.08f,0.08f, 0.12f,0.10f,0.10f,0.10f};
    const std::vector<float> pMathLin  = {0.20f,0.18f,0.14f,0.12f, 0.93f,0.90f,0.87f,0.84f, 0.08f,0.08f,0.08f,0.08f, 0.14f,0.12f,0.10f,0.10f};
    const std::vector<float> pMathProb = {0.24f,0.20f,0.16f,0.14f, 0.87f,0.92f,0.89f,0.86f, 0.08f,0.08f,0.08f,0.08f, 0.16f,0.14f,0.10f,0.10f};
    const std::vector<float> pFoodInd  = {0.08f,0.08f,0.08f,0.08f, 0.08f,0.08f,0.08f,0.08f, 0.94f,0.90f,0.87f,0.84f, 0.12f,0.10f,0.10f,0.10f};
    const std::vector<float> pFoodIta  = {0.08f,0.08f,0.08f,0.08f, 0.08f,0.08f,0.08f,0.08f, 0.86f,0.92f,0.90f,0.88f, 0.10f,0.12f,0.10f,0.10f};
    const std::vector<float> pSportFtb = {0.10f,0.10f,0.08f,0.08f, 0.10f,0.10f,0.10f,0.08f, 0.10f,0.10f,0.08f,0.08f, 0.94f,0.90f,0.86f,0.84f};
    const std::vector<float> pSportBsk = {0.10f,0.10f,0.08f,0.08f, 0.12f,0.10f,0.10f,0.08f, 0.08f,0.10f,0.08f,0.08f, 0.86f,0.93f,0.90f,0.87f};
    const std::vector<float> pScience  = {0.18f,0.16f,0.14f,0.12f, 0.56f,0.52f,0.48f,0.44f, 0.14f,0.12f,0.10f,0.10f, 0.52f,0.48f,0.44f,0.40f};
    const std::vector<float> pTech     = {0.62f,0.58f,0.54f,0.50f, 0.24f,0.22f,0.18f,0.16f, 0.46f,0.42f,0.38f,0.34f, 0.14f,0.12f,0.10f,0.10f};

    const std::vector<SeedSpec> items = {
        // CS & Algorithms (20)
        {"binary tree traversal (inorder, preorder, postorder)", "cs", pCsAlgo},
        {"binary search tree balanced lookup", "cs", pCsAlgo},
        {"dynamic programming memoization table", "cs", pCsAlgo},
        {"merge sort divide and conquer", "cs", pCsAlgo},
        {"quicksort in-place partitioning", "cs", pCsAlgo},
        {"heap priority queue extract-min", "cs", pCsAlgo},
        {"hash table open addressing collision", "cs", pCsAlgo},
        {"red-black tree rotation invariants", "cs", pCsAlgo},
        {"trie prefix search autocomplete", "cs", pCsAlgo},
        {"segment tree range sum query", "cs", pCsAlgo},
        {"dijkstra graph shortest path algorithm", "cs", pCsGraph},
        {"breadth-first search level traversal", "cs", pCsGraph},
        {"depth-first search cycle detection", "cs", pCsGraph},
        {"a-star heuristic pathfinding on grids", "cs", pCsGraph},
        {"topological sort directed acyclic graph", "cs", pCsGraph},
        {"kruskal minimum spanning tree union-find", "cs", pCsGraph},
        {"bellman-ford negative edge relaxation", "cs", pCsGraph},
        {"k-nearest neighbor search in metric space", "cs", pCsGraph},
        {"hnsw navigable small world graph index", "cs", pCsGraph},
        {"kd-tree spatial axis partitioning", "cs", pCsGraph},

        // Mathematics (20)
        {"linear algebra eigenvalues and eigenvectors", "math", pMathLin},
        {"singular value decomposition matrix factorization", "math", pMathLin},
        {"gaussian elimination row echelon form", "math", pMathLin},
        {"orthogonal projection onto vector subspace", "math", pMathLin},
        {"cosine similarity inner product norm", "math", pMathLin},
        {"euclidean l2 distance metric space", "math", pMathLin},
        {"manhattan l1 taxicab geometry", "math", pMathLin},
        {"principal component analysis variance axes", "math", pMathLin},
        {"jacobian matrix multivariable calculus", "math", pMathLin},
        {"gradient descent convex optimization", "math", pMathLin},
        {"probability bayes theorem conditional inference", "math", pMathProb},
        {"gaussian normal distribution standard deviation", "math", pMathProb},
        {"markov chain stationary transition matrix", "math", pMathProb},
        {"central limit theorem sample mean", "math", pMathProb},
        {"monte carlo stochastic sampling estimation", "math", pMathProb},
        {"poisson process rare event arrival", "math", pMathProb},
        {"shannon entropy information theory bits", "math", pMathProb},
        {"combinatorics binomial coefficients", "math", pMathProb},
        {"modular arithmetic prime factorization", "math", pMathProb},
        {"fourier transform frequency spectrum", "math", pMathLin},

        // Food (20)
        {"butter chicken spiced tomato curry", "food", pFoodInd},
        {"masala dosa fermented rice crepe", "food", pFoodInd},
        {"hyderabadi biryani saffron basmati rice", "food", pFoodInd},
        {"paneer tikka tandoori grilled cottage cheese", "food", pFoodInd},
        {"chole bhature spiced chickpea curry", "food", pFoodInd},
        {"palak paneer spinach garlic gravy", "food", pFoodInd},
        {"rogan josh kashmiri braised lamb", "food", pFoodInd},
        {"samosa crispy potato pea pastry", "food", pFoodInd},
        {"dal makhani slow-cooked black lentils", "food", pFoodInd},
        {"garlic naan clay oven flatbread", "food", pFoodInd},
        {"neapolitan margherita wood-fired pizza", "food", pFoodIta},
        {"cacio e pepe pecorino black pepper pasta", "food", pFoodIta},
        {"risotto alla milanese saffron arborio", "food", pFoodIta},
        {"tonkotsu ramen rich pork bone broth", "food", pFoodIta},
        {"salmon nigiri seasoned sushi rice", "food", pFoodIta},
        {"tiramisu espresso mascarpone dessert", "food", pFoodIta},
        {"sourdough artisan crusty bread loaf", "food", pFoodIta},
        {"french butter croissant laminated pastry", "food", pFoodIta},
        {"street tacos al pastor pineapple cilantro", "food", pFoodIta},
        {"pad thai tamarind rice noodles", "food", pFoodIta},

        // Sports (20)
        {"football striker curling free kick goal", "sports", pSportFtb},
        {"soccer midfield tiki-taka passing triangle", "sports", pSportFtb},
        {"goalkeeper penalty shootout reflex save", "sports", pSportFtb},
        {"champions league knockout football match", "sports", pSportFtb},
        {"world cup international football tournament", "sports", pSportFtb},
        {"offside trap defensive line coordination", "sports", pSportFtb},
        {"corner kick header inside penalty box", "sports", pSportFtb},
        {"wingback overlapping sprint counterattack", "sports", pSportFtb},
        {"premier league football matchday tactics", "sports", pSportFtb},
        {"var offside review football officiating", "sports", pSportFtb},
        {"basketball three-point perimeter shooter", "sports", pSportBsk},
        {"pick and roll basketball offense play", "sports", pSportBsk},
        {"slam dunk fast break transition", "sports", pSportBsk},
        {"nba playoff overtime buzzer beater", "sports", pSportBsk},
        {"rebound box-out paint defense", "sports", pSportBsk},
        {"tennis grand slam topspin forehand", "sports", pSportBsk},
        {"badminton smash net drop rally", "sports", pSportBsk},
        {"olympic 100m sprint track finals", "sports", pSportBsk},
        {"swimming butterfly stroke lap split", "sports", pSportBsk},
        {"chess endgame king pawn opposition", "sports", pSportBsk},

        // Science (20)
        {"quantum mechanics wave-particle duality", "science", pScience},
        {"general relativity spacetime curvature", "science", pScience},
        {"thermodynamics entropy heat transfer", "science", pScience},
        {"electromagnetism maxwell field equations", "science", pScience},
        {"crispr gene editing dna double helix", "science", pScience},
        {"cellular respiration atp mitochondria", "science", pScience},
        {"photosynthesis chloroplast light reaction", "science", pScience},
        {"neuroscience synaptic plasticity neurons", "science", pScience},
        {"organic chemistry covalent carbon bonds", "science", pScience},
        {"periodic table valence electron shells", "science", pScience},
        {"astrophysics exoplanet transit spectroscopy", "science", pScience},
        {"black hole event horizon hawking radiation", "science", pScience},
        {"plate tectonics subduction seismic waves", "science", pScience},
        {"climate atmospheric carbon cycle", "science", pScience},
        {"evolutionary biology natural selection", "science", pScience},
        {"immunology antibody antigen binding", "science", pScience},
        {"nuclear fusion plasma confinement", "science", pScience},
        {"optics laser interferometry diffraction", "science", pScience},
        {"microbiology bacteriophage viral replication", "science", pScience},
        {"superconductivity zero electrical resistance", "science", pScience},

        // Technology (20)
        {"vector database approximate nearest neighbor index", "tech", pTech},
        {"semantic similarity search dense embeddings", "tech", pTech},
        {"retrieval-augmented generation context grounding", "tech", pTech},
        {"transformer self-attention neural network", "tech", pTech},
        {"distributed consensus raft log replication", "tech", pTech},
        {"b-tree storage engine disk page cache", "tech", pTech},
        {"lsm-tree write-ahead log compaction", "tech", pTech},
        {"http rest api microservice gateway", "tech", pTech},
        {"container orchestration kubernetes scheduling", "tech", pTech},
        {"gpu parallel tensor matrix multiplication", "tech", pTech},
        {"document chunking sliding word overlap", "tech", pTech},
        {"hybrid keyword and dense vector retrieval", "tech", pTech},
        {"quantization int8 embedding compression", "tech", pTech},
        {"zero-copy memory mapped file index", "tech", pTech},
        {"webassembly browser client compute", "tech", pTech},
        {"tls encrypted network socket transport", "tech", pTech},
        {"load balancer consistent hashing ring", "tech", pTech},
        {"observability distributed trace latency", "tech", pTech},
        {"streaming token generation llm inference", "tech", pTech},
        {"graph database adjacency list traversal", "tech", pTech}
    };

    for (size_t i = 0; i < items.size(); i++)
    {
        db.insert(
            items[i].text,
            items[i].category,
            makeVec16(items[i].proto, (int)i + 1)
        );
    }
}

void loadDemoDocuments(DocumentDB& docDb)
{
    const std::vector<float> pVecDb  = {0.82f,0.78f,0.72f,0.68f, 0.24f,0.22f,0.18f,0.16f, 0.44f,0.40f,0.36f,0.32f, 0.12f,0.10f,0.10f,0.10f};
    const std::vector<float> pHnsw   = {0.90f,0.92f,0.86f,0.88f, 0.26f,0.24f,0.18f,0.16f, 0.12f,0.12f,0.10f,0.10f, 0.10f,0.10f,0.10f,0.10f};
    const std::vector<float> pKd     = {0.86f,0.82f,0.88f,0.80f, 0.34f,0.30f,0.26f,0.22f, 0.10f,0.10f,0.10f,0.10f, 0.10f,0.10f,0.10f,0.10f};
    const std::vector<float> pBrute  = {0.80f,0.76f,0.74f,0.78f, 0.22f,0.20f,0.18f,0.16f, 0.10f,0.10f,0.10f,0.10f, 0.12f,0.10f,0.10f,0.10f};
    const std::vector<float> pMetric = {0.22f,0.20f,0.16f,0.14f, 0.92f,0.90f,0.88f,0.84f, 0.10f,0.10f,0.10f,0.10f, 0.12f,0.10f,0.10f,0.10f};
    const std::vector<float> pEmb    = {0.64f,0.60f,0.56f,0.52f, 0.34f,0.30f,0.26f,0.22f, 0.46f,0.42f,0.38f,0.34f, 0.12f,0.10f,0.10f,0.10f};
    const std::vector<float> pRag    = {0.60f,0.56f,0.54f,0.50f, 0.22f,0.20f,0.18f,0.16f, 0.50f,0.46f,0.42f,0.38f, 0.14f,0.12f,0.10f,0.10f};

    docDb.insert(
        "Vector Databases [chunk 1]",
        "A vector database indexes high-dimensional numerical embeddings so that semantically similar items can be retrieved via nearest-neighbor search rather than exact keyword matching. In VectorLab, each item stores metadata, a category label, and a float vector across synchronized index structures.",
        makeVec16(pVecDb, 1, 0.02f)
    );

    docDb.insert(
        "HNSW Index [chunk 1]",
        "Hierarchical Navigable Small World (HNSW) builds a multi-layer proximity graph. Upper layers contain sparse long-range links for fast greedy routing, while layer 0 holds dense local connections for high-recall beam search controlled by ef_build and ef_search.",
        makeVec16(pHnsw, 2, 0.02f)
    );

    docDb.insert(
        "HNSW Index [chunk 2]",
        "In VectorDB, HNSW is configured with M=16 neighbors per upper layer, M0=32 at layer 0, ef_build=200 during insertion, and ef_search=50 during k-NN queries. Deletions remove incoming edges and update the entry point if the top-layer node is removed.",
        makeVec16(pHnsw, 3, 0.02f)
    );

    docDb.insert(
        "KD-Tree Search [chunk 1]",
        "A KD-Tree recursively partitions k-dimensional space by cycling through coordinate axes (depth % dims). During k-NN search, it descends the closer branch first and prunes the farther branch when the axis hyperplane distance exceeds the current k-th best distance.",
        makeVec16(pKd, 4, 0.02f)
    );

    docDb.insert(
        "Brute-Force Search [chunk 1]",
        "Brute-Force k-NN evaluates the exact distance between the query vector and every stored vector in O(N * d) time, sorting the results to guarantee 100% recall. On small datasets, linear cache-friendly scans can rival or beat graph indexes in latency.",
        makeVec16(pBrute, 5, 0.02f)
    );

    docDb.insert(
        "Distance Metrics [chunk 1]",
        "VectorDB supports three distance metrics: Cosine distance (1 - cosine similarity, invariant to vector magnitude), Euclidean L2 distance (straight-line geometric distance), and Manhattan L1 distance (sum of absolute coordinate differences).",
        makeVec16(pMetric, 6, 0.02f)
    );

    docDb.insert(
        "Embeddings [chunk 1]",
        "Embeddings map text, images, or entities into dense vectors where semantic similarity corresponds to geometric proximity. In Full Mode, VectorLab calls Ollama's nomic-embed-text model; in Demo Mode, curated 16D embeddings represent semantic clusters.",
        makeVec16(pEmb, 7, 0.02f)
    );

    docDb.insert(
        "RAG Pipeline [chunk 1]",
        "Retrieval-Augmented Generation (RAG) splits documents into overlapping word chunks (200 words with 30-word overlap), retrieves the closest chunks within a cosine relevance threshold (maxDist=0.50), and grounds answers strictly in the retrieved context.",
        makeVec16(pRag, 8, 0.02f)
    );
}

const std::vector<DemoPresetQuery>& getDemoPresets()
{
    static const std::vector<DemoPresetQuery> presets = {
        // Vector Search presets
        {"Binary tree traversal", "cs", "vector", {0.92f,0.90f,0.88f,0.85f, 0.22f,0.20f,0.16f,0.14f, 0.08f,0.08f,0.08f,0.08f, 0.10f,0.10f,0.10f,0.10f}},
        {"Graph shortest path", "cs", "vector", {0.88f,0.93f,0.84f,0.89f, 0.28f,0.24f,0.18f,0.16f, 0.08f,0.08f,0.08f,0.08f, 0.12f,0.10f,0.10f,0.10f}},
        {"Nearest neighbor search", "cs", "vector", {0.87f,0.91f,0.85f,0.88f, 0.27f,0.23f,0.18f,0.15f, 0.09f,0.09f,0.08f,0.08f, 0.11f,0.10f,0.10f,0.10f}},
        {"Linear algebra", "math", "vector", {0.20f,0.18f,0.14f,0.12f, 0.93f,0.90f,0.87f,0.84f, 0.08f,0.08f,0.08f,0.08f, 0.14f,0.12f,0.10f,0.10f}},
        {"Probability", "math", "vector", {0.24f,0.20f,0.16f,0.14f, 0.87f,0.92f,0.89f,0.86f, 0.08f,0.08f,0.08f,0.08f, 0.16f,0.14f,0.10f,0.10f}},
        {"Football players", "sports", "vector", {0.10f,0.10f,0.08f,0.08f, 0.10f,0.10f,0.10f,0.08f, 0.10f,0.10f,0.08f,0.08f, 0.94f,0.90f,0.86f,0.84f}},
        {"Basketball", "sports", "vector", {0.10f,0.10f,0.08f,0.08f, 0.12f,0.10f,0.10f,0.08f, 0.08f,0.10f,0.08f,0.08f, 0.86f,0.93f,0.90f,0.87f}},
        {"Indian cuisine", "food", "vector", {0.08f,0.08f,0.08f,0.08f, 0.08f,0.08f,0.08f,0.08f, 0.94f,0.90f,0.87f,0.84f, 0.12f,0.10f,0.10f,0.10f}},
        {"Similarity search", "tech", "vector", {0.62f,0.58f,0.54f,0.50f, 0.24f,0.22f,0.18f,0.16f, 0.46f,0.42f,0.38f,0.34f, 0.14f,0.12f,0.10f,0.10f}},
        {"Document retrieval", "tech", "vector", {0.61f,0.57f,0.53f,0.49f, 0.23f,0.21f,0.18f,0.16f, 0.47f,0.43f,0.39f,0.35f, 0.14f,0.12f,0.10f,0.10f}},
        {"Quantum physics", "science", "vector", {0.18f,0.16f,0.14f,0.12f, 0.56f,0.52f,0.48f,0.44f, 0.14f,0.12f,0.10f,0.10f, 0.52f,0.48f,0.44f,0.40f}},

        // Document Retrieval presets
        {"How does HNSW work?", "doc", "doc", {0.90f,0.92f,0.86f,0.88f, 0.26f,0.24f,0.18f,0.16f, 0.12f,0.12f,0.10f,0.10f, 0.10f,0.10f,0.10f,0.10f}},
        {"What is a KD-Tree?", "doc", "doc", {0.86f,0.82f,0.88f,0.80f, 0.34f,0.30f,0.26f,0.22f, 0.10f,0.10f,0.10f,0.10f, 0.10f,0.10f,0.10f,0.10f}},
        {"When to use brute-force search?", "doc", "doc", {0.80f,0.76f,0.74f,0.78f, 0.22f,0.20f,0.18f,0.16f, 0.10f,0.10f,0.10f,0.10f, 0.12f,0.10f,0.10f,0.10f}},
        {"Compare distance metrics", "doc", "doc", {0.22f,0.20f,0.16f,0.14f, 0.92f,0.90f,0.88f,0.84f, 0.10f,0.10f,0.10f,0.10f, 0.12f,0.10f,0.10f,0.10f}},
        {"How do embeddings work?", "doc", "doc", {0.64f,0.60f,0.56f,0.52f, 0.34f,0.30f,0.26f,0.22f, 0.46f,0.42f,0.38f,0.34f, 0.12f,0.10f,0.10f,0.10f}},
        {"What is RAG?", "doc", "doc", {0.60f,0.56f,0.54f,0.50f, 0.22f,0.20f,0.18f,0.16f, 0.50f,0.46f,0.42f,0.38f, 0.14f,0.12f,0.10f,0.10f}},
        {"What is a vector database?", "doc", "doc", {0.82f,0.78f,0.72f,0.68f, 0.24f,0.22f,0.18f,0.16f, 0.44f,0.40f,0.36f,0.32f, 0.12f,0.10f,0.10f,0.10f}}
    };
    return presets;
}

std::vector<float> findPresetEmbedding(
    const std::string& query,
    const std::string& kind)
{
    const std::string q = toLowerTrim(query);
    if (q.empty())
        return {};

    for (const auto& p : getDemoPresets())
    {
        if (!kind.empty() && p.kind != kind)
            continue;
        if (toLowerTrim(p.query) == q)
            return p.emb;
    }

    return {};
}

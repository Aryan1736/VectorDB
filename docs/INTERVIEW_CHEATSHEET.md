# VectorDB Last-Minute Interview Cheatsheet
*A 15-Minute Rapid Revision Guide for C++, Systems, and Database Engineering Interviews*

---

## 1. Project Pitch

### One-Line Problem Solved
> **VectorDB** solves the inability of relational B-trees to perform sub-linear similarity search on high-dimensional unstructured data embeddings by implementing an in-memory vector database with exact, spatial, and proximity-graph indexes coupled with a local RAG pipeline in C++17.

### 30-Second Elevator Pitch
> *"I built VectorDB, an in-memory vector database and local RAG engine from scratch in C++17. It implements three search architectures: an exact Brute Force baseline, a spatial KD-Tree, and a multi-layer Hierarchical Navigable Small World (HNSW) graph index. The engine maintains thread-safe multi-index synchronization, exposes 14 REST endpoints using `cpp-httplib`, and interfaces with local Ollama models (`nomic-embed-text` and `llama3.2`) for document chunking, 768D embedding indexing, and contextual question answering. It also features a zero-dependency web frontend with 2D PCA projection computed in JavaScript via power iteration."*

### 2-Minute Technical Pitch
> *"Traditional databases index scalar values where total ordering ($\le$) exists. High-dimensional embeddings lack total ordering, making B-trees useless and forcing $O(N)$ full table scans. To study how modern vector engines like Milvus or Pinecone solve this, I built VectorDB in C++17.
>
> The system implements three distinct search algorithms to evaluate fundamental trade-offs:
> 1. **Brute Force**: Exact linear scan serving as the 100% recall ground-truth baseline.
> 2. **KD-Tree**: Spatial binary tree that cycles split axes and prunes subtrees using hyperplane bounds. It demonstrates the *curse of dimensionality*—pruning works in 2D/3D, but collapses in high dimensions ($d \ge 16$).
> 3. **HNSW**: Hierarchical Navigable Small World graph that adapts the 1D skip-list principle to metric space, using upper-layer greedy descent and Layer-0 beam search to achieve logarithmic $O(\log N)$ query times even in 768 dimensions.
>
> All writes synchronize across a master hash store and the three indexes under a `std::mutex`. On top of the vector core, I built a local RAG engine: documents are split using a sliding-window word chunker (200 words, 30 overlap), converted to 768D vectors via Ollama's `nomic-embed-text`, indexed in a dedicated `DocumentDB` HNSW store, and retrieved to construct prompts for `llama3.2`. The whole engine runs behind a multithreaded REST server with an interactive frontend."*

### Tech Stack Matrix
| Technology | Layer | Purpose in Project |
| :--- | :--- | :--- |
| **C++17** | Core Engine | Index data structures, memory layout, math kernels, and concurrency. |
| **`cpp-httplib`** | Web Server / HTTP | Header-only multithreaded HTTP server and outbound client for Ollama. |
| **STL Containers** | Data Structures | `unordered_map` (master store/graph), `vector` (embeddings), `priority_queue` (heaps). |
| **Ollama** | AI Inference | Local daemon on `:11434` running `nomic-embed-text` (768D) & `llama3.2`. |
| **HTML5 / Canvas / JS**| Frontend Dashboard | Zero-dependency SPA: 2D PCA projection, animated canvas, HNSW layer inspection. |

---

## 2. Architecture at a Glance

### Compact Mermaid Architecture
```mermaid
graph TD
    Client["Browser UI (index.html)"] -->|HTTP :8080| Server["Server (cpp-httplib)"]
    
    subgraph DemoStore ["16D Demo Space (VectorDB)"]
        VDB["VectorDB (std::mutex mu)"]
        VStore[("store: unordered_map<int, VectorItem>")]
        BF1["BruteForce (O(N) exact)"]
        KDT["KDTree (Spatial partition)"]
        HNSW1["HNSW (Cosine graph)"]
        VDB --> VStore & BF1 & KDT & HNSW1
    end

    subgraph RAGStore ["768D Knowledge Space (RAGEngine)"]
        RAG["RAGEngine"]
        Chunker["Chunker (200w / 30w overlap)"]
        DocDB["DocumentDB (std::mutex mu)"]
        DStore[("store: unordered_map<int, DocItem>")]
        HNSW2["HNSW (Cosine graph)"]
        RAG --> Chunker & DocDB
        DocDB --> DStore & HNSW2
    end

    subgraph LocalAI ["Local Ollama Daemon (:11434)"]
        OllamaCli["OllamaClient"]
        OllamaDaemon["Ollama Daemon"]
        OllamaCli -->|POST /api/embeddings| OllamaDaemon
        OllamaCli -->|POST /api/generate| OllamaDaemon
    end

    Server -->|Vector CRUD / Search| VDB
    Server -->|Doc Ingest / Ask AI| RAG
    RAG --> OllamaCli
```

### Complete End-to-End Query Flows

#### 1. Interactive Vector Search Flow (`GET /search`)
$$\text{Browser} \xrightarrow[\text{params: } v, k, \text{metric}, \text{algo}]{\text{HTTP GET}} \text{Server.cpp} \xrightarrow{\text{validate } d=16} \text{VectorDB::search}$$
$$\xrightarrow{\text{acquire } \mu} \begin{cases} \text{BruteForce::knn} & \to \text{Full scan } O(N \cdot d) + \text{sort} \\ \text{KDTree::knn} & \to \text{Recursive tree traversal + hyperplane pruning} \\ \text{HNSW::knn} & \to \text{Greedy upper descent } (ef=1) + \text{Layer-0 beam search } (ef=50) \end{cases}$$
$$\xrightarrow{\text{map IDs to store}} \text{SearchResult} \xrightarrow{\text{release } \mu} \text{JSON response with } \mu\text{s latency + hits}$$

#### 2. End-to-End RAG Flow (`POST /doc/ask`)
$$\text{User Question} \xrightarrow{\text{HTTP POST}} \text{Server.cpp} \to \text{RAGEngine::ask}$$
$$\xrightarrow{\text{HTTP :11434}} \text{Ollama /api/embeddings } (\text{nomic-embed-text}) \to \mathbf{q} \in \mathbb{R}^{768}$$
$$\xrightarrow{\text{query}} \text{DocumentDB::search} \to \text{HNSW::knn } (k=3, ef=50, \text{cosine}) \to \text{Top-3 } \text{DocItem chunks}$$
$$\xrightarrow{\text{prompt template}} \text{"Answer using context:\n\nContext:\n" } + \sum \text{chunk.text} + \text{"\n\nQuestion:\n" } + q$$
$$\xrightarrow{\text{HTTP :11434}} \text{Ollama /api/generate } (\text{llama3.2}, \text{stream=false}) \to \text{Answer string}$$
$$\xrightarrow{\text{Server.cpp}} \text{JSON } \{\text{answer}, \text{model}, \text{contexts}\} \to \text{Browser rendered with typewriter effect}$$

---

## 3. Important Files and Methods

| Class / File | Key Methods | What It Does | Interview Detail to Remember |
| :--- | :--- | :--- | :--- |
| **`VectorDB`**<br>[`VectorDB.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/VectorDB.hpp)<br>[`VectorDB.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/VectorDB.cpp) | `insert()`<br>`remove()`<br>`search()`<br>`benchmark()` | Synchronizes master hash map and 3 indexes under a `std::mutex`. | **Gotcha**: `HNSW` is hardcoded to `cosine` in constructor; query `metric` parameter is ignored for HNSW! `remove()` rebuilds entire `KDTree`. |
| **`DocumentDB`**<br>[`DocumentDB.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/DocumentDB.hpp)<br>[`DocumentDB.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/DocumentDB.cpp) | `insert()`<br>`search()`<br>`remove()` | In-memory chunk store; indexes 768D embeddings in HNSW. | Dimensionality locks dynamically on first insert (`dims = emb.size()`). `maxDist = 0.7f` parameter in header is completely unused in `.cpp`. |
| **`HNSW`**<br>[`HNSW.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/HNSW.hpp)<br>[`HNSW.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/HNSW.cpp) | `randLevel()`<br>`searchLayer()`<br>`selectNbrs()`<br>`insert()`<br>`knn()`<br>`remove()` | Multi-layer proximity graph index for approximate nearest neighbors. | Uses **Simple Heuristic** (closest $M$ neighbors), not Algorithm 4 from paper. `randLevel()` uses $-\ln(U) \cdot m_L$. Deletion scrubs edges but does not repair bridges. |
| **`KDTree`**<br>[`KDTree.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/KDTree.hpp)<br>[`KDTree.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/KDTree.cpp) | `ins()`<br>`knn()`<br>`destroy()`<br>`rebuild()` | Space-partitioning binary tree with cycling coordinate axes. | **Online BST insertion** (not median-balanced). Pruning rule: $|diff| < \text{heap.top()}$. Destructor frees memory recursively via post-order `destroy()`. |
| **`BruteForce`**<br>[`BruteForce.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/BruteForce.hpp)<br>[`BruteForce.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/BruteForce.cpp) | `insert()`<br>`knn()`<br>`remove()` | Exact baseline storing items in a flat `std::vector<VectorItem>`. | `knn()` evaluates all $N$ items, then calls `std::sort()` ($O(N \log N)$), then resizes to $k$. Remove uses `std::remove_if`. |
| **`Distance`**<br>[`Distance.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/Distance.hpp)<br>[`Distance.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/Distance.cpp) | `cosine()`<br>`euclidean()`<br>`manhattan()`<br>`getDistFn()` | Pure distance metric functions and string factory. | Cosine returns distance $1.0 - \text{sim} \in [0, 2]$. Guards zero-vector norm $< 10^{-9}$ by returning `1.0f` to prevent `NaN`. |
| **`OllamaClient`**<br>[`OllamaClient.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/OllamaClient.hpp)<br>[`OllamaClient.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/OllamaClient.cpp) | `isAvailable()`<br>`embed()`<br>`generate()` | Outbound HTTP client calling local Ollama daemon on `:11434`. | Timeouts: 2s connect, 30s embed read, 180s generate read. Uses manual substring JSON parser without external libraries. |
| **`RAGEngine`**<br>[`RAGEngine.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/RAGEngine.hpp)<br>[`RAGEngine.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/RAGEngine.cpp) | `addDocument()`<br>`retrieve()`<br>`ask()` | Coordinates text chunking, embedding, retrieval, and LLM prompting. | `addDocument()` titles chunks as `title + " [chunk X]"`. `ask()` formats prompt context. |
| **`Chunker`**<br>[`Chunker.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/Chunker.hpp)<br>[`Chunker.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/Chunker.cpp) | `chunkText()` | Word-level sliding window tokenizer. | Default: 200 words, 30 words overlap. Step size = $200 - 30 = 170$ words. If text $\le 200$ words, returns original text. |
| **`Server`**<br>[`Server.hpp`](file:///d:/Coding/C++/Projects/VectorDB/include/Server.hpp)<br>[`Server.cpp`](file:///d:/Coding/C++/Projects/VectorDB/src/Server.cpp) | `start()` | Binds 14 REST routes, sets CORS, handles JSON serialization. | Uses multithreaded `httplib::Server`. `POST /doc/ask` contains a duplicate retrieval call to populate UI contexts. |

---

## 4. Algorithms and Data Structures

### 1. Brute Force (Linear Scan)
- **Core Idea**: Exhaustively compares the query vector against every vector in memory and sorts results.
- **Search Complexity**: $O(N \cdot d + N \log N)$ (distance calculation + full sort).
- **Construction**: $O(1)$ amortized (`push_back`).
- **Precision**: 100% exact ground truth.
- **Why Included**: Invaluable baseline for measuring approximate search recall and performance crossover points.

### 2. KD-Tree (Spatial Binary Partitioning)
- **Core Idea**: Recursively bisects space along orthogonal hyperplanes cycling through axes (`depth % dims`). Prunes subtrees when orthogonal distance to split plane exceeds current $k$-th best distance.
- **Search Complexity**: Low $d$: $O(\log N)$ average. High $d$ ($d \ge 16$): collapses to $O(N \cdot d)$ with pointer-chasing overhead.
- **Construction**: $O(N \log N)$ if balanced; this implementation is an online BST: $O(N \cdot \text{depth})$, worst case $O(N^2)$.
- **Precision**: Exact.
- **Why Included**: Demonstrates the *curse of dimensionality*—proves why spatial trees fail on high-dimensional embeddings.

### 3. HNSW (Hierarchical Navigable Small World Graph)
- **Core Idea**: Multi-layer geometric proximity graph. Upper layers act as express lanes (sparse, long-range links); Layer 0 acts as a dense local graph. Traversal uses greedy descent across upper layers, switching to beam search on Layer 0.
- **Search Complexity**: $O(\log N)$ average even in 768 dimensions.
- **Construction Complexity**: $O(N \log N \cdot efConstruction)$.
- **Precision**: Approximate ($95\text{--}99\%$ recall depending on $ef$).
- **Why Included**: The state-of-the-art index structure for production vector search.

### Algorithmic Comparison Matrix
| Characteristic | Brute Force | KD-Tree | HNSW |
| :--- | :--- | :--- | :--- |
| **Search Paradigm** | Exact linear scan | Exact spatial binary tree | Approximate proximity graph |
| **Query Time ($d \le 4$)** | $O(N \cdot d)$ | $O(\log N)$ | $O(\log N)$ |
| **Query Time ($d \ge 16$)**| $O(N \cdot d)$ | $O(N \cdot d)$ *(Degrades!)* | $O(\log N)$ *(Scales!)* |
| **Index Build Time** | $O(1)$ amortized | $O(N \log N)$ average | $O(N \log N \cdot efConstruction)$ |
| **Memory Overhead** | 0% (raw array only) | Low (2 pointers/node) | High ($M \times \text{layers}$ neighbor IDs) |
| **Recall Guarantee** | 100% exact | 100% exact | Approximate ($95\text{--}99\%$) |
| **Dynamic Metric Switch**| Yes (`DistFn` param) | Yes (`DistFn` param) | **No** (Hardcoded to Cosine) |
| **Deletion Cost** | $O(N)$ (`remove_if`) | $O(N \log N)$ (Full rebuild) | $O(\|V\| \cdot \text{layers})$ (Edge scrub, no repair) |

---

## 5. HNSW — Must-Know Details

### Core Mechanics
1. **Multi-Layer Skip-List Graph**: Nodes exist on multiple layers. Layer 0 contains all nodes. Layer $l$ contains an exponentially smaller fraction of nodes.
2. **Random Level Generation**:
   $$\text{lvl} = \lfloor -\ln(U) \cdot m_L \rfloor, \quad U \sim \text{Uniform}(0, 1), \quad m_L = \frac{1}{\ln(M)}$$
   Probability of reaching level $l$ decays as $(1/M)^l$.
3. **Greedy Descent (Upper Layers)**: Runs `searchLayer(q, ep, ef=1, lc)`. At current node, evaluate all neighbors. If any neighbor is closer to query, hop to it. When local minimum is reached, drop down one layer.
4. **Beam Search (Layer 0)**: Runs `searchLayer(q, ep, ef=std::max(ef, k), 0)`. Uses a min-heap (`cands`) to explore closest unvisited candidates and a max-heap (`found`) of size $\le ef$ tracking the best nodes discovered. Terminates when closest candidate in `cands` is farther than worst in `found`.
5. **Neighbor Selection**:
   - *This Code*: **Simple Heuristic** (`selectNbrs`)—takes the closest $\max M$ candidates.
   - *Original Paper (Algorithm 4)*: **Diverse Heuristic**—rejects candidate $e$ if $dist(e, \text{selected}) < dist(e, q)$, ensuring angular diversity.
6. **Hyperparameters in Code**:
   - $M = 16$: Max outgoing edges per node on layers $> 0$.
   - $M_0 = 32$ ($2 \cdot M$): Max outgoing edges on Layer 0.
   - $efConstruction = 200$: Dynamic candidate pool size during insertion.
   - $ef = 50$: Dynamic candidate pool size during query search.
7. **Deletion Mechanics**: Iterates over all graph nodes, scrubs deleted ID from adjacency lists, and if the entry point was deleted, scans remaining nodes for the one with maximum `maxLyr`. Does **not** perform local edge repair.

### Short Interview Explanation of HNSW
> *"HNSW adapts the 1D skip-list to high-dimensional metric space. It builds a hierarchy of proximity graphs where upper layers contain sparse long-range links and Layer 0 contains dense local links. A query starts at the top entry point, executes greedy hops ($ef=1$) to zoom into the general neighborhood, and drops down layer by layer. On Layer 0, it expands into a beam search ($ef=50$) using min- and max-heaps to find the top-$k$ nearest neighbors in logarithmic $O(\log N)$ time."*

### 5 Likely HNSW Follow-Up Questions
1. *Q: How does increasing $ef$ affect search?*  
   **A**: Increases search recall by exploring more candidate paths, but increases query latency linearly.
2. *Q: Why is $M_0$ set to $2 \cdot M$?*  
   **A**: Layer 0 handles the final high-precision nearest neighbor phase; doubling connectivity improves clustering accuracy where it matters most.
3. *Q: Why does your code use the simple neighbor heuristic instead of Algorithm 4?*  
   **A**: For implementation simplicity and clarity. Algorithm 4 adds diversity checks that prune redundant triangles, which helps in very high dimensions but adds construction overhead.
4. *Q: What happens if an HNSW graph becomes disconnected due to deletions?*  
   **A**: Query recall will drop because greedy descent cannot cross severed components. A production system must implement bridge repair or periodic re-indexing.
5. *Q: Can HNSW guarantee finding the true nearest neighbor?*  
   **A**: No. It is an approximate algorithm. It can terminate in a local minimum if all neighbors of the current beam are farther than the query.

---

## 6. Vector Mathematics

### Metric Formulas and Code Conventions

```
1. Cosine Distance:       D = 1.0 - (a · b) / (||a|| * ||b||)       Range: [0.0, 2.0]
2. Euclidean Distance:    D = sqrt( Σ (ai - bi)² )                  Range: [0.0, ∞)
3. Manhattan Distance:    D = Σ |ai - bi|                           Range: [0.0, ∞)
```

- **Sorting Invariant**: In all metrics, **lower distance is always a better match**. Results are sorted ascending.
- **Cosine Semantics**:
  - $D = 0.0 \implies$ Identical angle ($\theta = 0^\circ$).
  - $D = 1.0 \implies$ Orthogonal / Unrelated ($\theta = 90^\circ$).
  - $D = 2.0 \implies$ Diametrically opposite ($\theta = 180^\circ$).
- **Zero Vector Protection** ([`Distance.cpp:L15`](file:///d:/Coding/C++/Projects/VectorDB/src/Distance.cpp#L15)):
  ```cpp
  if (na < 1e-9f || nb < 1e-9f) return 1.0f; // Return orthogonal to prevent NaN
  ```
- **Unit Normalization Invariant**: If $\|a\| = \|b\| = 1.0$, then $D_{L2} = \sqrt{2 \cdot D_{\text{Cosine}}}$. Euclidean and Cosine distances produce identical top-$k$ rankings.
- **Recall@k Formula**:
  $$\text{Recall}@k = \frac{|\text{Top-}k_{\text{HNSW}} \cap \text{Top-}k_{\text{BruteForce}}|}{k}$$

---

## 7. RAG and Ollama

### Ingestion, Retrieval & Generation
1. **Chunking**: Text is split by `Chunker::chunkText` into 200-word blocks with 30-word overlap ($step = 170$ words).
2. **Embedding Generation**: Chunks sent via HTTP `POST /api/embeddings` to Ollama (`nomic-embed-text`) $\to$ returns 768 floats.
3. **Indexing**: Chunks stored in `DocumentDB` (HNSW index with Cosine distance).
4. **Retrieval**: User question is embedded with `nomic-embed-text`, then queried against `DocumentDB`'s HNSW index ($k=3$).
5. **Prompt Assembly**: Retrieved chunks concatenated under `"Context:\n"`, followed by `"Question:\n"` and `"Answer:"`.
6. **LLM Generation**: Prompt sent via HTTP `POST /api/generate` to Ollama (`llama3.2`, `stream: false`) $\to$ returns text answer.

### 60-Second RAG Explanation
> *"Our RAG pipeline bridges C++ indexing with local generative AI. When a document is ingested, it is segmented into 200-word chunks with a 30-word sliding overlap so facts aren't lost across chunk boundaries. Each chunk is passed over HTTP to Ollama's `nomic-embed-text` model, generating a 768-dimensional dense vector stored in our `DocumentDB` HNSW graph. When a user asks a question, we embed the query using the exact same model, retrieve the top 3 nearest chunks via cosine distance, inject them into a structured prompt, and send the prompt to Ollama's `llama3.2` model to synthesize a grounded, hallucination-resistant answer."*

### Limitations & Failure Modes
- **Out-of-Domain Questions**: If a question has no relevant chunks in `DocumentDB`, HNSW still returns the closest 3 chunks (even with high distance). The LLM may hallucinate.
- **Unused Distance Threshold**: `DocumentDB::search` declares `maxDist = 0.7f`, but the code never filters by it.
- **Duplicate Retrieval Call**: In `Server.cpp:L1044`, `rag.retrieve()` is called twice per question (once inside `rag.ask()`, once for JSON context output).
- **Service Dependency**: If Ollama daemon is offline, embeddings return empty `{}` and `Server.cpp` returns HTTP 503.

---

## 8. APIs and Important Technical Details

### Implemented REST API Endpoints (14 Routes)
| Method | Route | Parameters / Body | Purpose |
| :--- | :--- | :--- | :--- |
| `OPTIONS`| `.*` | None | CORS preflight handling (returns 204). |
| `GET` | `/` | None | Serves `index.html`. |
| `GET` | `/status` | None | Checks Ollama availability, model names, doc count. |
| `GET` | `/stats` | None | Returns total vector and document counts. |
| `GET` | `/items` | None | Returns all 16D demo vectors and categories. |
| `POST` | `/insert` | Body: `metadata`, `category`, `embedding` (16D) | Inserts vector into `VectorDB` (updates store + 3 indexes). |
| `DELETE`| `/delete/:id` | URL path: `:id` | Deletes vector from `VectorDB` (rebuilds KD-Tree). |
| `GET` | `/search` | Query: `v` (16D), `k`, `metric`, `algo` | Searches 16D vectors; returns hits and latency. |
| `GET` | `/benchmark`| Query: `v` (16D), `k`, `metric` | Benchmarks Brute Force, KD-Tree, and HNSW simultaneously. |
| `GET` | `/hnsw-info`| None | Returns HNSW top layer, node counts, and edge lists. |
| `POST` | `/doc/insert`| Body: `title`, `text` | Chunks text, embeds via Ollama, inserts into `DocumentDB`. |
| `GET` | `/doc/list` | None | Returns all document chunks with text preview. |
| `DELETE`| `/doc/delete/:id`| URL path: `:id` | Deletes document chunk by ID. |
| `POST` | `/doc/search`| Body: `question`, `k` | Retrieves top-$k$ context chunks for a question. |
| `POST` | `/doc/ask` | Body: `question`, `k` | Full RAG: retrieves chunks and generates LLM answer. |

### Concurrency, Memory & Storage Facts
- **Thread Safety**: `httplib::Server` is multithreaded. `VectorDB` and `DocumentDB` protect state with `std::mutex` via `std::lock_guard`.
- **Lock Contention**: Mutex serializes both reads and writes. Upgrading to `std::shared_mutex` would allow concurrent searches.
- **Persistence**: **100% In-Memory / Volatile**. State is lost on process exit.
- **ID Generation**: Monotonically increasing `nextId++` under mutex lock. Deleted IDs are never recycled.
- **Memory Duplication**: `VectorItem` is copied by value into `store`, `BruteForce`, `KDTree`, and `HNSW`, quadrupling vector float storage.

---

## 9. Top 25 Interview Questions

#### Q1: What problem does a vector database solve?
- **Spoken Answer**: *"It solves similarity search in high-dimensional unstructured data spaces where traditional relational B-trees cannot operate because multidimensional vectors lack total ordering."*
- **Technical Detail**: Relational indexes require scalar comparison ($a \le b$). Vector databases optimize geometric proximity ($k$-NN) in metric space ($\mathbb{R}^d$).
- **Likely Follow-up**: *"Why not just run a full scan in PostgreSQL?"* $\to$ $O(N \cdot d)$ linear scan latency is unacceptable at scale ($N > 100\text{k}$).

#### Q2: What is the core difference between exact and approximate vector search?
- **Spoken Answer**: *"Exact search (Brute Force) evaluates all $N$ vectors guaranteeing 100% recall at $O(N)$ cost. Approximate search (HNSW) navigates index graphs in $O(\log N)$ time, trading a tiny fraction of accuracy for orders-of-magnitude faster queries."*
- **Technical Detail**: ANN is measured by Recall@k against exact ground truth.

#### Q3: Why does KD-Tree fail in high dimensions?
- **Spoken Answer**: *"Because of the curse of dimensionality. The query hypersphere expands across $d$ orthogonal dimensions, almost always intersecting the splitting hyperplanes and forcing the search to visit nearly all nodes, making it slower than a flat array scan."*
- **Technical Detail**: KD-Trees require $N \gg 2^d$ points to maintain logarithmic efficiency.

#### Q4: How does HNSW achieve logarithmic search time?
- **Spoken Answer**: *"By organizing vectors into a multi-layer graph hierarchy. It uses greedy descent on sparse upper layers to quickly zoom into the general vicinity, then switches to beam search on Layer 0 for fine-grained local refinement."*
- **Technical Detail**: Layer assignment decays exponentially as $(1/M)^l$, mimicking a 1D skip-list.

#### Q5: What do $M$ and $efConstruction$ control in HNSW?
- **Spoken Answer**: *"$M$ controls the maximum number of outgoing edges per node (doubled on Layer 0). $efConstruction$ controls the size of the dynamic candidate list during graph building—higher values build higher-quality graphs at the cost of slower indexing."*
- **Technical Detail**: In our code, $M = 16$, $M_0 = 32$, and $efConstruction = 200$.

#### Q6: What does the query parameter $ef$ control?
- **Spoken Answer**: *"It controls the beam search candidate pool size on Layer 0 during queries. Increasing $ef$ increases recall at the expense of query latency."*
- **Technical Detail**: Our code sets $ef = 50$ in `VectorDB.cpp` and `DocumentDB.cpp`.

#### Q7: Why do we use Cosine distance instead of Cosine similarity?
- **Spoken Answer**: *"Similarity increases as vectors align, while distance decreases. Formulating it as $D = 1.0 - S$ ensures that lower values always indicate closer neighbors, maintaining a unified ascending sort order across all metrics."*
- **Technical Detail**: Cosine distance ranges from $0.0$ (identical) to $2.0$ (opposite).

#### Q8: Under what condition is Euclidean distance equivalent to Cosine distance?
- **Spoken Answer**: *"When vectors are normalized to unit length ($\|v\|_2 = 1.0$)."*
- **Technical Detail**: $\|q - v\|^2 = 2 - 2(q \cdot v) = 2 \cdot D_{\text{Cosine}}$, so $D_{L2} = \sqrt{2 \cdot D_{\text{Cosine}}}$.

#### Q9: How does your code handle zero-length vectors in Cosine distance?
- **Spoken Answer**: *"It checks if either vector's squared norm is $< 10^{-9}$. If so, it returns `1.0f` (orthogonal) to avoid division by zero and floating-point `NaN`."*
- **Technical Detail**: Located in [`Distance.cpp:L15`](file:///d:/Coding/C++/Projects/VectorDB/src/Distance.cpp#L15).

#### Q10: How are vector insertions synchronized across indexes?
- **Spoken Answer**: *"All writes acquire a `std::lock_guard<std::mutex>`. The vector is inserted into `store`, `BruteForce`, `KDTree`, and `HNSW` sequentially within that single critical section."*
- **Technical Detail**: Guarantees atomic cross-index consistency; readers never see partial state.

#### Q11: What happens when a vector is deleted from `VectorDB`?
- **Spoken Answer**: *"The item is erased from `store`, removed from `BruteForce` via `remove_if`, scrubbed from `HNSW` adjacency lists, and `KDTree` is rebuilt from scratch with remaining items."*
- **Technical Detail**: Full rebuild is required because our `KDTree` lacks an in-place delete algorithm.

#### Q12: Why does your repository have separate `VectorDB` and `DocumentDB` classes?
- **Spoken Answer**: *"Because they operate in completely different metric spaces: `VectorDB` manages 16D synthetic vectors for algorithmic benchmarking and UI visualization, while `DocumentDB` manages 768D neural embeddings from Ollama for RAG."*
- **Technical Detail**: Computing distances across mismatched dimensions is mathematically invalid.

#### Q13: What does the `Chunker` class do, and why does overlap matter?
- **Spoken Answer**: *"It splits long text into 200-word chunks with a 30-word sliding overlap. Overlap ensures that sentences or facts that cross chunk boundaries are not severed, preserving semantic context."*
- **Technical Detail**: Step size is $200 - 30 = 170$ words ([`Chunker.cpp:L31-33`](file:///d:/Coding/C++/Projects/VectorDB/src/Chunker.cpp#L31-33)).

#### Q14: How does your RAG pipeline construct the prompt for the LLM?
- **Spoken Answer**: *"It retrieves the top-$k$ document chunks from `DocumentDB`, concatenates their text under a 'Context:' header, appends the user question, and instructs the LLM to answer using the provided context."*
- **Technical Detail**: Located in [`RAGEngine.cpp:L92-114`](file:///d:/Coding/C++/Projects/VectorDB/src/RAGEngine.cpp#L92-114).

#### Q15: What HTTP library powers the server, and how does it handle concurrency?
- **Spoken Answer**: *"We use `cpp-httplib`, a header-only C++ library. It runs a multithreaded server where incoming HTTP connections are handled by background worker threads."*
- **Technical Detail**: Thread safety in the engine relies entirely on our `std::mutex` instances.

#### Q16: How does the frontend project 16D vectors onto a 2D screen?
- **Spoken Answer**: *"It calculates 2D Principal Component Analysis (PCA) directly in JavaScript using power iteration with Gram-Schmidt deflation to find PC1 and PC2, then projects the 16D vectors onto those axes."*
- **Technical Detail**: Implemented in [`index.html:L408-433`](file:///d:/Coding/C++/Projects/VectorDB/index.html#L408-433).

#### Q17: What time unit is reported by `/search` and `/benchmark`?
- **Spoken Answer**: *"Microseconds ($\mu\text{s}$), measured using `std::chrono::high_resolution_clock`."*
- **Technical Detail**: Converted to milliseconds in the UI if $\ge 1000\ \mu\text{s}$.

#### Q18: What is the time complexity of `BruteForce::knn()` in your code?
- **Spoken Answer**: *"$O(N \cdot d + N \log N)$ because it calculates distances for all $N$ items and then sorts the entire array using `std::sort` before truncating to $k$."*
- **Technical Detail**: Could be optimized to $O(N \cdot d + N \log k)$ using a bounded heap or `std::nth_element`.

#### Q19: Why is `KDTree::ins()` an online insertion rather than a balanced construction?
- **Spoken Answer**: *"For implementation simplicity in supporting streaming inserts. It inserts each point as a leaf without computing median splits, meaning tree balance depends on insertion order."*
- **Technical Detail**: Adversarial sorted data can degrade tree depth to $O(N)$.

#### Q20: How does HNSW neighbor selection in your code differ from the original paper?
- **Spoken Answer**: *"My code uses the Simple Heuristic, taking the closest $\max M$ neighbors. The paper uses Algorithm 4, which enforces angular diversity by rejecting candidates closer to already-selected neighbors than to the base node."*
- **Technical Detail**: Located in [`HNSW.cpp:L127-149`](file:///d:/Coding/C++/Projects/VectorDB/src/HNSW.cpp#L127-149).

#### Q21: What happens if Ollama crashes while VectorDB is running?
- **Spoken Answer**: *"Outbound HTTP requests fail when connection timeouts expire (2s). Document insertions return HTTP 503, RAG questions return an error string, and `/status` reports Ollama as offline."*
- **Technical Detail**: The vector database core continues operating normally for demo searches.

#### Q22: What happens if the entry point of an HNSW graph is deleted?
- **Spoken Answer**: *"The code scans all remaining nodes in the graph to find the node with the highest `maxLyr` and assigns it as the new entry point."*
- **Technical Detail**: Located in [`HNSW.cpp:L381-394`](file:///d:/Coding/C++/Projects/VectorDB/src/HNSW.cpp#L381-394).

#### Q23: Why is `getDims()` not locked in `VectorDB`?
- **Spoken Answer**: *"Because `dims` is initialized once in the constructor and never modified, making concurrent reads data-race free without mutex overhead."*
- **Technical Detail**: Const member access is safe under concurrent reads in C++.

#### Q24: What is the primary bottleneck in your engine's read throughput?
- **Spoken Answer**: *"Coarse mutex locking. Because `std::mutex` is acquired during searches, concurrent read queries cannot run in parallel—they are serialized."*
- **Technical Detail**: Upgrading to `std::shared_mutex` (`shared_lock` for searches, `unique_lock` for inserts) solves this.

#### Q25: How would you add persistence to this database?
- **Spoken Answer**: *"By implementing an append-only Write-Ahead Log (WAL) that records every insert and delete to disk before in-memory commitment, combined with periodic binary snapshots of the HNSW graph."*
- **Technical Detail**: On startup, load the latest snapshot and replay WAL records.

---

## 10. Difficult Follow-Up Questions (10 Tough Gotchas)

#### 1. "In `VectorDB::search`, what metric does HNSW use if a user requests Euclidean?"
- **Honest Code Answer**: *"It actually uses Cosine distance! In `VectorDB.cpp:L6`, `hnsw` is initialized with `getDistFn("cosine")`. In `search()`, line 108 calls `hnsw.knn(query, k, 50)`, which does not accept a metric parameter. HNSW always runs cosine distance; only Brute Force and KDTree dynamically swap metrics."*

#### 2. "In `DocumentDB::search`, what does the `maxDist = 0.7f` parameter do?"
- **Honest Code Answer**: *"Nothing. In `DocumentDB.hpp`, `maxDist = 0.7f` is declared as a default argument, but in `DocumentDB.cpp:L73-105`, `maxDist` is never referenced in the function body. It returns all top-$k$ hits unconditionally."*

#### 3. "What redundant operation happens in `Server.cpp` during `POST /doc/ask`?"
- **Honest Code Answer**: *"It calls `rag.ask()`, which internally calls `rag.retrieve()`. Then, in `Server.cpp:L1044`, it calls `rag.retrieve()` a second time to populate the `contexts` array in the JSON response. This triggers two identical embedding requests to Ollama for the same question."*

#### 4. "Is your KD-Tree balanced?"
- **Honest Code Answer**: *"No. It performs online sequential insertion based on arrival order. It does not compute median splits, so sorted or clustered data will produce an unbalanced tree of depth $O(N)$."*

#### 5. "What happens if insertion succeeds in `store` and `brute`, but throws `bad_alloc` in `hnsw`?"
- **Honest Code Answer**: *"The exception propagates out, the mutex releases via RAII, but the item remains in `store` and `brute` while missing from `hnsw`. The indexes become desynchronized. In production, writes should use transactional rollback."*

#### 6. "Does HNSW repair severed graph links when a node is deleted?"
- **Honest Code Answer**: *"No. `HNSW::remove()` scrubs the deleted node's ID from neighbor lists, but does not perform bridge repair or reconnect orphaned subgraphs. Over many deletions, graph recall will degrade."*

#### 7. "Why does the frontend insert a 16D vector when a user uploads a 768D document?"
- **Honest Code Answer**: *"Because the 2D PCA canvas visualizer only renders the 16D demo space. When a user uploads a document, `index.html:L710-714` generates a synthetic 16D vector using keyword hashing and posts it to `/insert` so a representative point appears on the visual map."*

#### 8. "How would you scale this to 10 million vectors on a single server?"
- **Honest Code Answer**: *"I would: (1) store vectors in a flat memory arena rather than copying `VectorItem` across indexes, (2) apply Product Quantization (PQ) to compress 768D vectors from 3 KB to 64 bytes, (3) use memory-mapped files (`mmap`) backed by SSD, and (4) vectorize distance math with AVX-512 SIMD instructions."*

#### 9. "Why not just use FAISS or Milvus instead of building this?"
- **Honest Code Answer**: *"I built this as a systems engineering project to deeply understand the internals that libraries abstract away: proximity graph routing, hyperplane pruning collapse under the curse of dimensionality, cross-index synchronization under concurrency, and local RAG plumbing."*

#### 10. "What would you improve first if you had another week?"
- **Honest Code Answer**: *"First, replace `std::mutex` with `std::shared_mutex` to allow concurrent search queries. Second, eliminate the duplicate retrieval call in `/doc/ask`. Third, add an append-only WAL for crash durability."*

---

## 11. Final 5-Minute Revision Page

```
========================================================================================
                      VECTORDB LAST-MINUTE INTERVIEW RECALL SHEET
========================================================================================

PITCH IN 20 SECONDS:
"VectorDB is an in-memory vector database and local RAG engine in C++17. It implements
Brute Force, KD-Tree, and HNSW indexes synchronized behind a mutex, exposes 14 REST
routes, and interfaces with Ollama (nomic-embed-text & llama3.2) for document QA."

ARCHITECTURE:
Client (Browser) -> Server (cpp-httplib :8080)
  ├── 16D Store (VectorDB): Master Hash Map + BruteForce + KDTree + HNSW (Cosine)
  └── 768D RAG Store (RAGEngine): Chunker (200w/30w) + DocumentDB (HNSW) + OllamaClient (:11434)

THREE ALGORITHMS:
1. Brute Force : Exact linear scan. O(N*d + N log N). Ground truth baseline.
2. KD-Tree     : Spatial binary tree. Hyperplane pruning (|diff| < heap.top()).
                 Degrades to O(N*d) when d >= 16 due to curse of dimensionality!
3. HNSW        : Multi-layer graph. Greedy descent (ef=1) -> Layer-0 beam search (ef=50).
                 Scales at O(log N) in high dimensions.

HNSW PARAMETERS:
- M = 16 (max degree layers > 0)          - M0 = 32 (max degree Layer 0)
- efConstruction = 200 (build beam size)   - ef = 50 (query beam size)
- mL = 1 / ln(M) ≈ 0.3607 (level decay)   - randLevel() = floor(-ln(U) * mL)

DISTANCE METRICS:
- Cosine    : D = 1.0 - (a·b)/(||a||*||b||). Range [0, 2]. Guard: ||v||² < 1e-9 -> 1.0f.
- Euclidean : D = sqrt( Σ(ai - bi)² ). Range [0, ∞).
- Manhattan : D = Σ|ai - bi|. Range [0, ∞).
- Rule      : Lower distance is ALWAYS better (sorted ascending).

RAG PIPELINE:
Text -> Chunker (200w, 30w overlap) -> Ollama nomic-embed-text (768D) -> DocumentDB (HNSW)
Query -> Embed (768D) -> HNSW Top-3 -> Context Prompt -> Ollama llama3.2 -> Generated Answer

KEY CLASS NAMES:
VectorDB, DocumentDB, HNSW, KDTree, BruteForce, Distance, OllamaClient, RAGEngine, Server

TOP 5 STRENGTHS:
1. Complete ground-up C++17 implementation without heavy database frameworks.
2. Direct empirical comparison of exact, spatial, and proximity graph search.
3. Thread-safe atomic synchronization across three simultaneous indexes.
4. End-to-end local RAG pipeline with zero external cloud dependencies.
5. Interactive browser UI with 2D PCA computed via power iteration in JavaScript.

TOP 5 LIMITATIONS:
1. Coarse std::mutex serializes read queries (needs std::shared_mutex).
2. Purely in-memory; no disk durability (needs WAL + snapshotting).
3. Quadrupled memory footprint due to vector duplication across indexes.
4. HNSW uses Simple Heuristic; deletion does not repair severed graph links.
5. Server.cpp runs duplicate retrieve() call during /doc/ask.

10 MUST-ANSWER QUESTIONS:
[ ] Why can't B-trees index vector embeddings? (No total ordering in multidimensional space)
[ ] What is the curse of dimensionality? (Hyperplanes intersect query sphere; KD-Tree collapses)
[ ] How does HNSW navigate layers? (Greedy descent on top, beam search on Layer 0)
[ ] What does ef control? (Beam search width; tunes recall vs latency)
[ ] What is Recall@k? (|Top_k_approx ∩ Top_k_exact| / k)
[ ] What metric does HNSW use in VectorDB? (Always Cosine distance; hardcoded in constructor)
[ ] What is the chunk size in RAG? (200 words with 30-word overlap)
[ ] Why separate VectorDB and DocumentDB? (16D synthetic vs 768D neural embeddings)
[ ] Is the engine thread-safe? (Yes, protected by std::mutex via std::lock_guard)
[ ] How would you scale to 10M vectors? (Memory arena, Product Quantization, mmap, AVX-512)
========================================================================================
```

# VectorDB (VectorLab)

An in-memory **Vector Database built from scratch in C++17**, featuring Brute Force, KD-Tree, and HNSW nearest-neighbor search, multiple distance metrics, a REST API, an interactive 2D PCA web dashboard (**VectorLab**), and two operational modes: a **Model-Free Public Demo Mode** and a **Local Full AI Mode** powered by Ollama.

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![HTTP](https://img.shields.io/badge/HTTP-cpp--httplib-informational.svg)
![RAG](https://img.shields.io/badge/RAG-Ollama-orange.svg)
![Docker](https://img.shields.io/badge/Docker-Demo%20Ready-2496ED.svg)

---

## Overview

Inspired by modern vector databases like Pinecone, Weaviate, Chroma, and Milvus, **VectorDB** demonstrates how vector search systems work internally—from indexing embeddings to powering grounded Retrieval-Augmented Generation (RAG) applications—without relying on external math, database, or JSON libraries.

It supports two distinct experiences:

- **Public Demo Mode (`--demo` / `VECTORDB_MODE=demo`)**: Runs with zero external AI dependencies. Ships with a curated 120-vector 16D dataset across 6 categories, 18 preset queries, a Custom Vector Playground, real-time `Recall@K` algorithm comparisons, and precomputed document retrieval.
- **Full AI Mode (`--full` / `VECTORDB_MODE=full`)**: Connects to a local [Ollama](https://ollama.com/) instance (`nomic-embed-text` for embeddings and `llama3.2` for generation) to ingest custom text documents, chunk them with overlap, and answer arbitrary questions strictly grounded in retrieved context.

---

## Key Features

### Vector Search Engine & Algorithms
- **Brute Force Search**: Exact linear scan (`Insert: O(1)`, `Search: O(N * D)`) guaranteeing 100% recall.
- **KD-Tree**: Recursive axis-aligned space partitioning (`depth % dims`) with backtracking branch pruning (`Average: O(log N)`, `Worst: O(N)`).
- **HNSW (Hierarchical Navigable Small World)**: Multi-layer proximity graph (`M = 16`, `M0 = 32`, `ef_build = 200`, `ef_search = 50`) for fast approximate nearest-neighbor search (`O(log N)` typical).

### Distance Metrics
- **Cosine Distance** (`1 - cosine_similarity`, invariant to vector magnitude)
- **Euclidean Distance** (L2)
- **Manhattan Distance** (L1)

### Interactive Dashboard (`index.html`)
- **2D PCA Projection**: Client-side power-iteration PCA scatter plot of 16D vectors with category clustering, hover tooltips, pulsing hit rings, and query-to-neighbor links.
- **Preset Query Library & Custom Vector Playground**: Run searches using precomputed 16D embeddings, generate random 16D vectors, paste custom 16D vectors, insert new items, and reset the demo dataset.
- **Live Algorithm Comparison**: Side-by-side latency (microseconds), `Recall@K` vs Brute Force, overlap count, and top-3 hit comparison.
- **HNSW Layer Inspector**: Visualizes node and edge counts per graph layer (`GET /hnsw-info`).
- **Mode-Aware UI**: Displays `DEMO` vs `FULL AI` status from `/status` and provides an in-app **Full AI Mode Onboarding** guide when running in Demo Mode.

### Document Database & Grounded RAG
- **Chunking**: Overlapping word-window chunker (`200` words per chunk, `30`-word overlap).
- **Grounded Retrieval**: Filters retrieved chunks by cosine distance (`maxDist = 0.50`) and refuses to answer from pretrained LLM knowledge when no relevant context exists.
- **Demo Corpus**: Includes an 8-chunk sample corpus on vector database internals for model-free retrieval exploration.

---

## Architecture

```mermaid
flowchart LR
    UI["Browser UI (index.html)<br/>2D PCA + Search + Mode-Aware RAG"] -->|HTTP / JSON| SVR["Server (cpp-httplib)<br/>src/Server.cpp"]

    SVR -->|Demo Vectors 16D| VDB["VectorDB<br/>(Mutex-guarded)"]
    VDB --> BF["BruteForce"]
    VDB --> KD["KDTree"]
    VDB --> HNSW1["HNSW (Cosine)"]

    SVR -->|Documents & Q&A| RAG["RAGEngine<br/>src/RAGEngine.cpp"]
    RAG --> CHK["Chunker<br/>(200w / 30w overlap)"]
    RAG --> DDB["DocumentDB<br/>(HNSW + BruteForce)"]
    RAG -->|Full Mode :11434| OLL["OllamaClient<br/>/api/embeddings & /api/generate"]
```

---

## Project Structure

```text
VectorDB/
├── main.cpp                         # Entry point: parses PORT, VECTORDB_MODE, --demo/--full
├── index.html                       # VectorLab single-page UI (Canvas 2D PCA + RAG + Onboarding)
├── Dockerfile                       # Multi-stage Linux build for Demo Mode
├── .dockerignore                    # Excludes build artifacts, IDE files, and .git
├── render.yaml                      # Render Blueprint for free Docker Web Service
├── .github/workflows/docker-build.yml # CI check for Linux compilation & Docker smoke test
├── include/
│   ├── Types.hpp                    # VectorItem struct
│   ├── Distance.hpp                 # Cosine, Euclidean, Manhattan distance functions
│   ├── BruteForce.hpp               # Exact linear k-NN index
│   ├── KDTree.hpp                   # KD-Tree k-NN index
│   ├── HNSW.hpp                     # HNSW graph index + GraphInfo inspection
│   ├── VectorDB.hpp                 # Thread-safe 16D multi-index vector store & benchmark
│   ├── DocumentDB.hpp               # Thread-safe dynamic-dimension document chunk store
│   ├── Chunker.hpp                  # Overlapping word-window text chunker
│   ├── OllamaClient.hpp             # HTTP client & model status checker for local Ollama
│   ├── RAGEngine.hpp                # Grounded RAG pipeline + Demo retrieval mode
│   ├── Server.hpp                   # REST API & static frontend server
│   ├── DemoData.hpp                 # Curated 120-vector dataset, 18 presets, & sample corpus
│   ├── JsonUtils.hpp                # Lightweight JSON parsing helpers
│   ├── Benchmark.hpp                # Standalone 10k x 128D benchmark declaration
│   └── third_party/httplib.h        # Single-header cpp-httplib library
└── src/                             # Implementations for all headers above
```

---

## Installation & Running Locally

### Prerequisites
- A C++17 compiler (`g++` 13+ on Linux/macOS or MinGW/MSYS2 `g++` on Windows).
- **Optional (for Full AI Mode only)**: [Ollama](https://ollama.com/download) installed locally.

### 1. Clone & Build

```bash
git clone https://github.com/Aryan1736/VectorDB.git
cd VectorDB
```

**Linux / macOS:**
```bash
g++ -std=c++17 -O2 -pthread -Iinclude main.cpp src/*.cpp -lpthread -o db
```

**Windows (MinGW / MSYS2 g++):**
```powershell
g++ -std=c++17 -O2 -Iinclude main.cpp src/*.cpp -lws2_32 -o db.exe
```

### 2. Run in Demo Mode (No Ollama Required)

**Linux / macOS:**
```bash
./db --demo
```

**Windows:**
```powershell
.\db.exe --demo
```

### 3. Run in Full AI Mode (With Ollama)

Pull the required models and start Ollama:
```bash
ollama pull nomic-embed-text
ollama pull llama3.2
ollama serve
```

Then start VectorLab in Full Mode:
```bash
./db --full        # Linux / macOS
.\db.exe --full    # Windows
```

Open [http://localhost:8080](http://localhost:8080) in your browser.

---

## Environment Variables

| Variable | Description | Default |
|---|---|---|
| `VECTORDB_MODE` | Sets server mode (`demo` or `full`) | `full` (overridden to `demo` in `Dockerfile` & `render.yaml`) |
| `PORT` | HTTP port the server binds to on `0.0.0.0` | `8080` |

---

## API Documentation

All endpoints return JSON (except `GET /`, which serves `index.html`) and include CORS headers.

| Method | Endpoint | Description |
|---|---|---|
| `GET` | `/` | Serves the `index.html` VectorLab UI |
| `GET` | `/health` | Lightweight HTTP 200 health check (`{"status":"ok","mode":"..."}`) |
| `GET` | `/status` | Reports active mode (`demo`/`full`), Ollama & model availability, `docDims`, and `docCount` |
| `GET` | `/stats` | Returns `{ "vectors": <count>, "documents": <count> }` |
| `GET` | `/items` | Lists all 16D vectors with `id`, `metadata`, `category`, and `embedding` |
| `POST` | `/insert` | Inserts a 16D vector (`metadata`, `category`, `embedding`) |
| `DELETE` | `/delete/:id` | Deletes a vector by ID (curated demo IDs `<= 120` are protected in Demo Mode) |
| `GET` | `/search` | k-NN search (`?v=...&k=5&metric=cosine&algo=hnsw`) |
| `GET` | `/benchmark` | Benchmarks Brute Force, KD-Tree, and HNSW with `Recall@K` and top hits |
| `GET` | `/hnsw-info` | Returns HNSW `topLayer`, `nodeCount`, `nodesPerLayer`, `edgesPerLayer` |
| `GET` | `/demo/presets` | Lists precomputed 16D preset queries for Demo Mode |
| `POST` | `/demo/reset` | Restores the curated 120-vector dataset (and 8-chunk corpus in Demo Mode) |
| `POST` | `/doc/insert` | Chunks and embeds a document via Ollama (Full Mode only) |
| `GET` | `/doc/list` | Lists stored document chunks (`id`, `title`, `preview`, `words`) |
| `DELETE` | `/doc/delete/:id` | Deletes a document chunk by ID (protected in Demo Mode) |
| `POST` | `/doc/search` | Retrieves top-`k` document chunks (`question`, `k`) |
| `POST` | `/doc/ask` | Grounded RAG answer in Full Mode; precomputed retrieval in Demo Mode |

---

## Deploy to Render (Free Docker Web Service)

VectorLab includes a multi-stage `Dockerfile`, `.dockerignore`, and `render.yaml` configured to run in **Public Demo Mode** (`VECTORDB_MODE=demo`) with zero external AI or database dependencies.

### Manual Deployment Steps

1. **Push your changes to GitHub**:
   ```bash
   git add .
   git commit -m "Prepare VectorLab for Docker deployment"
   git push origin main
   ```
2. **Sign in to Render** at [https://dashboard.render.com](https://dashboard.render.com).
3. Click **New +** → **Web Service** (or **Blueprint** to auto-import `render.yaml`).
4. Connect your GitHub repository (`Aryan1736/VectorDB`).
5. Select **Docker** as the **Runtime**.
6. Select the **Free** instance plan.
7. Under **Environment Variables**, set:
   - `VECTORDB_MODE` = `demo`
   *(Render automatically provides `PORT`, and the server binds to `0.0.0.0:$PORT`.)*
8. Under **Health Check Path** (Advanced), set `/health`.
9. Click **Deploy Web Service** and wait for the Docker build to finish.
10. Open the generated `https://<your-service>.onrender.com` URL and verify `/health`, `/status`, and the VectorLab UI.

> **Free-Tier Limitations:** Render's free Web Service spins down after ~15 minutes of inactivity (causing a brief cold start on the next request) and uses ephemeral in-memory storage—any custom vectors inserted during a session reset when the container restarts.

---

## Future Improvements

- Persistent on-disk storage & multiple collections
- Metadata filtering and hybrid search (BM25 + dense vector)
- PDF ingestion and streaming LLM responses
- Interactive HNSW graph visualization

---

## License

A license has not yet been specified for this repository.

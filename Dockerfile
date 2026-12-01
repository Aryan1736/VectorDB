# Stage 1: Build C++17 server
FROM gcc:13-bookworm AS builder

WORKDIR /app

COPY main.cpp ./
COPY include/ ./include/
COPY src/ ./src/

RUN g++ -std=c++17 -O2 -pthread -Iinclude main.cpp src/*.cpp -lpthread -o vectordb

# Stage 2: Minimal runtime image (Demo Mode only, no Ollama)
FROM debian:bookworm-slim

WORKDIR /app

COPY --from=builder /app/vectordb /app/vectordb
COPY index.html /app/index.html

ENV VECTORDB_MODE=demo
ENV PORT=8080

EXPOSE 8080

CMD ["./vectordb", "--demo"]

#pragma once

#include "VectorDB.hpp"
#include "DocumentDB.hpp"

#include <string>
#include <vector>

struct DemoPresetQuery
{
    std::string query;
    std::string category;
    std::string kind; // "vector" or "doc"
    std::vector<float> emb;
};

void loadDemoData(VectorDB& db);

void loadDemoDocuments(DocumentDB& docDb);

const std::vector<DemoPresetQuery>& getDemoPresets();

std::vector<float> findPresetEmbedding(
    const std::string& query,
    const std::string& kind = ""
);

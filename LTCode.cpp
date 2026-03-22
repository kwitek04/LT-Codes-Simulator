#include "LTCode.hpp"
#include <cmath>
#include <random>
#include <numeric>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <bitset>
#include <iostream>
#include <stdexcept>

int LTCode::calculateChecksum(uint8_t value, const std::vector<int>& indices) {
    int indicesSum = std::accumulate(indices.begin(), indices.end(), 0);
    return (value + indicesSum) % 256;
}

std::vector<double> LTCode::calculateRobustSoliton(int N, double c, double delta) {
    std::vector<double> dist(N, 0.0);
    dist[0] = 1.0 / N;
    for (int i = 2; i <= N; i++) {
        dist[i - 1] = 1.0 / (i * (i - 1));
    }

    double R = c * std::log(N / delta) * std::sqrt(N);
    std::vector<double> robustDist(N, 0.0);
    
    for (int i = 1; i <= N; i++) {
        double limit = N / R;
        if (i < limit) {
            robustDist[i - 1] = R / (i * N);
        } else if (std::abs(i - limit) < 1e-7) { 
            robustDist[i - 1] = R * std::log(R / delta) / N;
        } else {
            robustDist[i - 1] = 0;
        }
    }

    double sum = 0.0;
    for (int i = 0; i < N; i++) {
        dist[i] += robustDist[i];
        sum += dist[i];
    }

    for (int i = 0; i < N; i++) {
        dist[i] /= sum;
    }

    return dist;
}

void LTCode::generateEncodedSymbol(const std::string& data, std::mt19937& gen, std::discrete_distribution<>& dist, EncodedSymbol& outSymbol) {
    int N = data.length();

    int degree = dist(gen) + 1; 
    if (degree > N) degree = N;

    std::vector<int> allIndices(N);
    std::iota(allIndices.begin(), allIndices.end(), 0);
    std::shuffle(allIndices.begin(), allIndices.end(), gen);
    std::vector<int> chosenIndices(allIndices.begin(), allIndices.begin() + degree);

    uint8_t encodedVal = 0;
    for (int idx : chosenIndices) {
        encodedVal ^= static_cast<uint8_t>(data[idx]);
    }

    outSymbol.value = encodedVal;
    outSymbol.indices = chosenIndices;
}

std::vector<EncodedSymbol> LTCode::encode(const std::string& data, double redundancyFactor) {
    int N = data.length();
    std::vector<double> distribution = calculateRobustSoliton(N);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::discrete_distribution<> dist(distribution.begin(), distribution.end());

    int encodedSymbolsNumber = static_cast<int>(redundancyFactor * N);
    std::vector<EncodedSymbol> encodedSymbols;

    for (int i = 0; i < encodedSymbolsNumber; ++i) {
        EncodedSymbol symbol;        
        generateEncodedSymbol(data, gen, dist, symbol); 
        symbol.checksum = calculateChecksum(symbol.value, symbol.indices);     
        encodedSymbols.push_back(symbol); 
    }

    return encodedSymbols;
}

std::string LTCode::decode(const std::vector<EncodedSymbol>& symbols, int N) {
    std::vector<EncodedSymbol> validSymbols;
    
    for (const auto& sym : symbols) {
        if (calculateChecksum(sym.value, sym.indices) == sym.checksum) {
            validSymbols.push_back(sym);
        } else {
            std::cout << "Removed corrupted packet due to checksum mismatch.\n";
        }
    }

    std::vector<int> decodedData(N, -1);
    int decodedCount = 0;

    while (decodedCount < N) {
        bool progressMade = false;
        
        for (size_t i = 0; i < validSymbols.size(); i++) {
            if (validSymbols[i].indices.size() == 1) {
                int targetIndex = validSymbols[i].indices[0];
                uint8_t val = validSymbols[i].value;

                if (decodedData[targetIndex] == -1) {
                    decodedData[targetIndex] = val;
                    decodedCount++;
                    progressMade = true;

                    for (size_t j = 0; j < validSymbols.size(); ++j) {
                        if (i == j) continue;
                        auto& otherIndices = validSymbols[j].indices;
                        auto it = std::find(otherIndices.begin(), otherIndices.end(), targetIndex);
                        
                        if (it != otherIndices.end()) {
                            validSymbols[j].value ^= val;
                            otherIndices.erase(it);
                        }
                    }
                }
            }
        }
        
        if (!progressMade) break;
    }

    if (decodedCount < N) {
        throw std::runtime_error("Decoding failed: Not enough packets to recover all original symbols.");
    }

    std::string result = "";
    for (int val : decodedData) {
        result += static_cast<char>(val);
    }
    
    return result;
}

void LTCode::saveToFile(const std::vector<EncodedSymbol>& symbols, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) throw std::runtime_error("Could not open file for writing.");

    for (const auto& sym : symbols) {
        file << std::bitset<8>(sym.value).to_string() << ",";
        for (int idx : sym.indices) {
            file << idx << ",";
        }
        file << sym.checksum << "\n";
    }
}

std::vector<EncodedSymbol> LTCode::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) throw std::runtime_error("Could not open file for reading.");

    std::vector<EncodedSymbol> symbols;
    std::string line;

    while (std::getline(file, line)) {
        std::vector<std::string> tokens;
        std::stringstream ss(line);
        std::string token;
        
        while (std::getline(ss, token, ',')) {
            tokens.push_back(token);
        }

        if (tokens.size() < 3) continue; 

        uint8_t val = static_cast<uint8_t>(std::bitset<8>(tokens[0]).to_ulong());
        int checksum = std::stoi(tokens.back());
        
        std::vector<int> indices;
        for (size_t i = 1; i < tokens.size() - 1; i++) {
            indices.push_back(std::stoi(tokens[i]));
        }

        symbols.push_back({val, indices, checksum});
    }

    return symbols;
}
#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <random>

// Structure representing a single encoded packet
struct EncodedSymbol {
    uint8_t value;
    std::vector<int> indices;
    int checksum;
};

class LTCode {
public:
    // Encodes a string of text into a vector of EncodedSymbols
    static std::vector<EncodedSymbol> encode(const std::string& data, double redundancyFactor = 1.5);

    // Decodes a vector of EncodedSymbols back into text using Belief Propagation
    static std::string decode(const std::vector<EncodedSymbol>& symbols, int N);

    // File I/O operations
    static void saveToFile(const std::vector<EncodedSymbol>& symbols, const std::string& filename);
    static std::vector<EncodedSymbol> loadFromFile(const std::string& filename);

    // Helper function for checksum
    static int calculateChecksum(uint8_t value, const std::vector<int>& indices);

private:
    // Calculates Robust Soliton Distribution
    static std::vector<double> calculateRobustSoliton(int N, double c = 0.1, double delta = 0.5);

    // Generates a single encoded symbol
    static void generateEncodedSymbol(const std::string& data, std::mt19937& gen, std::discrete_distribution<>& dist, EncodedSymbol& outSymbol);
};
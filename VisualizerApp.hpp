#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <vector>
#include <string>
#include "LTCode.hpp"

class VisualizerApp {
public:
    VisualizerApp();
    ~VisualizerApp();
    void run();

private:
    void processEvents();
    void renderControlPanel();
    void renderGraphView();

    std::string openFileDialog();
    std::string saveFileDialog();
    std::string loadTextFromFile(const std::string& filename);

    sf::RenderWindow m_window;
    sf::Clock m_deltaClock;

    std::string m_currentText;
    std::vector<EncodedSymbol> m_currentSymbols;
    
    char m_inputText[256];
    float m_redundancyFactor;
    float m_errorProbability;
    char m_loadFilename[260];
    char m_saveFilename[260];
    char m_decodeFilename[260];
    char m_saveDecodedFilename[260];
    std::string m_statusMessage;

    bool m_isDecodingMode;
    std::vector<int> m_decodedData;
    std::vector<EncodedSymbol> m_workingSymbols;
    int m_originalLength;
};
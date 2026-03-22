#include "VisualizerApp.hpp"
#include "imgui.h"
#include "imgui-SFML.h"
#include <fstream>
#include <sstream>
#include <bitset>
#include <algorithm>
#include <iostream>
#include <cstdlib>

#ifdef _WIN32
    #include <windows.h>
    #include <commdlg.h>
#endif

VisualizerApp::VisualizerApp() 
    : m_window(sf::VideoMode(1200, 800), "LT Codes simulation"),
      m_redundancyFactor(1.5f),
      m_errorProbability(0.1f), 
      m_isDecodingMode(false),
      m_statusMessage("Status: Ready") 
{
    m_window.setFramerateLimit(60);
    if (!ImGui::SFML::Init(m_window)) {
        throw std::runtime_error("Failed to initialize ImGui-SFML");
    }

    m_currentText = "Test";
    strncpy(m_inputText, m_currentText.c_str(), sizeof(m_inputText));
    memset(m_loadFilename, 0, sizeof(m_loadFilename));
    memset(m_saveFilename, 0, sizeof(m_saveFilename));
    memset(m_decodeFilename, 0, sizeof(m_decodeFilename));
    memset(m_saveDecodedFilename, 0, sizeof(m_saveDecodedFilename));

    m_originalLength = m_currentText.length();
    m_currentSymbols = LTCode::encode(m_currentText, m_redundancyFactor);
}

VisualizerApp::~VisualizerApp() {
    ImGui::SFML::Shutdown();
}

void VisualizerApp::run() {
    while (m_window.isOpen()) {
        processEvents();
        ImGui::SFML::Update(m_window, m_deltaClock.restart());

        renderControlPanel();
        renderGraphView();

        m_window.clear(sf::Color(30, 30, 30));
        ImGui::SFML::Render(m_window);
        m_window.display();
    }
}

void VisualizerApp::processEvents() {
    sf::Event event;
    while (m_window.pollEvent(event)) {
        ImGui::SFML::ProcessEvent(m_window, event);
        if (event.type == sf::Event::Closed) m_window.close();
        if (event.type == sf::Event::Resized) {
            sf::FloatRect visibleArea(0.f, 0.f, event.size.width, event.size.height);
            m_window.setView(sf::View(visibleArea));
        }
    }
}

void VisualizerApp::renderControlPanel() {
    sf::Vector2u winSize = m_window.getSize();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(380, winSize.y)); 
    ImGuiWindowFlags panelFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;
    
    ImGui::Begin("Control Panel", nullptr, panelFlags);
    ImGui::Separator();
    ImGui::Spacing();
    
    if (!m_isDecodingMode) {
        ImGui::Text("1. Manual Input");
        ImGui::InputText("##source", m_inputText, IM_ARRAYSIZE(m_inputText));
        if (ImGui::Button("Encode manual input", ImVec2(-1, 30))) {
            m_currentText = std::string(m_inputText);
            if (!m_currentText.empty()) {
                m_originalLength = m_currentText.length(); 
                m_currentSymbols = LTCode::encode(m_currentText, m_redundancyFactor);
                m_statusMessage = "Status: Encoded manual input";
            }
        }

        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Text("2. Encoding");
        ImGui::InputText("##loadpath", m_loadFilename, IM_ARRAYSIZE(m_loadFilename));
        ImGui::SameLine();
        if (ImGui::Button("Browse##1")) {
            std::string p = openFileDialog(); if(!p.empty()) strncpy(m_loadFilename, p.c_str(), 259);
        }
        if (ImGui::Button("Load & encode file", ImVec2(-1, 30))) {
            std::string loaded = loadTextFromFile(m_loadFilename);
            if (!loaded.empty()) {
                m_currentText = loaded;
                m_originalLength = m_currentText.length(); 
                m_currentSymbols = LTCode::encode(m_currentText, m_redundancyFactor);
                m_statusMessage = "Status: Loaded and encoded file";
            }
        }
        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::InputText("##savepath", m_saveFilename, IM_ARRAYSIZE(m_saveFilename));
        ImGui::SameLine();
        if (ImGui::Button("Browse##2")) {
            std::string p = saveFileDialog(); if(!p.empty()) strncpy(m_saveFilename, p.c_str(), 259);
        }
        if (ImGui::Button("Save encoded data to file", ImVec2(-1, 30))) {
            if (!m_currentSymbols.empty() && strlen(m_saveFilename) > 0) {
                try {
                    LTCode::saveToFile(m_currentSymbols, m_saveFilename);
                    m_statusMessage = "Status: Saved encoded data to file";
                } catch (const std::exception& e) {
                    m_statusMessage = std::string("Error: ") + e.what();
                }
            }
        }

        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Text("3. Decoding");
        
        if (ImGui::Button("Decoding visualization for current data", ImVec2(-1, 40))) {
            m_isDecodingMode = true;
            m_decodedData.assign(m_originalLength, -1); 
            m_workingSymbols.clear();
            int dropped = 0;
            for(const auto& sym : m_currentSymbols) {
                if(LTCode::calculateChecksum(sym.value, sym.indices) == sym.checksum) m_workingSymbols.push_back(sym);
                else dropped++;
            }
            m_statusMessage = "Status: Decoding started. " + std::to_string(dropped) + " broken packets dropped.";
        }

        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::Text("Decode from file");
        
        ImGui::InputText("##decodepath", m_decodeFilename, IM_ARRAYSIZE(m_decodeFilename));
        ImGui::SameLine();
        if (ImGui::Button("Browse##3")) {
            std::string p = openFileDialog(); if(!p.empty()) strncpy(m_decodeFilename, p.c_str(), 259);
        }
        
        if (ImGui::Button("Load file & start decoding visualization", ImVec2(-1, 30))) {
            try {
                auto loadedSymbols = LTCode::loadFromFile(m_decodeFilename);
                if (!loadedSymbols.empty()) {
                    int maxIdx = -1;
                    for (const auto& sym : loadedSymbols) {
                        for (int idx : sym.indices) {
                            if (idx > maxIdx) maxIdx = idx;
                        }
                    }
                    m_originalLength = maxIdx + 1;

                    if (m_originalLength > 0) {
                        m_currentSymbols = loadedSymbols;
                        m_workingSymbols.clear();
                        int dropped = 0;
                        for(const auto& sym : m_currentSymbols) {
                            if(LTCode::calculateChecksum(sym.value, sym.indices) == sym.checksum) m_workingSymbols.push_back(sym);
                            else dropped++;
                        }
                        
                        m_currentText = std::string(m_originalLength, '?'); 
                        m_decodedData.assign(m_originalLength, -1);
                        m_isDecodingMode = true;
                        m_statusMessage = "Status: Encoded file loaded " + std::to_string(dropped) + " corrupted packets dropped.";
                    }
                }
            } catch (const std::exception& e) {
                m_statusMessage = std::string("Error: ") + e.what();
            }
        }

        if (ImGui::Button("Load file & decode", ImVec2(-1, 30))) {
            try {
                auto loadedSymbols = LTCode::loadFromFile(m_decodeFilename);
                if (!loadedSymbols.empty()) {
                    int maxIdx = -1;
                    for (const auto& sym : loadedSymbols) {
                        for (int idx : sym.indices) {
                            if (idx > maxIdx) maxIdx = idx;
                        }
                    }
                    int N = maxIdx + 1;

                    if (N > 0) {
                        std::string decodedText = LTCode::decode(loadedSymbols, N);
                        m_currentText = decodedText;
                        m_originalLength = N;
                        m_currentSymbols = loadedSymbols;
                        m_workingSymbols = loadedSymbols;
                        m_isDecodingMode = false; 
                        m_statusMessage = "Status: Decoded file successfully";
                    }
                }
            } catch (const std::exception& e) {
                m_statusMessage = std::string("Error: ") + e.what();
            }
        }

        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::InputText("##savedecodepath", m_saveDecodedFilename, IM_ARRAYSIZE(m_saveDecodedFilename));
        ImGui::SameLine();
        if (ImGui::Button("Browse##4")) {
            std::string p = saveFileDialog(); if(!p.empty()) strncpy(m_saveDecodedFilename, p.c_str(), 259);
        }
        if (ImGui::Button("Save decoded text to file", ImVec2(-1, 30))) {
            if (!m_currentText.empty() && strlen(m_saveDecodedFilename) > 0) {
                std::ofstream outFile(m_saveDecodedFilename);
                if (outFile.is_open()) {
                    outFile << m_currentText;
                    m_statusMessage = "Status: Decoded text saved successfully";
                }
            }
        }

        ImGui::Separator();
        ImGui::Text("4. Settings");
        ImGui::SliderFloat("Redundancy", &m_redundancyFactor, 1.0f, 5.0f, "%.1f x");
        
        ImGui::SliderFloat("Drop Rate", &m_errorProbability, 0.0f, 1.0f, "%.2f");
        if (ImGui::Button("Simulate packet loss", ImVec2(-1, 30))) {
            int corruptedCount = 0;
            for (auto& sym : m_currentSymbols) {
                float randomVal = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
                if (randomVal < m_errorProbability) {
                    sym.value ^= 0xFF; 
                    corruptedCount++;
                }
            }
            m_statusMessage = "Status: Packet loss simulated " + std::to_string(corruptedCount) + " packets corrupted";
        }

        ImGui::Spacing();
        ImGui::Separator();

        
    } 
    else {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "Decoding visualization mode");
        ImGui::Spacing();
        
        if (ImGui::Button("Next step", ImVec2(-1, 40))) {
            bool progressMade = false;
            for (size_t i = 0; i < m_workingSymbols.size(); ++i) {
                if (m_workingSymbols[i].indices.size() == 1) { 
                    int targetIndex = m_workingSymbols[i].indices[0];
                    uint8_t val = m_workingSymbols[i].value;

                    if (m_decodedData[targetIndex] == -1) {
                        m_decodedData[targetIndex] = val; 
                        progressMade = true;

                        for (size_t j = 0; j < m_workingSymbols.size(); ++j) {
                            if (i == j) continue;
                            auto& otherIndices = m_workingSymbols[j].indices;
                            auto it = std::find(otherIndices.begin(), otherIndices.end(), targetIndex);
                            
                            if (it != otherIndices.end()) {
                                m_workingSymbols[j].value ^= val; 
                                otherIndices.erase(it);         
                            }
                        }
                        break; 
                    }
                }
            }
            if (!progressMade) m_statusMessage = "Status: Decoding stopped (no degree-1 nodes left or finished)";
            else m_statusMessage = "Status: Decoding step applied";
        }

        ImGui::Spacing();
        if (ImGui::Button("Exit decoding visualization", ImVec2(-1, 30))) {
            m_isDecodingMode = false;
            m_statusMessage = "Status: Returned to encoding mode";
        }

        ImGui::Spacing();
        int solvedCount = 0;
        for (int val : m_decodedData) if (val != -1) solvedCount++;
        float progress = m_originalLength > 0 ? (float)solvedCount / m_originalLength : 0.0f;
        ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f), "Progress");
    }

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "%s", m_statusMessage.c_str());
    ImGui::End();
}

void VisualizerApp::renderGraphView() {
    sf::Vector2u winSize = m_window.getSize();
    float rightPanelWidth = winSize.x - 380;
    ImGui::SetNextWindowPos(ImVec2(380, 0));
    ImGui::SetNextWindowSize(ImVec2(rightPanelWidth, winSize.y));
    ImGuiWindowFlags canvasFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysVerticalScrollbar;
    
    ImGui::Begin("Graph View", nullptr, canvasFlags);

    const std::vector<EncodedSymbol>& displaySymbols = m_isDecodingMode ? m_workingSymbols : m_currentSymbols;

    if (m_originalLength > 0 && displaySymbols.size() > 0) {
        ImDrawList* canvas_draw_list = ImGui::GetWindowDrawList();
        ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();

        float rightSpacingY = 60.f; 
        float leftSpacingY = 60.f;  
        float totalHeight = (displaySymbols.size() - 1) * rightSpacingY;
        if (m_originalLength > 1 && totalHeight > 0) {
            leftSpacingY = totalHeight / (m_originalLength - 1);
        }

        ImGui::Dummy(ImVec2(0.0f, totalHeight + 100.f)); 

        float leftX = canvas_p0.x + (rightPanelWidth * 0.15f); 
        float rightX = canvas_p0.x + (rightPanelWidth * 0.80f); 
        float startY = canvas_p0.y + 50.f;

        for (size_t i = 0; i < displaySymbols.size(); ++i) {
            ImVec2 rightPos(rightX, startY + i * rightSpacingY);
            for (int sourceIdx : displaySymbols[i].indices) {
                ImVec2 leftPos(leftX, startY + sourceIdx * leftSpacingY); 
                canvas_draw_list->AddLine(leftPos, rightPos, IM_COL32(100, 100, 100, 150), 2.0f);
            }
        }

        for (int i = 0; i < m_originalLength; ++i) {
            ImVec2 pos(leftX, startY + i * leftSpacingY); 
            
            if (!m_isDecodingMode || m_decodedData[i] != -1) {
                canvas_draw_list->AddCircleFilled(pos, 22.f, IM_COL32(46, 204, 113, 255)); 
                char label[2] = { m_isDecodingMode ? (char)m_decodedData[i] : m_currentText[i], '\0' };
                ImVec2 textSize = ImGui::CalcTextSize(label);
                canvas_draw_list->AddText(ImVec2(pos.x - textSize.x / 2, pos.y - textSize.y / 2), IM_COL32(255, 255, 255, 255), label);
            } else {
                canvas_draw_list->AddCircle(pos, 22.f, IM_COL32(150, 150, 150, 255), 0, 2.0f); 
                char label[2] = { '?', '\0' };
                ImVec2 textSize = ImGui::CalcTextSize(label);
                canvas_draw_list->AddText(ImVec2(pos.x - textSize.x / 2, pos.y - textSize.y / 2), IM_COL32(150, 150, 150, 255), label);
            }

            ImVec2 rectMin(pos.x - 22.f, pos.y - 22.f);
            ImVec2 rectMax(pos.x + 22.f, pos.y + 22.f);
            if (ImGui::IsMouseHoveringRect(rectMin, rectMax)) {
                if (!m_isDecodingMode || m_decodedData[i] != -1) {
                    char c = m_isDecodingMode ? (char)m_decodedData[i] : m_currentText[i];
                    std::string binStr = std::bitset<8>(c).to_string();
                    ImGui::SetTooltip("Character: '%c'\nBinary: %s", c, binStr.c_str());
                } else {
                    ImGui::SetTooltip("Status: Unknown (waiting for decoding)");
                }
            }
        }

        for (size_t i = 0; i < displaySymbols.size(); ++i) {
            ImVec2 pos(rightX, startY + i * rightSpacingY);
            ImU32 color;
            
            bool isCorrupted = (LTCode::calculateChecksum(displaySymbols[i].value, displaySymbols[i].indices) != displaySymbols[i].checksum);

            if (isCorrupted && !m_isDecodingMode) {
                color = IM_COL32(231, 76, 60, 255); 
            } else if (displaySymbols[i].indices.size() == 0) {
                color = IM_COL32(50, 50, 50, 255); 
            } else if (displaySymbols[i].indices.size() == 1) {
                color = IM_COL32(241, 196, 15, 255); 
            } else {
                color = IM_COL32(52, 152, 219, 255); 
            }
            
            ImVec2 rectMin(pos.x - 22.f, pos.y - 22.f);
            ImVec2 rectMax(pos.x + 22.f, pos.y + 22.f);
            canvas_draw_list->AddRectFilled(rectMin, rectMax, color, 6.f);
            
            if (displaySymbols[i].indices.size() > 0) {
                char label[16]; snprintf(label, sizeof(label), "%02X", displaySymbols[i].value); 
                ImVec2 textSize = ImGui::CalcTextSize(label);
                canvas_draw_list->AddText(ImVec2(pos.x - textSize.x / 2, pos.y - textSize.y / 2), IM_COL32(255, 255, 255, 255), label);
            }

            if (ImGui::IsMouseHoveringRect(rectMin, rectMax) && displaySymbols[i].indices.size() > 0) {
                uint8_t val = displaySymbols[i].value;
                std::string binaryString = std::bitset<8>(val).to_string();
                std::string tooltipText = "Binary Val: " + binaryString + "\nSource Indices: ";
                for (size_t j = 0; j < displaySymbols[i].indices.size(); ++j) {
                    tooltipText += std::to_string(displaySymbols[i].indices[j]);
                    if (j < displaySymbols[i].indices.size() - 1) tooltipText += ", ";
                }
                
                if (isCorrupted && !m_isDecodingMode) {
                    tooltipText += "\nChecksum mismatch (packet corrupted)";
                }
                
                ImGui::SetTooltip("%s", tooltipText.c_str());
            }
        }
    }
    ImGui::End();
}

#ifdef _WIN32
std::string VisualizerApp::openFileDialog() {
    OPENFILENAMEA ofn; CHAR szFile[260] = {0}; ZeroMemory(&ofn, sizeof(OPENFILENAMEA));
    ofn.lStructSize = sizeof(OPENFILENAMEA); ofn.hwndOwner = NULL; ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile); ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1; ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn) == TRUE) return std::string(ofn.lpstrFile); return "";
}
std::string VisualizerApp::saveFileDialog() {
    OPENFILENAMEA ofn; CHAR szFile[260] = {0}; ZeroMemory(&ofn, sizeof(OPENFILENAMEA));
    ofn.lStructSize = sizeof(OPENFILENAMEA); ofn.hwndOwner = NULL; ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile); ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1; ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (GetSaveFileNameA(&ofn) == TRUE) return std::string(ofn.lpstrFile); return "";
}
#else
std::string VisualizerApp::openFileDialog() { return ""; }
std::string VisualizerApp::saveFileDialog() { return ""; }
#endif

std::string VisualizerApp::loadTextFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return "";
    std::stringstream buffer; buffer << file.rdbuf(); return buffer.str();
}
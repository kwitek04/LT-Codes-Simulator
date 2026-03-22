# LT Codes Visualizer & Simulator

An interactive simulation environment for Luby Transform (LT) Codes, also known as Fountain Codes. Built from scratch in C++ using SFML and Dear ImGui.

This project demonstrates the core concepts of forward error correction (FEC) used in data transmission and storage. It allows users to encode data, simulate packet losses, and observe the decoding process in real-time.

![Main Application Interface](docs/screenshots/main_interface.png)

## Features

* **Encoding and decoding implementation:** Complete algorithmic logic for Encoding (Robust Soliton Distribution, XOR logic) and Decoding of digital data.
* **Real-time graph visualization:** Dynamic generation of graphs representing source nodes and encoded packets.
* **Packet loss simulation:** Adjustable error rate slider to simulate lossy channels. The modulo-256 checksum mismatch mechanism detect and drop corrupted packets automatically.
* **Object oriented architecture:** Clean separation between the pure mathematical logic (LTCode class) and the presentation layer (VisualizerApp class).

## Technology Stack

* **Language:** C++17
* **Build System:** CMake
* **GUI:** SFML, Dear ImGui 

## How LT Codes works?

LT Codes are a class of erasure codes. Instead of asking for lost packets to be retransmitted, the sender acts as a "fountain," continuously emitting encoded packets. The receiver can decode the entire message once they collect any set of packets slightly larger than the original message size.

* **Encoding:** For each packet, a random degree is chosen using the Robust Soliton Distribution. The packet's value is the XOR sum of d randomly selected source bytes. To ensure data integrity, a modulo-256 checksum is calculated by summing the data byte and its neighbor indices.
* **Transmission:** Packets are sent over a channel. In this simulator, you can inject transmission errors to test the algorithm's resilience.
* **Decoding:** The decoding algorithm searches for degree-1 packets, extracts the original byte, and XORs that byte out of all other packets that depend on it. This process repeats until all nodes are solved.

![Decoding Process](docs/screenshots/decoding_process.png)

## Building and Running

### Build Instructions

```bash
# 1. Clone the repository
git clone https://github.com/kwitek04/LT-Codes-Simulator.git
cd LT-Codes-Simulator

# 2. Create a build directory
mkdir build
cd build

# 3. Generate build files and compile
cmake ..
cmake --build .

# 4. Run the application
.\LTCode
```

## Usage Guide

* **Encode Data:** Use the Manual Input section to write text to encode, or load a text file from your disk.
* **Adjust Redundancy:** Use the slider to increase the number of generated packets.
* **Simulate Loss:** Use the Drop Rate slider and click _Simulate packet loss_ to simulate loss of generated packets. Corrupted packets will be highlighted in red and subsequently discarded by the decoder.
* **Decode:**  Open decoding visualization to watch how decoding algorithm works step by step or click _Load file & decode_ to instantly recover a message from a file with coded data.

## License

This project is open-source and available under the MIT License.

---
*Created as an academic project to explore C++ engineering, algorithm design, and the mathematical properties of Luby Transform codes.*
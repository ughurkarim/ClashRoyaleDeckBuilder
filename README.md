# ⚔️ Clash Royale Deck Builder

A desktop Clash Royale deck builder and analyzer built with C++ and Qt. Users can create eight-card decks, manage Evolutions and Champions, track average elixir, and evaluate their deck across attack, defense, synergy, and free-to-play viability.

## 🛠️ Tech Stack

* C++17
* Qt Widgets
* Qt Model/View
* CMake
* JSON
* nlohmann/json
* Qt Resource System

## ✨ Features

* Searchable Clash Royale card library
* Eight-card deck builder
* Automatic average elixir calculation
* Card Evolution support
* Champion deck restrictions
* Duplicate card prevention
* Deck scoring for attack, defense, synergy, and F2P
* Detailed feedback explaining weaknesses in each score
* Card data and artwork loaded from structured JSON

## 🎮 What Users Can Do

Users can select cards from the card library to create a complete Clash Royale deck.

Each deck is analyzed as it changes. The application calculates average elixir and evaluates the deck based on its card roles, spell coverage, defensive options, cycle cost, rarity, Evolutions, and overall composition.

Users can also:

* Search for cards by name
* Replace or remove cards from the deck
* Enable Evolution slots
* Use eligible Evolution versions of cards
* View attack, defense, synergy, and F2P scores
* Select a score to see what is hurting the deck
* Experiment with different deck combinations and compare the results

## 🧩 The Process

I started by organizing the card data in JSON, including each card's name, elixir cost, rarity, artwork, gameplay tags, and Evolution availability.

I created a repository layer to load and parse the card data, then used Qt's model/view system to display the card collection and handle search and selection.

The deck uses eight reusable deck slot widgets. The main window manages the current deck, prevents duplicate cards, handles Champion and Evolution rules, and recalculates average elixir whenever the deck changes.

Once the core deck builder was working, I added the analysis system. Cards are assigned gameplay tags such as win condition, building, tank, air defense, and spell type. The scoring logic uses those tags along with elixir cost, rarity, and overall deck composition to evaluate the deck across attack, defense, synergy, and F2P.

I used CMake to configure the C++/Qt project and Qt's resource system to package the card data and artwork with the application.

## 📚 What I Learned

This project gave me more experience working with C++ and Qt while structuring a desktop application beyond a single interface.

I learned how to:

* Work with Qt signals and slots
* Use Qt's model/view architecture
* Create reusable custom widgets
* Separate application data from UI logic
* Parse structured JSON data in C++
* Manage shared state across UI components
* Implement game-specific rules and validation
* Design a scoring system around card attributes and deck composition
* Configure and build a C++ project with CMake

One of the main challenges was keeping the deck state synchronized with the interface while handling duplicate cards, Champions, Evolutions, and live deck analysis.

## 🚀 How to Run the Project

### 📋 Requirements

* CMake 3.16+
* C++17-compatible compiler
* Qt 5 or Qt 6
* Qt Widgets
* Qt Linguist Tools

### 📥 Clone the Repository

```bash
git clone https://github.com/ughurkarim/ClashRoyaleDeckBuilder.git
cd ClashRoyaleDeckBuilder
```

### ⚙️ Configure

```bash
cmake -S . -B build
```

### 🔨 Build

```bash
cmake --build build
```

The project can also be opened directly in Qt Creator using `CMakeLists.txt`.

## 🎥 Video

[![Clash Royale Deck Builder Demo](https://img.youtube.com/vi/HkP-oIaV3Xc/maxresdefault.jpg)](https://www.youtube.com/watch?v=HkP-oIaV3Xc)

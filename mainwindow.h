#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QHash>
#include <QSet>
#include <QModelIndex>

#include "CardListModel.hpp"
#include "CardRepository.hpp"
#include "DeckSlotWidget.hpp"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    // Make the analyzer bars clickable
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // ===== UI & data =====
    Ui::MainWindow *ui = nullptr;
    CardListModel* m_cardModel = nullptr;
    QVector<Card>  m_cards;

    // ===== Deck state =====
    QVector<DeckSlotWidget*> m_deckSlots;   // 8 deck slots
    QHash<QString,int>       m_cardInSlot;  // cardName -> slot index (enforces uniqueness)

    // ===== Analyzer types =====
    enum class ScoreKind { Attack, Defense, Synergy, F2P };

    struct DeckScores {
        int attack=0, defense=0, synergy=0, f2p=0;
        double avgElixir=0.0; int cycle4=0, filled=0;

        // counters used by heuristics
        int antiAir=0, smallSpell=0, mediumSpell=0, heavySpell=0;
        int cheapCycle=0, heavyCount=0, evoCount=0, championCount=0;
        bool hasWincon=false, hasBuilding=false, hasTank=false;

        // per-category issues (shown on click)
        QStringList attackIssues, defenseIssues, synergyIssues, f2pIssues;
    };

private:
    // ----- helpers -----
    void setupDeckGrid();                // builds a QGridLayout inside deckArea and adds 8 slots
    void wireSignals();                  // connects slot clicks, checkboxes, etc.
    void syncEvoSlotsFromCheckbox();     // toggles evo behavior on slots
    void recalcAvgElixir();              // updates average cost and calls analyzeDeck()
    void analyzeDeck();                  // computes scores + updates UI
    int  indexOfSlot(DeckSlotWidget* s) const;

    // Analyzer helpers
    DeckScores computeScores(QStringList& caption) const;
    void updateBarsAndWords(const DeckScores& s);
    void showIssues(ScoreKind kind);

    DeckScores lastScores_;              // cached results for click popups

    // Champion rule helpers
    bool isChampion(const Card& c) const;
    bool deckHasChampionExcept(DeckSlotWidget* except) const;

    // ----- picker helpers (dialog-based) -----
    const Card* findCardByName(const QString& name) const;
    void openPickerFor(DeckSlotWidget* slot);
};

#endif // MAINWINDOW_H

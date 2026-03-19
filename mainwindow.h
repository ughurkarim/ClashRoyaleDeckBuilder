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
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    Ui::MainWindow *ui = nullptr;
    CardListModel* m_cardModel = nullptr;
    QVector<Card>  m_cards;

    QVector<DeckSlotWidget*> m_deckSlots;
    QHash<QString,int>       m_cardInSlot;

    enum class ScoreKind { Attack, Defense, Synergy, F2P };

    struct DeckScores {
        int attack=0, defense=0, synergy=0, f2p=0;
        double avgElixir=0.0; int cycle4=0, filled=0;

        int antiAir=0, smallSpell=0, mediumSpell=0, heavySpell=0;
        int cheapCycle=0, heavyCount=0, evoCount=0, championCount=0;
        bool hasWincon=false, hasBuilding=false, hasTank=false;

        QStringList attackIssues, defenseIssues, synergyIssues, f2pIssues;
    };

private:
    void setupDeckGrid();
    void wireSignals();
    void syncEvoSlotsFromCheckbox();
    void recalcAvgElixir();
    void analyzeDeck();
    int  indexOfSlot(DeckSlotWidget* s) const;

    DeckScores computeScores(QStringList& caption) const;
    void updateBarsAndWords(const DeckScores& s);
    void showIssues(ScoreKind kind);

    DeckScores lastScores_;

    bool isChampion(const Card& c) const;
    bool deckHasChampionExcept(DeckSlotWidget* except) const;

    const Card* findCardByName(const QString& name) const;
    void openPickerFor(DeckSlotWidget* slot);
};

#endif

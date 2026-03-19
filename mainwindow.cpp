#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QGridLayout>
#include <QListView>
#include <QSet>
#include <QDebug>
#include <QProgressBar>
#include <QLabel>
#include <QMessageBox>
#include <QEvent>
#include <algorithm>

#include "CardPickerDialog.hpp"

// ---------- Helpers to normalize tags ----------
static inline QString normTag(const QString& s) {
    QString t = s.trimmed().toLower();
    t.replace('-', '_');
    return t;
}
static inline bool tagIn(const QString& t, std::initializer_list<const char*> alts) {
    for (auto a : alts) if (t == a) return true;
    return false;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Make analyzer bars clickable
    if (ui->attackBar)  ui->attackBar->installEventFilter(this);
    if (ui->defenseBar) ui->defenseBar->installEventFilter(this);
    if (ui->synergyBar) ui->synergyBar->installEventFilter(this);
    if (ui->f2pBar)     ui->f2pBar->installEventFilter(this);

    // Restore visible labels that name the bars
    if (ui->attackWord)  { ui->attackWord->setVisible(true);  ui->attackWord->setText(tr("Attack")); }
    if (ui->defenseWord) { ui->defenseWord->setVisible(true); ui->defenseWord->setText(tr("Defense")); }
    if (ui->synergyWord) { ui->synergyWord->setVisible(true); ui->synergyWord->setText(tr("Synergy")); }
    if (ui->f2pWord)     { ui->f2pWord->setVisible(true);     ui->f2pWord->setText(tr("F2P")); }

    // 1) Build deck grid
    setupDeckGrid();

    // 2) Load cards + list view
    m_cards = CardRepository::loadFromJson(":/assets/assets/data/cards.json");
    m_cardModel = new CardListModel(this);
    m_cardModel->setCards(m_cards);

    ui->cardListView->setModel(m_cardModel);
    ui->cardListView->setViewMode(QListView::IconMode);
    ui->cardListView->setResizeMode(QListView::Adjust);
    ui->cardListView->setUniformItemSizes(true);
    ui->cardListView->setWrapping(true);
    ui->cardListView->setSpacing(8);
    ui->cardListView->setIconSize(QSize(96, 96));
    ui->cardListView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->cardListView->setDragEnabled(false);
    ui->cardListView->setAcceptDrops(false);
    ui->cardListView->setDropIndicatorShown(false);

    // 3) Wire signals
    wireSignals();

    // 4) Apply evo-slot state (first two slots)
    syncEvoSlotsFromCheckbox();

    // 5) Initial analysis
    recalcAvgElixir();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ======================= helpers =======================

void MainWindow::setupDeckGrid()
{
    auto *grid = new QGridLayout(ui->deckArea);
    grid->setContentsMargins(5,5,5,5);
    grid->setSpacing(10);

    grid->setRowStretch(0, 1);
    grid->setRowStretch(1, 1);
    for (int col = 0; col < 4; ++col) grid->setColumnStretch(col, 1);

    m_deckSlots.reserve(8);
    for (int i = 0; i < 8; ++i) {
        auto *slot = new DeckSlotWidget(/*evoSlot=*/false, ui->deckArea);
        grid->addWidget(slot, i / 4, i % 4);
        m_deckSlots.push_back(slot);
    }
}

void MainWindow::wireSignals()
{
    connect(ui->showEvoCheckBox, &QCheckBox::toggled,
            m_cardModel, &CardListModel::setShowEvo);

    connect(ui->enableEvoCheckBox, &QCheckBox::toggled,
            this, &MainWindow::syncEvoSlotsFromCheckbox);

    for (auto* slot : m_deckSlots) {
        // Enforce 1 Champion even on drops
        connect(slot, &DeckSlotWidget::dropped, this,
                [this](DeckSlotWidget* s, const Card& c) {
                    if (isChampion(c) && deckHasChampionExcept(s)) {
                        QMessageBox::warning(this, tr("Champion limit"),
                                             tr("You can only have one Champion in a deck."));
                        s->clearCard();
                        return;
                    }

                    const int i = indexOfSlot(s);
                    if (i < 0) return;

                    // Uniqueness: if card used elsewhere, clear the other slot
                    if (m_cardInSlot.contains(c.cardName) && m_cardInSlot[c.cardName] != i) {
                        int otherIdx = m_cardInSlot[c.cardName];
                        if (otherIdx >= 0 && otherIdx < m_deckSlots.size())
                            m_deckSlots[otherIdx]->clearCard();
                    }

                    m_cardInSlot[c.cardName] = i;
                    recalcAvgElixir();
                });

        connect(slot, &DeckSlotWidget::cleared, this,
                [this](DeckSlotWidget* s) {
                    if (s->hasCard()) {
                        m_cardInSlot.remove(s->card().cardName);
                    } else {
                        const int i = indexOfSlot(s);
                        if (i >= 0) {
                            auto it = std::find_if(m_cardInSlot.begin(), m_cardInSlot.end(),
                                                   [i](int idx){ return idx == i; });
                            if (it != m_cardInSlot.end()) m_cardInSlot.erase(it);
                        }
                    }
                    recalcAvgElixir();
                });

        connect(slot, &DeckSlotWidget::clicked, this, &MainWindow::openPickerFor);
    }
}

void MainWindow::syncEvoSlotsFromCheckbox()
{
    const bool enabled = ui->enableEvoCheckBox->isChecked();
    if (m_deckSlots.size() >= 2) {
        m_deckSlots[0]->setEvoSlot(enabled);
        m_deckSlots[1]->setEvoSlot(enabled);
    }
}

void MainWindow::recalcAvgElixir()
{
    double sum = 0.0;
    int count = 0;
    for (auto* s : m_deckSlots) {
        if (s->hasCard()) {
            sum += s->card().elixir;
            ++count;
        }
    }
    const double avg = (count > 0) ? (sum / count) : 0.0;

    if (ui->avgElixirLabel) {
        ui->avgElixirLabel->setText(
            QStringLiteral("Avg Elixir: %1").arg(QString::number(avg, 'f', 2))
            );
        analyzeDeck();
    }
}

// ======================= Analyzer =======================

MainWindow::DeckScores MainWindow::computeScores(QStringList& caption) const
{
    DeckScores S;
    QVector<int> costs; costs.reserve(m_deckSlots.size());

    // === Tally for original Attack/Defense/Synergy ===
    for (auto *slot : m_deckSlots) {
        if (!slot->hasCard()) continue;
        const Card& c = slot->card();

        // baseline elixir stats
        S.filled++; S.avgElixir += c.elixir; costs << c.elixir;
        if (c.elixir >= 5) S.heavyCount++;
        if (c.elixir <= 2) S.cheapCycle++;

        if (c.hasEvo) S.evoCount++;
        if (c.rarity == Card::Rarity::Champion) S.championCount++;  // ensure champ counted even if tag missing

        // ----- TAGS: normalize and consider full list -----
        for (const auto& raw : c.tags) {
            const QString t = normTag(raw);

            // Win condition (accept multiple forms incl. your "winCondition")
            if (tagIn(t, {"wincondition"}))
                S.hasWincon = true;

            // Building / tank
            if (tagIn(t, {"building"}))    S.hasBuilding = true;
            if (tagIn(t, {"tank","minitank"})) S.hasTank = true;  // treat miniTank as a light tank

            // Anti-air: only count proper anti-air tag (don't confuse with "air" troop)
            if (tagIn(t, {"airdefense", "airandground"})) S.antiAir++;

            // Spells
            if (tagIn(t, {"smallspell"}))  S.smallSpell++;       // zap/log/arrows, reset like zap
            if (tagIn(t, {"mediumspell"}))         S.mediumSpell++;
            if (tagIn(t, {"heavyspell"}))          S.heavySpell++;
            if (tagIn(t, {"champion"}))            S.championCount++;

            // Cycle helpers
            if (tagIn(t, {"cycle","cheapcycle","lowcost"})) S.cheapCycle++;

            // --- We record the rest for completeness (not directly used in scores) ---
            // air, air_and_ground, bait, buff, control, death_damage, direct_damage,
            // distractor, ground, ground_defense, knockback, melee, mini_swarm,
            // ranged, spawn, spawn_clear, spell, splash, support, swarm, swarm_control, troop
            // S.allTags.insert(t); // keep a record in case you later want to expose/details
        }
    }

    if (S.filled > 0) S.avgElixir /= S.filled;
    std::sort(costs.begin(), costs.end());
    S.cycle4 = 0; for (int i=0; i<qMin(4, costs.size()); ++i) S.cycle4 += costs[i];

    // Champion “cycle buff”: deck effectively cycles ~3 elixir faster when a champ is present
    int effectiveCycle = S.cycle4 - ((S.championCount > 0) ? 3 : 0);
    if (effectiveCycle < 0) effectiveCycle = 0;

    // === Attack (0..100) — original behavior w/ effective cycle ===
    int atk = 0;
    if (S.hasWincon) atk += 45; else S.attackIssues << "No clear win condition.";
    atk += qMin(2, S.smallSpell) * 10;
    atk += (S.mediumSpell>0 ? 10 : 0);
    if (effectiveCycle <= 12)      atk += 15;
    else if (effectiveCycle <= 14) atk += 8;
    else S.attackIssues << "Slow cycle for offense (effective 4-card cycle > 14).";
    if (S.smallSpell == 0) S.attackIssues << "No small spell to support pushes.";
    S.attack = qBound(0, atk, 100);

    // === Defense (0..100) — original behavior ===
    int def = 0;
    def += qMin(3, S.antiAir) * 15;
    if (S.antiAir < 2) S.defenseIssues << "Not enough reliable anti-air units.";
    if (S.hasBuilding) def += 20; else S.defenseIssues << "No defensive building.";
    if (S.hasTank) def += 10; else S.defenseIssues << "No tank/soak unit for defense.";
    if (S.mediumSpell>0 || S.heavySpell>0) def += 10;
    def += qMin(3, S.cheapCycle) * 6;
    if (S.heavyCount >= 4) { def -= 15; S.defenseIssues << "Too many heavy cards (≥4 cost 5+)."; }
    S.defense = qBound(0, def, 100);

    // === Synergy (0..100) — original behavior w/ effective cycle ===
    int syn = 0;
    if (S.hasWincon && (S.smallSpell>0 || S.mediumSpell>0)) syn += 35;
    else S.synergyIssues << "Win-con lacks proper spell support.";
    if (S.hasBuilding && S.antiAir>=2) syn += 15;
    if (effectiveCycle <= 13) syn += 20; else S.synergyIssues << "Cycle is slow for synergy.";
    if (S.avgElixir >= 2.6 && S.avgElixir <= 4.6) syn += 15;
    if (S.heavyCount >= 4) { syn -= 15; S.synergyIssues << "Curve is top-heavy."; }
    S.synergy = qBound(0, syn, 100);

    // === F2P: rarity + ACTIVE evos only ===
    int activeEvos = 0;
    const bool evoEnabled = ui->enableEvoCheckBox && ui->enableEvoCheckBox->isChecked();
    if (evoEnabled) {
        for (auto* s : m_deckSlots) {
            if (!s->hasCard()) continue;
            if (s->isEvoSlot() && s->card().hasEvo) ++activeEvos;
        }
    }

    auto rarityPenalty = [](Card::Rarity r)->int {
        switch (r) {
        case Card::Rarity::Champion:  return 6;
        case Card::Rarity::Legendary: return 4;
        case Card::Rarity::Epic:      return 2;
        case Card::Rarity::Rare:      return 1;
        case Card::Rarity::Common:    return 0;
        }
        return 0;
    };

    int raritySum = 0;
    for (auto *slot : m_deckSlots) {
        if (!slot->hasCard()) continue;
        raritySum += rarityPenalty(slot->card().rarity);
    }

    int f2p = 100;
    f2p -= qMin(60, raritySum * 5);
    f2p -= activeEvos * 8;
    S.f2p = qBound(0, f2p, 100);

    if (!evoEnabled) S.f2pIssues << tr("Evolutions disabled.");
    else             S.f2pIssues << tr("Active Evolutions: %1").arg(activeEvos);

    // === Caption (clean; no duplicate Avg Elixir, no cycle text) ===
    QStringList cap;
    cap << tr("Click a bar for details.");
    caption = cap;

    return S;
}

void MainWindow::updateBarsAndWords(const DeckScores& s)
{
    auto setBar = [](QProgressBar* b, int v){
        if (!b) return;
        b->setRange(0,100); b->setValue(v); b->setTextVisible(false);
        const QString color = (v < 35) ? "#e05252" : (v < 70) ? "#e0b652" : "#50b86b";
        b->setStyleSheet(QString(
                             "QProgressBar{background:#222;border:1px solid #444;border-radius:4px;height:10px;}"
                             "QProgressBar::chunk{background:%1;}").arg(color));
    };

    setBar(ui->attackBar,  s.attack);
    setBar(ui->defenseBar, s.defense);
    setBar(ui->synergyBar, s.synergy);
    setBar(ui->f2pBar,     s.f2p);

    // Names of bars are shown by the static labels we restored above.
}

void MainWindow::analyzeDeck()
{
    QStringList cap;
    lastScores_ = computeScores(cap);
    ui->analysisLabel->setWordWrap(true);
    ui->analysisLabel->setText(cap.join("\n"));
    updateBarsAndWords(lastScores_);
}

// ======================= Utils =======================

int MainWindow::indexOfSlot(DeckSlotWidget* s) const
{
    for (int i = 0; i < m_deckSlots.size(); ++i)
        if (m_deckSlots[i] == s) return i;
    return -1;
}

// ================== click-to-pick helpers ==================

const Card* MainWindow::findCardByName(const QString& name) const
{
    for (const auto& c : m_cards)
        if (c.cardName == name) return &c;
    return nullptr;
}

bool MainWindow::isChampion(const Card& c) const {
    // Champion if rarity says so OR tag says so (back-compat)
    return (c.rarity == Card::Rarity::Champion) ||
           c.tags.contains("champion", Qt::CaseInsensitive);
}

bool MainWindow::deckHasChampionExcept(DeckSlotWidget* except) const {
    for (auto* s : m_deckSlots) {
        if (s == except || !s->hasCard()) continue;
        if (isChampion(s->card())) return true;
    }
    return false;
}

void MainWindow::openPickerFor(DeckSlotWidget* slot)
{
    QSet<QString> used;
    for (auto it = m_cardInSlot.begin(); it != m_cardInSlot.end(); ++it)
        used.insert(it.key());

    const QString currentName = slot->hasCard() ? slot->card().cardName : QString();

    CardPickerDialog dlg(m_cardModel, this);
    dlg.setUsed(used);
    dlg.setCurrentAllowed(currentName);

    if (dlg.exec() != QDialog::Accepted) return;

    const QString chosen = dlg.selectedCardName();
    const Card* picked = findCardByName(chosen);
    if (!picked) return;

    // Only one Champion in the deck (picker path)
    if (isChampion(*picked) && deckHasChampionExcept(slot)) {
        QMessageBox::warning(this, tr("Champion limit"),
                             tr("You can only have one Champion in a deck."));
        return;
    }

    if (slot->hasCard())
        m_cardInSlot.remove(slot->card().cardName);

    if (m_cardInSlot.contains(picked->cardName)) {
        const int otherIdx = m_cardInSlot.value(picked->cardName);
        if (otherIdx >= 0 && otherIdx < m_deckSlots.size() && m_deckSlots[otherIdx] != slot) {
            m_deckSlots[otherIdx]->clearCard();
        }
    }

    const bool showEvoHere = slot->isEvoSlot() && picked->hasEvo && !picked->evoImagePath.isEmpty();
    slot->setCard(*picked, showEvoHere);

    m_cardInSlot[picked->cardName] = indexOfSlot(slot);
    recalcAvgElixir();
}

// ======================= Clickable bars =======================

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonRelease) {
        if (auto *w = qobject_cast<QWidget*>(watched)) {
            const QString n = w->objectName();
            if (n=="attackBar")  { showIssues(ScoreKind::Attack);  return true; }
            if (n=="defenseBar") { showIssues(ScoreKind::Defense); return true; }
            if (n=="synergyBar") { showIssues(ScoreKind::Synergy); return true; }
            if (n=="f2pBar")     { showIssues(ScoreKind::F2P);     return true; }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::showIssues(ScoreKind kind)
{
    QString title, body;
    auto bullets = [](const QStringList& xs){
        if (xs.isEmpty()) return QString("No major issues detected.");
        QString out; for (const auto& s : xs) out += "• " + s + "<br/>";
        return out;
    };
    switch (kind) {
    case ScoreKind::Attack:  title = tr("Attack (%1)").arg(lastScores_.attack);
        body  = bullets(lastScores_.attackIssues); break;
    case ScoreKind::Defense: title = tr("Defense (%1)").arg(lastScores_.defense);
        body  = bullets(lastScores_.defenseIssues); break;
    case ScoreKind::Synergy: title = tr("Synergy (%1)").arg(lastScores_.synergy);
        body  = bullets(lastScores_.synergyIssues); break;
    case ScoreKind::F2P:     title = tr("F2P (%1)").arg(lastScores_.f2p);
        body  = bullets(lastScores_.f2pIssues); break;
    }
    QMessageBox box(this);
    box.setWindowTitle(title);
    box.setTextFormat(Qt::RichText);
    box.setIcon(QMessageBox::Information);
    box.setText(body);
    box.exec();
}

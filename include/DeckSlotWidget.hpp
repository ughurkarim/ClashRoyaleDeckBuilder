#ifndef DECKSLOTWIDGET_HPP
#define DECKSLOTWIDGET_HPP

#include <QLabel>
#include "Card.hpp"

class DeckSlotWidget : public QLabel {
    Q_OBJECT
public:
    explicit DeckSlotWidget(bool evoSlot, QWidget* parent = nullptr);

    void setCard(const Card& card, bool showEvoForThisSlot);
    void clearCard();

    bool hasCard() const { return m_hasCard; }
    Card card()   const { return m_card; }

    bool isEvoSlot() const { return m_isEvoSlot; }
    void setEvoSlot(bool enabled);

    int elixir() const { return m_hasCard ? m_card.elixir : 0; }


signals:
    void dropped(DeckSlotWidget* slot, const Card& card);
    void cleared(DeckSlotWidget* slot);
    void clicked(DeckSlotWidget* self);


protected:
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    void refreshPixmap();

    bool  m_isEvoSlot = false;
    bool  m_hasCard   = false;
    bool  m_showEvo   = false;   // per-slot show flag (true when slot is evo)
    Card  m_card;
    QLabel* m_elixirBadge = nullptr;
};

#endif // DECKSLOTWIDGET_HPP

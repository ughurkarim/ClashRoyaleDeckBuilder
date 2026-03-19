#include "DeckSlotWidget.hpp"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPixmap>
#include <QMouseEvent>
#include <QJsonArray>

static const char* kCardMime = "application/x-card-json";

DeckSlotWidget::DeckSlotWidget(bool evoSlot, QWidget* parent)
    : QLabel(parent), m_isEvoSlot(evoSlot)
{
    setAcceptDrops(true);
    setAlignment(Qt::AlignCenter);
    setFrameShape(QFrame::Box);
    setMinimumSize(100, 140);

    setEvoSlot(m_isEvoSlot); // also sets the style sheet
    setText("Empty");
    m_elixirBadge = new QLabel(this);
    m_elixirBadge->setStyleSheet("background:#222; color:#fff; border-radius:9px; padding:0 6px; font-weight:bold;");
    m_elixirBadge->move(width()-30, height()-22); // rough anchor; adjusted in resizeEvent
    m_elixirBadge->hide();
}

void DeckSlotWidget::setEvoSlot(bool enabled) {
    m_isEvoSlot = enabled;
    m_showEvo   = enabled; // when slot is evo, display evo art if available
    if (m_isEvoSlot)
        setStyleSheet("background: rgba(100,200,255,0.15); border: 1px solid #5aa;");
    else
        setStyleSheet("background: rgba(255,255,255,0.05); border: 1px solid #666;");
    refreshPixmap();
}

void DeckSlotWidget::setCard(const Card& card, bool showEvoForThisSlot) {
    m_card    = card;
    m_hasCard = true;
    m_showEvo = showEvoForThisSlot;
    setText({});
    refreshPixmap();
    m_elixirBadge->setText(QString::number(card.elixir));
    m_elixirBadge->show();
}

void DeckSlotWidget::clearCard() {
    m_hasCard = false;
    m_card    = Card();
    setPixmap(QPixmap());
    setText("Empty");
    if (m_elixirBadge) m_elixirBadge->hide();
}

void DeckSlotWidget::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasFormat(kCardMime)) {
        e->acceptProposedAction();
    }
}

// DeckSlotWidget.cpp
void DeckSlotWidget::dropEvent(QDropEvent* e) {
    if (!e->mimeData()->hasFormat(kCardMime)) return;

    const QByteArray bytes = e->mimeData()->data(kCardMime);
    const auto doc = QJsonDocument::fromJson(bytes);
    if (!doc.isObject()) return;

    const auto o = doc.object();

    Card c;
    c.cardName     = o.value("name").toString();
    c.elixir       = o.value("elixir").toInt();
    c.imagePath    = o.value("image").toString();
    c.hasEvo       = o.value("hasEvo").toBool();
    c.evoImagePath = o.value("evoImage").toString();

    // NEW: rarity
    c.rarity       = Card::rarityFromString(o.value("rarity").toString());

    // tags
    if (o.contains("tags") && o["tags"].isArray()) {
        const auto arr = o["tags"].toArray();
        for (const auto& v : arr) c.tags << v.toString();
    }

    const bool showEvoHere = m_isEvoSlot && c.hasEvo && !c.evoImagePath.isEmpty();
    setCard(c, showEvoHere);

    e->acceptProposedAction();
    emit dropped(this, m_card);
}

void DeckSlotWidget::resizeEvent(QResizeEvent* e) {
    QLabel::resizeEvent(e);
    refreshPixmap();
    if (m_elixirBadge) {
        m_elixirBadge->move(width()-m_elixirBadge->width()-6, height()-m_elixirBadge->height()-6);
    }
}

void DeckSlotWidget::refreshPixmap() {
    if (!m_hasCard) return;
    const QString path = m_card.getImage(m_showEvo && m_isEvoSlot);
    if (!path.isEmpty()) {
        setPixmap(QPixmap(path).scaled(size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void DeckSlotWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::RightButton && m_hasCard) {
        // optional: no longer allow clearing to empty
        // clearCard(); emit cleared(this);  // <- remove if you never want empty
        emit clicked(this);                 // open picker instead
    } else if (e->button() == Qt::LeftButton) {
        emit clicked(this);                 // open picker
    } else {
        QLabel::mousePressEvent(e);
    }
}

#include "CardListModel.hpp"
#include <QIcon>
#include <QMimeData>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>

static const char* kCardMime = "application/x-card-json";

CardListModel::CardListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CardListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid())
        return 0;
    return m_cards.size();
}

QVariant CardListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_cards.size())
        return {};

    const Card &c = m_cards[index.row()];

    switch (role) {
    case Qt::DisplayRole:
        return c.cardName;
    case Qt::DecorationRole: {
        // Show evo art in the list if globally toggled AND available.
        const QString path = c.getImage(m_showEvo);
        QIcon icon(path);
        if (!icon.isNull()) return icon;
        // Fallback to base art if evo image missing
        return QIcon(c.imagePath);
    }
    default:
        return {};
    }
}

// CardListModel.cpp


void CardListModel::setCards(const QVector<Card> &cards) {
    beginResetModel();
    m_cards = cards;
    endResetModel();
}

const Card* CardListModel::at(int row) const {
    if (row < 0 || row >= m_cards.size()) return nullptr;
    return &m_cards[row];
}

void CardListModel::setShowEvo(bool enabled) {
    if (m_showEvo == enabled) return;
    m_showEvo = enabled;
    if (!m_cards.isEmpty())
        emit dataChanged(index(0,0), index(m_cards.size()-1,0),
                         {Qt::DecorationRole});
}

bool CardListModel::showEvo() const {
    return m_showEvo;
}

#ifndef CARDLISTMODEL_HPP
#define CARDLISTMODEL_HPP

#include <QAbstractListModel>
#include <QVector>
#include <QStringList>
#include "Card.hpp"

class CardListModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit CardListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    void setCards(const QVector<Card> &cards);
    const Card* at(int row) const;

    void setShowEvo(bool enabled);
    bool showEvo() const;

private:
    QVector<Card> m_cards;
    bool m_showEvo = false;
};

#endif

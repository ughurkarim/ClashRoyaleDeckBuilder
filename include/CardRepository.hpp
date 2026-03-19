#ifndef CARDREPOSITORY_HPP
#define CARDREPOSITORY_HPP

#include "Card.hpp"
#include <QVector>


class CardRepository {
public:
    static QVector<Card> loadFromJson(const QString& jsonPath);
};

#endif

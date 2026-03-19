#ifndef CARD_HPP
#define CARD_HPP

#include <QString>
#include <QStringList>

struct Card {
    QString cardName;
    int     elixir = 0;
    QString imagePath;
    bool    hasEvo = false;
    QString evoImagePath;

    QStringList tags;

    enum class Rarity { Common, Rare, Epic, Legendary, Champion };
    Rarity rarity = Rarity::Common;

    static Rarity rarityFromString(const QString& s) {
        const QString t = s.toLower();
        if (t == "champion")  return Rarity::Champion;
        if (t == "legendary") return Rarity::Legendary;
        if (t == "epic")      return Rarity::Epic;
        if (t == "rare")      return Rarity::Rare;
        return Rarity::Common;
    }
    QString rarityString() const {
        switch (rarity) {
        case Rarity::Champion:  return "champion";
        case Rarity::Legendary: return "legendary";
        case Rarity::Epic:      return "epic";
        case Rarity::Rare:      return "rare";
        case Rarity::Common:    return "common";
        }
        return "common";
    }

    QString getImage(bool showEvo) const {
        return (showEvo && hasEvo && !evoImagePath.isEmpty()) ? evoImagePath : imagePath;
    }
};

#endif // CARD_HPP

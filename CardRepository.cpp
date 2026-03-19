#include "CardRepository.hpp"
#include "json.hpp"

#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QDebug>
#include <algorithm>

using json = nlohmann::json;

static QString deriveEvoPathFromBase(const QString& baseImagePath) {
    // Example base: ":/assets/assets/cards/knight.png"
    // We want:      ":/assets/assets/evos/knight_evo.png"
    QFileInfo fi(baseImagePath);
    const QString stem = fi.completeBaseName();                 // "knight" or "baby_dragon"
    const QString candidate1 = QString(":/assets/assets/evos/%1_evo.png").arg(stem);
    const QString candidate2 = QString(":/assets/assets/evos/%1.png").arg(stem + "_evo");

    if (QFile::exists(candidate1)) return candidate1;
    if (QFile::exists(candidate2)) return candidate2;
    return {}; // not found
}

QVector<Card> CardRepository::loadFromJson(const QString& jsonPath) {
    qDebug() << "[CardRepository] Loading JSON:" << jsonPath
             << "exists?" << QFile::exists(jsonPath);

    QVector<Card> out;

    QFile f(jsonPath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[CardRepository] Failed to open:" << jsonPath;
        return out;
    }

    const QByteArray bytes = f.readAll();
    f.close();

    // Parse (throwing version so we can report errors precisely)
    json j;
    try {
        j = json::parse(bytes.constData(),
                        bytes.constData() + bytes.size(),
                        /*callback*/ nullptr,
                        /*allow_exceptions*/ true);
    } catch (const std::exception& e) {
        qWarning() << "[CardRepository] JSON parse error in" << jsonPath << ":" << e.what();
        return out;
    }

    if (!j.is_array()) {
        qWarning() << "[CardRepository] Root is not an array in" << jsonPath;
        return out;
    }

    out.reserve(static_cast<int>(j.size()));

    for (const auto& item : j) {
        if (!item.is_object()) continue;

        Card c;
        c.cardName  = QString::fromStdString(item.value("name", ""));
        c.elixir    = item.value("elixir", 0);
        c.imagePath = QString::fromStdString(item.value("image", ""));

        // NEW: rarity (defaults to "common" if missing)
        const std::string rarityStr = item.value("rarity", std::string("common"));
        c.rarity = Card::rarityFromString(QString::fromStdString(rarityStr));

        // tags[]
        if (item.contains("tags") && item["tags"].is_array()) {
            for (const auto& t : item["tags"]) {
                if (t.is_string())
                    c.tags << QString::fromStdString(t.get<std::string>());
            }
        }

        // --- Evolution support ---
        c.hasEvo = item.value("evo", false);

        // Optional explicit evo image in JSON
        const QString evoImageExplicit =
            QString::fromStdString(item.value("evoImage", std::string{}));

        if (c.hasEvo) {
            if (!evoImageExplicit.isEmpty()) {
                c.evoImagePath = evoImageExplicit;
            } else if (!c.imagePath.isEmpty()) {
                c.evoImagePath = deriveEvoPathFromBase(c.imagePath);
                if (c.evoImagePath.isEmpty()) {
                    qWarning() << "[CardRepository] Evo image NOT FOUND for"
                               << c.cardName << "derived from" << c.imagePath;
                }
            }
        }

        out.push_back(std::move(c));
    }

    // Sort by elixir, then by name (stable presentation in the UI)
    std::sort(out.begin(), out.end(), [](const Card& a, const Card& b) {
        if (a.elixir == b.elixir)
            return a.cardName.localeAwareCompare(b.cardName) < 0;
        return a.elixir < b.elixir;
    });

    // Log a quick summary
    qDebug() << "[CardRepository] Loaded cards:" << out.size();
    int evoCount = 0;
    for (const auto& c : out) {
        if (c.hasEvo && !c.evoImagePath.isEmpty()) ++evoCount;
    }
    qDebug() << "[CardRepository] Cards with evo images resolved:" << evoCount;

    return out;
}

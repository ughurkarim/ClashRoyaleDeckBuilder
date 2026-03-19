#pragma once
#include <QDialog>
#include <QSortFilterProxyModel>
#include <QSet>

class QListView;
class QLineEdit;
class QLabel;
class QDialogButtonBox;
class CardListModel;

class UsedFilter : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit UsedFilter(QObject* parent = nullptr)
        : QSortFilterProxyModel(parent) {}

    void setUsed(const QSet<QString>& used) {
        m_used = used;
        invalidateFilter();
    }

    void setCurrentAllowed(const QString& name) {
        m_current = name;
        invalidateFilter();
    }

    void setSearchText(const QString& t) {
        m_search = t.trimmed();
        invalidateFilter();
    }

protected:
    bool filterAcceptsRow(int srcRow, const QModelIndex& srcParent) const override {
        const QModelIndex idx = sourceModel()->index(srcRow, 0, srcParent);
        const QString name = sourceModel()->data(idx, Qt::DisplayRole).toString();
        if (name.isEmpty()) return false;

        if (name != m_current && m_used.contains(name))
            return false;

        if (!m_search.isEmpty() && !name.contains(m_search, Qt::CaseInsensitive))
            return false;

        return true;
    }

private:
    QSet<QString> m_used;
    QString m_current;
    QString m_search;
};

class CardPickerDialog : public QDialog {
    Q_OBJECT
public:
    explicit CardPickerDialog(CardListModel* model, QWidget* parent = nullptr);

    void setUsed(const QSet<QString>& used);
    void setCurrentAllowed(const QString& name);

    QString selectedCardName() const { return m_selected; }

private:
    QListView*          view_ = nullptr;
    QLineEdit*          search_ = nullptr;
    QLabel*             hint_ = nullptr;
    QDialogButtonBox*   buttons_ = nullptr;
    UsedFilter*         proxy_ = nullptr;
    CardListModel*      model_ = nullptr;

    QString m_selected;

private slots:
    void onAccept();
    void onSearchChanged(const QString& text);
};

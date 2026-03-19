#include "CardPickerDialog.hpp"

#include <QListView>
#include <QLineEdit>
#include <QLabel>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QAbstractItemView>
#include <QIcon>
#include <QModelIndex>

#include "CardListModel.hpp"

CardPickerDialog::CardPickerDialog(CardListModel* model, QWidget* parent)
    : QDialog(parent), proxy_(new UsedFilter(this)), model_(model)
{
    setWindowTitle(tr("Choose a card"));
    setModal(true);
    resize(720, 520);

    // search bar
    search_ = new QLineEdit(this);
    search_->setPlaceholderText(tr("Search cards..."));

    // hint label
    hint_ = new QLabel(tr("Pick a card for this slot. Cards already used in other slots are hidden."), this);

    // list view
    view_ = new QListView(this);
    proxy_->setSourceModel(model_);
    view_->setModel(proxy_);

    view_->setViewMode(QListView::IconMode);
    view_->setResizeMode(QListView::Adjust);
    view_->setUniformItemSizes(true);
    view_->setWrapping(true);
    view_->setSpacing(8);
    view_->setIconSize(QSize(96, 96));
    view_->setSelectionMode(QAbstractItemView::SingleSelection);

    // OK/Cancel
    buttons_ = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons_, &QDialogButtonBox::accepted, this, &CardPickerDialog::onAccept);
    connect(buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // Layout
    auto* top = new QHBoxLayout();
    top->addWidget(search_);
    auto* lay = new QVBoxLayout(this);
    lay->addLayout(top);
    lay->addWidget(hint_);
    lay->addWidget(view_);
    lay->addWidget(buttons_);

    // search behavior
    connect(search_, &QLineEdit::textChanged, this, &CardPickerDialog::onSearchChanged);

    // Double-click selects immediately
    connect(view_, &QListView::doubleClicked, this, [this](const QModelIndex&){
        onAccept();
    });
}

void CardPickerDialog::setUsed(const QSet<QString>& used) {
    proxy_->setUsed(used);
}

void CardPickerDialog::setCurrentAllowed(const QString& name) {
    proxy_->setCurrentAllowed(name);
}

void CardPickerDialog::onSearchChanged(const QString& text) {
    proxy_->setSearchText(text);
}

void CardPickerDialog::onAccept() {
    const QModelIndex idx = view_->currentIndex();
    if (!idx.isValid()) return;

    const QModelIndex src = proxy_->mapToSource(idx);
    const QString name = model_->data(src, Qt::DisplayRole).toString();
    if (name.isEmpty()) return;

    m_selected = name;
    accept();
}

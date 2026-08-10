#include "detailsdialog.h"

#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QLabel>
#include <QScreen>
#include <QScrollArea>
#include <QVBoxLayout>

DetailsDialog::DetailsDialog(const QString &html, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Details"));
    setModal(true);
    setSizeGripEnabled(true);

    auto *label = new QLabel;
    label->setTextFormat(Qt::RichText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setWordWrap(false);               // <-- wichtig!
    label->setText(html);
    // label->adjustSize();
    label->resize(label->sizeHint());

    auto *scroll = new QScrollArea;
    scroll->setWidget(label);
    scroll->setWidgetResizable(false);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *buttons =
        new QDialogButtonBox(QDialogButtonBox::Ok);

    connect(buttons, &QDialogButtonBox::accepted,
            this, &QDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(scroll);
    layout->addWidget(buttons);

    // Größe des eigentlichen Inhalts
    QSize content = label->sizeHint();

    // Bildschirmgröße
    QRect screen =
        QGuiApplication::primaryScreen()->availableGeometry();

    // etwas Platz für Rahmen und Buttons
    int w = qBound(500,
                   content.width() + 40,
                   screen.width() - 100);

    int h = qBound(50,
                   content.height() + buttons->sizeHint().height() + 50,
                   screen.height() - 100);

    resize(w, h);
}

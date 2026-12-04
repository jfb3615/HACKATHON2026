#include "MoleculeViewer.h"
#include "Theme.h"
#include <QLabel>
#include <QVBoxLayout>

MoleculeViewer::MoleculeViewer(QWidget* parent) : QWidget(parent) {
    auto* what = new QLabel("3D VIEW\n\nVISUALIZATION");
    what->setFont(Theme::caps(10));
    what->setAlignment(Qt::AlignCenter);
    _numbers = new QLabel;
    _numbers->setFont(Theme::caps(8));
    _numbers->setAlignment(Qt::AlignCenter);
    auto* layout = new QVBoxLayout(this);
    layout->addStretch(1);
    layout->addWidget(what);
    layout->addSpacing(10);
    layout->addWidget(_numbers);
    layout->addStretch(1);
}

MoleculeViewer::~MoleculeViewer() = default;

double MoleculeViewer::radiusFor(double) {
    return 0.5;
}

void MoleculeViewer::showFrame(const Frame& frame, Colouring) {
    showAtoms(frame.positions, frame.boxLength);
}

void MoleculeViewer::showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength) {
    _scene.setAtomRadius(radiusFor(boxLength));
    _scene.showAtoms(positions, boxLength);
    _numbers->setText(QString("%1 ATOMS   L = %2").arg(positions.size()).arg(boxLength, 0, 'f', 2));
}

#include "OffscreenRenderer.h"
#include "Theme.h"
#include <QPainter>

OffscreenRenderer::OffscreenRenderer(int width, int height) : _width(width), _height(height) {}

OffscreenRenderer::~OffscreenRenderer() = default;

QImage OffscreenRenderer::render(SoNode*, const QColor& background) {
    QImage picture(_width, _height, QImage::Format_RGB32);
    picture.fill(background);
    QPainter painter(&picture);
    painter.setPen(Theme::FAINT);
    painter.setFont(Theme::caps(10));
    painter.drawText(picture.rect(), Qt::AlignCenter, "3D VIEW\n\nVISUALIZATION");
    return picture;
}

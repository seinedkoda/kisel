#include "line.hpp"

Line::Line(QWidget* parent, bool vertically)
    : QFrame(parent)
{
    setFrameShape(vertically ? QFrame::VLine : QFrame::HLine);
}

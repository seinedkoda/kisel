#pragma once

#include <QFrame>

class Line : public QFrame {
    Q_OBJECT

public:
    explicit Line(QWidget* parent = nullptr, bool vertically = false);
};

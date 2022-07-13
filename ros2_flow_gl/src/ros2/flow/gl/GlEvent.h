#pragma once

#include <ros2/flow/data/VisualParams.h>

namespace ros2::flow::gl {

class MouseEvent {
public:

    enum Button {
        None,
        Left,
        Right
    };

    MouseEvent(unsigned x, unsigned y) : m_button(None), m_x(x), m_y(y) {}

    MouseEvent(Button b, unsigned x, unsigned y) : m_button(b), m_x(x), m_y(y) {}

    Button button() { return m_button; }

    void setButton(Button b) { m_button = b; }

    unsigned x() { return m_x; }

    unsigned y() { return m_y; }

private:
    Button m_button;
    unsigned m_x,m_y;
};


class WheelEvent {
public:

    WheelEvent(int d) : m_delta(d) {}

    int delta() { return m_delta; }

private:
    int m_delta;
};

}


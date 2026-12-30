#pragma once
#include <QRect>
#include <algorithm>

// Where a window belongs, frame included, in the part of the screen that no taskbar covers.
// It is moved as little as needed, or to the middle. If it is larger than the room, its title bar still shows.
inline QRect placed(QRect window, const QRect &room, bool middle) {
    if (middle) window.moveCenter(room.center());
    window.moveRight(std::min(window.right(), room.right()));
    window.moveBottom(std::min(window.bottom(), room.bottom()));
    window.moveLeft(std::max(window.left(), room.left()));
    window.moveTop(std::max(window.top(), room.top()));
    return window;
}

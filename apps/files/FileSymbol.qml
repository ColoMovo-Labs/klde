// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Canvas {
    id: root
    property string name
    property color ink: Theme.colors.textPrimary
    implicitWidth: 20
    implicitHeight: 20
    onNameChanged: requestPaint()
    onInkChanged: requestPaint()
    onPaint: {
        const c = getContext("2d");
        c.reset();
        c.scale(width / 24, height / 24);
        c.strokeStyle = ink;
        c.lineWidth = 1.8;
        c.lineCap = "round";
        c.lineJoin = "round";
        c.beginPath();
        if (name === "back" || name === "forward") {
            const x = name === "back" ? 14 : 10;
            const d = name === "back" ? -5 : 5;
            c.moveTo(x, 6);
            c.lineTo(x + d, 12);
            c.lineTo(x, 18);
        } else if (name === "up") {
            c.moveTo(6, 12);
            c.lineTo(12, 6);
            c.lineTo(18, 12);
            c.moveTo(12, 6);
            c.lineTo(12, 19);
        } else if (name === "search") {
            c.arc(10.5, 10.5, 6, 0, Math.PI * 2);
            c.moveTo(15, 15);
            c.lineTo(20, 20);
        } else if (name === "add") {
            c.moveTo(5, 12);
            c.lineTo(19, 12);
            c.moveTo(12, 5);
            c.lineTo(12, 19);
        } else if (name === "more") {
            c.fillStyle = ink;
            for (let x = 5; x <= 19; x += 7) {
                c.moveTo(x + 1.6, 12);
                c.arc(x, 12, 1.6, 0, Math.PI * 2);
            }
            c.fill();
        } else if (name === "menu") {
            for (let y = 6; y <= 18; y += 6) {
                c.moveTo(4, y);
                c.lineTo(20, y);
            }
        } else if (name === "close") {
            c.moveTo(7, 7);
            c.lineTo(17, 17);
            c.moveTo(17, 7);
            c.lineTo(7, 17);
        } else if (name === "path") {
            c.moveTo(4, 7);
            c.lineTo(8, 7);
            c.lineTo(10, 10);
            c.lineTo(20, 10);
            c.lineTo(20, 19);
            c.lineTo(4, 19);
            c.closePath();
        }
        c.stroke();
    }
}

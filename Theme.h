#pragma once
#include <QString>

inline QString appStyleSheet() {
    return QStringLiteral(R"(
        QMainWindow, QWidget {
            background-color: #0f172a;
            color: #e2e8f0;
            font-family: "Segoe UI";
            font-size: 14px;
        }

        QLabel { background: transparent; }

        QLineEdit, QComboBox {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 8px 12px;
            min-height: 22px;
        }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #6366f1; }

        QComboBox::drop-down { border: none; width: 26px; }
        QComboBox QAbstractItemView {
            background-color: #1e293b;
            border: 1px solid #334155;
            selection-background-color: #6366f1;
            outline: none;
        }

        QPushButton {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 10px;
            padding: 8px 18px;
        }
        QPushButton:hover   { background-color: #334155; }
        QPushButton:pressed { background-color: #475569; }
        QPushButton:disabled { color: #64748b; }
#title    { font-size: 30px; font-weight: 600; }
#subtitle { color: #94a3b8; font-size: 14px; }
#rules    { color: #94a3b8; }
#fieldLabel { color: #94a3b8; font-size: 12px; font-weight: 600; }

#card {
    background-color: #1e293b;
    border: 1px solid #334155;
    border-radius: 16px;
}
#card QLineEdit, #card QComboBox { background-color: #0f172a; }

#primaryButton {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #6366f1, stop:1 #8b5cf6);
    border: none;
    color: white;
    font-weight: 600;
    padding: 10px 28px;
}
#primaryButton:hover   { background-color: #818cf8; }
#primaryButton:pressed { background-color: #4f46e5; }

#status {
    background-color: #1e293b;
    border: 1px solid #334155;
    border-radius: 20px;
    padding: 8px 28px;
    font-size: 16px;
    font-weight: 600;
}
QLineEdit { placeholder-text-color: #64748b; }

#dangerButton {
    background-color: #ef4444;
    border: none;
    color: white;
    font-weight: 600;
    padding: 10px 28px;
}
#dangerButton:hover   { background-color: #f87171; }
#dangerButton:pressed { background-color: #dc2626; }
        QMessageBox, QInputDialog { background-color: #0f172a; }
    )");
}
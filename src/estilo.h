#pragma once

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

// Tema claro e neutro: menu cinza, painel branco, ação principal escura e azul só no foco e na seleção.
inline void aplicarEstilo(QApplication &app) {
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p(QColor("#f4f4f5"));
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, QColor("#fafafa"));
    p.setColor(QPalette::Text, QColor("#18181b"));
    p.setColor(QPalette::WindowText, QColor("#18181b"));
    p.setColor(QPalette::ButtonText, QColor("#18181b"));
    p.setColor(QPalette::PlaceholderText, QColor("#63636b"));
    p.setColor(QPalette::Highlight, QColor("#2563eb"));
    p.setColor(QPalette::HighlightedText, Qt::white);
    app.setPalette(p);
    QFont fonte;
    fonte.setFamilies({"Segoe UI Variable Text", "Segoe UI"});
    fonte.setPointSize(10);
    app.setFont(fonte);
    app.setStyleSheet(R"(
        QFrame#painel { background: white; border: 1px solid #e4e4e7; border-radius: 16px; }
        QFrame#divisor { background: #ececee; border: none; }
        QDialog, QMessageBox { background: white; }

        QPushButton { background: white; border: 1px solid #dcdce0; border-radius: 12px;
            padding: 9px 16px; min-height: 20px; }
        QPushButton:hover { background: #f4f4f5; }
        QPushButton:pressed { background: #e4e4e7; }
        QPushButton:focus { border: 1px solid #2563eb; }
        QPushButton:disabled { color: #a1a1aa; background: #fafafa; border-color: #ececee; }
        QPushButton[principal="true"] { background: #18181b; color: white; border-color: #18181b; font-weight: 600; }
        QPushButton[principal="true"]:hover { background: #3f3f46; }
        QPushButton[principal="true"]:focus { border: 2px solid #2563eb; }

        QPushButton[menu="true"] { background: transparent; border: 1px solid transparent; text-align: left;
            padding: 10px 10px; color: #3f3f46; }
        QPushButton[menu="true"]:hover { background: #eaeaec; }
        QPushButton[menu="true"]:checked { background: #e4e4e7; color: #18181b; font-weight: 600; }
        QPushButton[menu="true"]:focus { border-color: #2563eb; }

        QLabel#marca { font-size: 13pt; font-weight: 700; }
        QLabel#canto { color: #27272a; font-weight: bold; }
        QLabel#secao { color: #63636b; font-size: 9pt; padding: 20px 0 6px 11px; }
        QLabel#titulo { font-size: 14pt; font-weight: bold; }
        QLabel#sub { color: #63636b; }

        QLineEdit { background: white; border: 1px solid #dcdce0; border-radius: 12px; padding: 10px 10px; }
        QLineEdit:focus { border: 1px solid #2563eb; }

        QFrame#ano { background: white; border: 1px solid #dcdce0; border-radius: 12px; }
        QLabel#valorAno { font-size: 11pt; font-weight: 600; }
        QPushButton[passo="true"] { background: transparent; border: 1px solid transparent; border-radius: 9px;
            padding: 3px 6px; }
        QPushButton[passo="true"]:hover { background: #f4f4f5; }
        QPushButton[passo="true"]:focus { border-color: #2563eb; }
        QPushButton[passo="true"]:disabled { background: transparent; }

        QTableView { border: none; gridline-color: #c9d1da; font-size: 10pt;
            selection-background-color: #dbeafe; selection-color: #18181b; }
        QTableView QLineEdit { padding: 0 4px; border-radius: 0; }
        QHeaderView { background: white; }
        QHeaderView:horizontal { font-weight: bold; }
        QHeaderView::section:horizontal { background: #fafafa; color: #27272a; font-weight: bold;
            padding: 14px 8px; border: none; border-bottom: 1px solid #e4e4e7; }
        QHeaderView::section:vertical { background: white; padding: 0 12px; border: none;
            border-right: 1px solid #e4e4e7; border-bottom: 1px solid #efeff1; }
        QTableCornerButton::section { background: #fafafa; border: none; border-bottom: 1px solid #e4e4e7; }

        QListWidget { border: none; outline: none; padding-top: 14px; }
        QListWidget::item { padding: 13px 10px; border-radius: 12px; color: #18181b; }
        QListWidget::item:hover { background: #f7f7f8; }
        QListWidget::item:selected { background: #ececee; color: #18181b; }

        QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
        QScrollBar:horizontal { background: transparent; height: 11px; margin: 2px; }
        QScrollBar::handle { background: #d4d4d8; border-radius: 3px; min-height: 28px; min-width: 28px; }
        QScrollBar::handle:hover { background: #a1a1aa; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

        QPushButton::menu-indicator { image: none; width: 0; }
        QMenu { background: white; border: 1px solid #dcdce0; border-radius: 12px; padding: 6px; }
        QMenu::item { padding: 11px 18px 11px 12px; border-radius: 8px; color: #18181b; }
        QMenu::item:selected { background: #f4f4f5; }
        QMenu::icon { padding-left: 10px; }

        QToolTip { background: #18181b; color: white; border: none; padding: 5px 8px; }
    )");
}

#pragma once

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

#include "cores.h"

// Veste o programa no modo claro ou escuro. Pode ser chamada de novo quando o Windows troca de modo.
inline void aplicarEstilo(QApplication &app, bool escuro = false) {
    paletaAtual = escuro ? &Escura : &Clara;
    const Paleta &c = cores();
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p(c.fundo);
    p.setColor(QPalette::Base, c.painel);
    p.setColor(QPalette::AlternateBase, c.fundo);
    for (auto papel : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText})
        p.setColor(papel, c.tinta);
    p.setColor(QPalette::PlaceholderText, c.suave);
    p.setColor(QPalette::Highlight, c.azul);
    p.setColor(QPalette::HighlightedText, Qt::white);
    app.setPalette(p);
    // O Fusion tira o contorno da caixa de marcar da cor da janela; no escuro ele sumiria.
    QPalette caixa = p;
    caixa.setColor(QPalette::Window, escuro ? c.suave : c.fundo);
    app.setPalette(caixa, "QCheckBox");
    QFont fonte;
    fonte.setFamilies({"Segoe UI Variable Text", "Segoe UI"});
    fonte.setPointSize(10);
    app.setFont(fonte);

    QString folha = R"(
        QFrame#painel { background: {painel}; border: 1px solid {divisoria}; border-radius: 16px; }
        QFrame#divisor { background: {divisoria}; border: none; }
        QDialog, QMessageBox { background: {painel}; }

        QPushButton { background: {painel}; color: {tinta}; border: 1px solid {borda}; border-radius: 12px;
            padding: 9px 16px; min-height: 20px; }
        QPushButton:hover { background: {sobre}; }
        QPushButton:pressed { background: {selecao}; }
        QPushButton:focus { border: 1px solid {foco}; }
        QPushButton:disabled { color: {apagado}; background: {fundo}; border-color: {divisoria}; }
        QPushButton[principal="true"] { background: {principal}; color: {principalTexto}; border-color: {principal};
            font-weight: 600; }
        QPushButton[principal="true"]:hover { background: {principalSobre}; }
        QPushButton[principal="true"]:focus { border: 2px solid {tinta}; }

        /* Fundo do menu. Com vidro ele fica transparente e o Windows desenha o Mica por trás. */
        QWidget#fundo { background: {janela}; }
        QWidget#fundo[vidro="true"] { background: transparent; }

        QPushButton[menu="true"] { background: transparent; border: 1px solid transparent; text-align: left;
            padding: 10px 10px; color: {menuTexto}; }
        QPushButton[menu="true"]:hover { background: {menuSobre}; }
        QPushButton[menu="true"]:checked { background: {menuMarcado}; font-weight: 600; }
        QPushButton[menu="true"]:focus { border-color: {menuAtivo}; }

        QLabel#marca { color: {menuTexto}; font-size: 13pt; font-weight: 700; }
        QLabel#canto { color: {tinta}; font-weight: bold; }
        QLabel#secao { color: {menuSuave}; font-size: 9pt; padding: 20px 0 6px 11px; }
        QLabel#titulo { font-size: 14pt; font-weight: bold; }
        QLabel#sub { color: {suave}; }

        QLineEdit { background: {painel}; color: {tinta}; border: 1px solid {borda}; border-radius: 12px;
            padding: 10px 10px; }
        QLineEdit:focus { border: 1px solid {foco}; }

        QLineEdit#busca, QFrame#ano { background: {campo}; border: 1px solid {campoBorda}; border-radius: 12px; }
        QLineEdit#busca { color: {menuTexto}; placeholder-text-color: {menuSuave}; }
        QLineEdit#busca:focus { border: 1px solid {menuAtivo}; }
        QLabel#valorAno { color: {menuTexto}; font-size: 11pt; font-weight: 600; }
        QPushButton[passo="true"] { background: transparent; border: 1px solid transparent; border-radius: 9px;
            padding: 3px 6px; }
        QPushButton[passo="true"]:hover { background: {menuMarcado}; }
        QPushButton[passo="true"]:focus { border-color: {menuAtivo}; }
        QPushButton[passo="true"]:disabled { background: transparent; }

        QTableView { border: none; background: {painel}; gridline-color: {divisoria}; font-size: 10pt;
            selection-background-color: {selecao}; selection-color: {tinta}; }
        QTableView QLineEdit { padding: 0 4px; border-radius: 0; }
        QHeaderView { background: {painel}; }
        QHeaderView:horizontal { font-weight: bold; }
        QHeaderView::section:horizontal { background: {fundo}; color: {tinta}; font-weight: bold;
            padding: 14px 8px; border: none; border-bottom: 1px solid {divisoria}; }
        QHeaderView::section:vertical { background: {painel}; padding: 0 12px; border: none;
            border-right: 1px solid {divisoria}; border-bottom: 1px solid {divisoria}; }
        QTableCornerButton::section { background: {fundo}; border: none; border-bottom: 1px solid {divisoria}; }

        QListWidget { border: none; background: {painel}; outline: none; padding-top: 14px; }
        QListWidget::item { padding: 13px 10px; border-radius: 12px; color: {tinta}; }
        QListWidget::item:hover { background: {sobre}; }
        QListWidget::item:selected { background: {selecao}; color: {tinta}; }

        QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
        QScrollBar:horizontal { background: transparent; height: 11px; margin: 2px; }
        QScrollBar::handle { background: {borda}; border-radius: 3px; min-height: 28px; min-width: 28px; }
        QScrollBar::handle:hover { background: {apagado}; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

        QPushButton::menu-indicator { image: none; width: 0; }
        QMenu { background: {painel}; border: 1px solid {borda}; border-radius: 12px; padding: 6px; }
        QMenu::item { padding: 11px 18px 11px 12px; border-radius: 8px; color: {tinta}; }
        QMenu::item:selected { background: {sobre}; }
        QMenu::icon { padding-left: 10px; }

        QToolTip { background: #222b3d; color: white; border: 1px solid #3f475a; padding: 5px 8px; }
    )";
    const std::pair<const char *, QColor> nomes[] = {
        {"tinta", c.tinta},         {"suave", c.suave},
        {"apagado", c.apagado},     {"painel", c.painel},
        {"fundo", c.fundo},         {"sobre", c.sobre},
        {"selecao", c.selecao},     {"divisoria", c.divisoria},
        {"borda", c.borda},         {"foco", c.foco},
        {"principal", c.principal}, {"principalTexto", c.principalTexto},
        {"principalSobre", c.principalSobre},
        {"janela", c.janela},       {"menuTexto", c.menuTexto},
        {"menuSuave", c.menuSuave}, {"menuAtivo", c.menuAtivo},
        {"menuSobre", c.menuSobre}, {"menuMarcado", c.menuMarcado},
        {"campo", c.campo},         {"campoBorda", c.campoBorda}};
    for (const auto &[nome, cor] : nomes)
        folha.replace(QString("{%1}").arg(nome),
                      QString("rgba(%1, %2, %3, %4)").arg(cor.red()).arg(cor.green()).arg(cor.blue()).arg(cor.alpha()));
    app.setStyleSheet(folha);
}

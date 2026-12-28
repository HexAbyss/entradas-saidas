#pragma once

#include <QColor>

// As duas paletas do programa. A tela usa a do modo do Windows; o PDF, sempre a clara.
// Verde e vermelho só dizem se o resultado é positivo ou negativo.
struct Paleta {
    bool escura;
    // Painel de dados
    QColor tinta, suave, apagado;                    // texto, texto secundário e desabilitado
    QColor painel, fundo, zebra, sobre, selecao;     // superfícies
    QColor divisoria, borda;                         // linhas e contornos
    QColor azul, foco;                               // cabeçalhos de relatório e contorno de foco
    QColor principal, principalTexto, principalSobre; // botão principal
    QColor total;                                    // linha de total do relatório
    QColor verde, vermelho, verdeFundo, vermelhoFundo;
    // Menu, sobre o vidro do Windows
    QColor janela;                                   // fundo sólido quando não há vidro
    QColor menuTexto, menuSuave, menuIcone, menuAtivo, menuSobre, menuMarcado, campo, campoBorda;
};

inline const Paleta Clara = [] {
    Paleta c;
    c.escura = false;
    c.tinta = "#1b2230", c.suave = "#5b6475", c.apagado = "#9aa3b2";
    c.painel = "#ffffff", c.fundo = "#f7f9fc", c.zebra = "#eef3f9", c.sobre = "#eef3f9", c.selecao = "#d7e7fa";
    c.divisoria = "#dbe3ee", c.borda = "#c9d3e0";
    c.azul = "#1266c2", c.foco = "#1266c2";
    c.principal = "#222b3d", c.principalTexto = "#ffffff", c.principalSobre = "#33415c";
    c.total = "#222b3d";
    c.verde = "#0f7a43", c.vermelho = "#b8242c", c.verdeFundo = "#0f7a43", c.vermelhoFundo = "#b8242c";
    c.janela = "#f3f3f3";
    c.menuTexto = "#1b2230", c.menuSuave = "#5b6475", c.menuIcone = "#3d4658", c.menuAtivo = "#1266c2";
    c.menuSobre = QColor(27, 34, 48, 10), c.menuMarcado = QColor(27, 34, 48, 18);
    c.campo = QColor(255, 255, 255, 200), c.campoBorda = QColor(27, 34, 48, 28);
    return c;
}();

inline const Paleta Escura = [] {
    Paleta c;
    c.escura = true;
    c.tinta = "#e8ecf4", c.suave = "#a6aec0", c.apagado = "#6b7385";
    c.painel = "#232733", c.fundo = "#1f232d", c.zebra = "#2a2f3d", c.sobre = "#2f3546", c.selecao = "#2f4a73";
    c.divisoria = "#363c4b", c.borda = "#3f475a";
    c.azul = "#1266c2", c.foco = "#6cb6ff";
    c.principal = "#6cb6ff", c.principalTexto = "#0d1420", c.principalSobre = "#8cc6ff"; // como o Windows no escuro
    c.total = "#39425a";
    c.verde = "#5fd08f", c.vermelho = "#ff8086", c.verdeFundo = "#0f7a43", c.vermelhoFundo = "#b8242c";
    c.janela = "#202020";
    c.menuTexto = "#dbe3ee", c.menuSuave = "#9aa3b2", c.menuIcone = "#d4d8e0", c.menuAtivo = "#6cb6ff";
    c.menuSobre = QColor(255, 255, 255, 14), c.menuMarcado = QColor(255, 255, 255, 24);
    c.campo = QColor(255, 255, 255, 14), c.campoBorda = QColor(255, 255, 255, 26);
    return c;
}();

// A paleta em uso na tela; quem troca é aplicarEstilo().
inline const Paleta *paletaAtual = &Clara;
inline const Paleta &cores() { return *paletaAtual; }

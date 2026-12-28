#pragma once

#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <cstring>

#include "cores.h"

// Ícones de linha desenhados numa grade de 24 x 24, sem arquivos nem módulo extra.
inline QIcon icone(const char *nome, const QColor &cor = cores().suave) {
    QPixmap px(96, 96);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4, 4);
    p.setPen(QPen(cor, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const auto e = [nome](const char *n) { return std::strcmp(nome, n) == 0; };
    QPainterPath c;
    const auto linha = [&c](qreal x1, qreal y1, qreal x2, qreal y2) {
        c.moveTo(x1, y1);
        c.lineTo(x2, y2);
    };
    if (e("imprimir")) {
        c.addRoundedRect(3, 9, 18, 8, 2, 2);
        c.addRect(7, 3, 10, 6);
        c.addRect(7, 14, 10, 7);
    } else if (e("entradas") || e("saidas")) {
        const bool desce = e("entradas");
        linha(12, 3, 12, 14);
        const qreal ponta = desce ? 14 : 3, asa = desce ? 9.5 : 7.5;
        linha(7.5, asa, 12, ponta);
        linha(12, ponta, 16.5, asa);
        linha(4, 17, 4, 21);
        linha(4, 21, 20, 21);
        linha(20, 21, 20, 17);
    } else if (e("geral")) {
        linha(3, 21, 21, 21);
        linha(7, 17, 7, 11);
        linha(12, 17, 12, 4);
        linha(17, 17, 17, 8);
    } else if (e("empresas")) {
        c.addRoundedRect(5, 3, 14, 18, 2, 2);
        for (qreal y : {7.5, 11.5}) {
            linha(9, y, 9.5, y);
            linha(14.5, y, 15, y);
        }
        c.addRect(10, 16, 4, 5);
    } else if (e("anterior")) {
        linha(15, 5, 8, 12);
        linha(8, 12, 15, 19);
    } else if (e("proximo")) {
        linha(9, 5, 16, 12);
        linha(16, 12, 9, 19);
    } else if (e("abaixo")) {
        linha(7.5, 10, 12, 14.5); // margem larga para não colar no texto do botão
        linha(12, 14.5, 16.5, 10);
    } else if (e("documento")) {
        c.addRoundedRect(5, 3, 14, 18, 2, 2);
        linha(8.5, 9, 15.5, 9);
        linha(8.5, 13, 15.5, 13);
        linha(8.5, 17, 13, 17);
    } else if (e("pasta")) {
        c.moveTo(3, 18.5);
        c.lineTo(3, 5.5);
        c.lineTo(9.5, 5.5);
        c.lineTo(11.5, 8);
        c.lineTo(21, 8);
        c.lineTo(21, 18.5);
        c.closeSubpath();
    } else if (e("busca")) {
        c.addEllipse(4, 4, 13, 13);
        linha(15.5, 15.5, 20, 20);
    } else if (e("copia")) {
        c.addRoundedRect(8, 8, 13, 13, 2, 2);
        linha(5, 16, 3, 16);
        linha(3, 16, 3, 3);
        linha(3, 3, 16, 3);
        linha(16, 3, 16, 5);
    } else if (e("importar")) {
        c.addRoundedRect(5, 3, 14, 18, 2, 2);
        linha(12, 9, 12, 15);
        linha(9, 12, 15, 12);
    } else if (e("negativa")) {
        p.setPen(Qt::NoPen);
        p.setBrush(cores().vermelhoFundo);
        p.drawEllipse(QRectF(4, 4, 16, 16));
        p.setPen(QPen(Qt::white, 2.4, Qt::SolidLine, Qt::RoundCap));
        linha(8.5, 12, 15.5, 12);
        p.setBrush(Qt::NoBrush);
    }
    p.drawPath(c);
    p.end();
    QIcon pronto(px);
    pronto.addPixmap(px, QIcon::Selected); // sem a tintura azul do Qt na linha selecionada
    return pronto;
}

#pragma once

#include "cores.h"
#include "dados.h"

#include <QRectF>
#include <QSize>

class QPainter;

// Tamanho natural do relatório, usado pela prévia.
inline constexpr QSize TamanhoRelatorio(700, 708);

// A mesma função desenha a prévia na tela, no modo em uso, e a página do PDF, sempre clara.
void desenharRelatorio(QPainter &p, const QRectF &area, const Linha &linha, int ano, const Paleta &c = Clara);
QString exportarPdf(const QString &arquivo, const QVector<Linha> &linhas, int ano);

// A tabela inteira de uma aba, em A4 deitado, com quantas páginas precisar.
enum class Tabela { Entradas, Saidas, Geral };
QString exportarTabela(const QString &arquivo, Tabela qual, const QVector<Linha> &linhas, int ano);

// Nome de empresa sem os caracteres que o Windows não aceita em arquivos.
QString nomeDeArquivo(QString nome);
// Um PDF por empresa, numa pasta nova dentro de "base". Devolve o caminho dela em "criada".
QString exportarSeparados(const QString &base, const QString &pasta, const QVector<Linha> &linhas, int ano,
                          QString *criada);

#include "relatorio.h"

#include <QDir>
#include <QPageSize>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QSaveFile>
#include <functional>

namespace {
constexpr qreal Largura = TamanhoRelatorio.width(), Altura = TamanhoRelatorio.height(), Margem = 8;
// Cores da planilha original; o cinza e o verde um pouco mais escuros, para o texto continuar legível.
const QColor Texto("#18181b"), Azul("#0070c0"), Zebra("#f2f2f2"), Cinza("#737373"), Borda("#bfbfbf"),
    Verde("#00853e"), Vermelho("#c00000");

QFont fonte(bool negrito, int tamanho = 14) {
    QFont f("Segoe UI");
    f.setPixelSize(tamanho);
    f.setBold(negrito);
    return f;
}

void escrever(QPainter &p, const QRectF &r, const QString &texto, const QColor &cor = Texto,
              bool negrito = false, int alinhamento = Qt::AlignHCenter) {
    p.setFont(fonte(negrito));
    p.setPen(cor);
    p.drawText(r.adjusted(Margem, 0, -Margem, 0), alinhamento | Qt::AlignVCenter | Qt::TextWordWrap, texto);
}

// Cartão de cantos arredondados: o que for pintado dentro respeita o contorno.
QPainterPath abrirCartao(QPainter &p, const QRectF &r, qreal raio = 14) {
    QPainterPath contorno;
    contorno.addRoundedRect(r, raio, raio);
    p.save();
    p.setClipPath(contorno);
    p.fillRect(r, Qt::white);
    return contorno;
}

void fecharCartao(QPainter &p, const QPainterPath &contorno) {
    p.restore();
    p.strokePath(contorno, QPen(Borda, 1));
}

// QSaveFile só substitui o arquivo antigo se o PDF inteiro for gravado.
QString gravarPdf(const QString &arquivo, QPageLayout::Orientation sentido, qreal margem, const QString &titulo,
                  const std::function<bool(QPdfWriter &, QPainter &)> &desenhar) {
    QSaveFile saida(arquivo);
    if (!saida.open(QIODevice::WriteOnly))
        return saida.errorString();
    {
        QPdfWriter pdf(&saida);
        pdf.setPageSize(QPageSize(QPageSize::A4));
        pdf.setPageOrientation(sentido);
        pdf.setPageMargins(QMarginsF(margem, margem, margem, margem), QPageLayout::Millimeter);
        pdf.setTitle(titulo);
        QPainter p;
        if (!p.begin(&pdf) || !desenhar(pdf, p))
            return "Não foi possível criar o PDF.";
    }
    return saida.commit() ? QString() : "Não foi possível gravar o PDF. Ele está aberto em outro programa?";
}
}

void desenharRelatorio(QPainter &p, const QRectF &area, const Linha &linha, int ano) {
    static const char *const Meses[] = {"Janeiro", "Fevereiro", "Março",    "Abril",   "Maio",     "Junho",
                                        "Julho",   "Agosto",    "Setembro", "Outubro", "Novembro", "Dezembro"};
    const qreal escala = qMin(area.width() / Largura, area.height() / Altura);
    p.save();
    p.translate(area.x() + (area.width() - Largura * escala) / 2, area.y());
    p.scale(escala, escala);

    QPainterPath cartao = abrirCartao(p, {0, 0, Largura, 126});
    p.fillRect(QRectF(0, 0, Largura, 42), Azul);
    escrever(p, {0, 0, Largura, 42}, "Dados da Empresa", Qt::white, true);
    escrever(p, {0, 42, 140, 42}, "Nome:", Texto, true);
    escrever(p, {140, 42, 560, 42}, linha.empresa.nome, Texto, false, Qt::AlignLeft);
    escrever(p, {0, 84, 140, 42}, "CNPJ:", Texto, true);
    escrever(p, {140, 84, 560, 42}, linha.empresa.cnpj, Texto, false, Qt::AlignLeft);
    fecharCartao(p, cartao);
    QPainterPath divisoria; // mesmo traço do contorno, para as duas linhas ficarem iguais
    divisoria.moveTo(0, 84);
    divisoria.lineTo(Largura, 84);
    p.strokePath(divisoria, QPen(Borda, 1));

    // As 13 linhas de valores: os meses e o total.
    QVector<QStringList> valores;
    QVector<Centavos> diferencas;
    const auto juntar = [&](Centavos e, Centavos s) {
        const Centavos d = diferenca(s, e);
        valores.push_back({formatarValor(e), formatarValor(com25(e)), formatarValor(s), formatarValor(d)});
        diferencas.push_back(d);
    };
    for (int mes = 0; mes < 12; ++mes)
        juntar(linha.entradas[mes], linha.saidas[mes]);
    juntar(linha.total(Tipo::Entradas), linha.total(Tipo::Saidas));

    // Cada coluna de valores é um bloco centralizado, alinhado pela direita.
    qreal bloco[4] = {};
    const QFontMetricsF medida(fonte(true));
    for (const QStringList &v : valores)
        for (int c = 0; c < 4; ++c)
            bloco[c] = qMax(bloco[c], medida.horizontalAdvance(v[c]));
    const auto valor = [&](int c, qreal y, qreal altura, const QString &texto, const QColor &cor, bool negrito) {
        const qreal esquerda = (c + 1) * 140.0;
        p.setFont(fonte(negrito));
        p.setPen(cor);
        p.drawText(QRectF(esquerda, y, (140 + bloco[c]) / 2, altura), Qt::AlignRight | Qt::AlignVCenter, texto);
    };

    constexpr qreal Topo = 146, Titulo = 44, Cabecalho = 42, Mes = 36, Total = 44;
    cartao = abrirCartao(p, {0, Topo, Largura, Titulo + Cabecalho + 12 * Mes + Total});
    qreal y = Topo;
    p.fillRect(QRectF(0, y, Largura, Titulo), Zebra);
    escrever(p, {0, y, Largura, Titulo}, QString("Relatório - Entradas x Saídas %1").arg(ano), Texto, true);
    y += Titulo;
    const qreal inicioDasColunas = y;
    p.fillRect(QRectF(0, y, Largura, Cabecalho), Azul);
    const QStringList titulos{"Mês", "Entradas", "Entradas + 25%", "Saídas", "Diferença"};
    for (int c = 0; c < 5; ++c)
        escrever(p, {c * 140.0, y, 140, Cabecalho}, titulos[c], Qt::white, true);
    y += Cabecalho;

    for (int mes = 0; mes < 12; ++mes, y += Mes) {
        const Centavos d = diferencas[mes];
        if (mes % 2 == 0)
            p.fillRect(QRectF(0, y, Largura, Mes), Zebra);
        escrever(p, {0, y, 140, Mes}, Meses[mes]);
        for (int c = 0; c < 3; ++c)
            valor(c, y, Mes, valores[mes][c], Texto, false);
        valor(3, y, Mes, valores[mes][3], d < 0 ? Vermelho : Verde, true);
    }

    const Centavos d = diferencas[12];
    p.fillRect(QRectF(0, y, Largura, Total), Cinza);
    p.fillRect(QRectF(560, y, 140, Total), d < 0 ? Vermelho : Verde);
    escrever(p, {0, y, 140, Total}, "Total", Qt::white, true);
    for (int c = 0; c < 3; ++c)
        valor(c, y, Total, valores[12][c], Qt::white, true);
    valor(3, y, Total, valores[12][3], Qt::white, true);
    for (int c = 1; c < 5; ++c) // divisórias brancas entre as colunas, como na planilha
        p.fillRect(QRectF(c * 140.0, inicioDasColunas, 1, y + Total - inicioDasColunas), Qt::white);
    fecharCartao(p, cartao);
    p.restore();
}

QString exportarPdf(const QString &arquivo, const QVector<Linha> &linhas, int ano) {
    if (linhas.isEmpty())
        return "Não há empresas para exportar.";
    return gravarPdf(arquivo, QPageLayout::Portrait, 15, QString("Entradas x Saídas %1").arg(ano),
                     [&](QPdfWriter &pdf, QPainter &p) {
                         for (int i = 0; i < linhas.size(); ++i) {
                             if (i > 0 && !pdf.newPage())
                                 return false;
                             desenharRelatorio(p, QRectF(0, 0, pdf.width(), pdf.height()), linhas[i], ano);
                         }
                         return true;
                     });
}

QString exportarTabela(const QString &arquivo, Tabela qual, const QVector<Linha> &linhas, int ano) {
    if (linhas.isEmpty())
        return "Não há empresas para exportar.";
    const bool geral = qual == Tabela::Geral;
    const QString titulo = QString("%1 %2")
                               .arg(geral ? "Relatório Geral"
                                          : qual == Tabela::Entradas ? "Entradas" : "Saídas (Faturamento)")
                               .arg(ano);
    const QStringList colunas = geral ? QStringList{"Entradas", "Entradas + 25%", "Saídas", "Diferença"}
                                      : QStringList{"JAN", "FEV", "MAR", "ABR", "MAI", "JUN", "JUL",
                                                    "AGO", "SET", "OUT", "NOV", "DEZ", "Total"};
    const int n = colunas.size();

    // Os mesmos textos da tela: nas abas de lançamento, mês sem valor fica em branco.
    QVector<QStringList> celulas;
    QVector<bool> negativas;
    for (const Linha &l : linhas) {
        const Centavos e = l.total(Tipo::Entradas), s = l.total(Tipo::Saidas);
        QStringList c;
        if (geral) {
            c = {formatarValor(e), formatarValor(com25(e)), formatarValor(s), formatarValor(diferenca(s, e))};
        } else {
            const Tipo tipo = qual == Tabela::Entradas ? Tipo::Entradas : Tipo::Saidas;
            for (Centavos v : l.meses(tipo))
                c << (v ? formatarValor(v) : QString());
            const Centavos total = l.total(tipo);
            c << (total ? formatarValor(total) : QString());
        }
        celulas << c;
        negativas << l.negativa();
    }

    return gravarPdf(arquivo, QPageLayout::Landscape, 10, titulo, [&](QPdfWriter &pdf, QPainter &p) {
        // Desenha em meios pontos, para a fonte poder ter tamanhos como 7,5 pt.
        const qreal unidade = pdf.resolution() / 144.0;
        p.scale(unidade, unidade);
        const qreal W = pdf.width() / unidade, H = pdf.height() / unidade;
        constexpr qreal NomeMinimo = 300, Topo = 56;

        // A fonte diminui até todos os valores caberem sem cortar e sobrar espaço para o nome.
        int corpo = geral ? 20 : 16;
        qreal coluna;
        for (;; --corpo) {
            const QFontMetricsF medida(fonte(true, corpo));
            coluna = geral ? 230 : 90; // num ano vazio, os meses não encolhem
            for (const QString &texto : colunas)
                coluna = qMax(coluna, medida.horizontalAdvance(texto) + corpo);
            for (const QStringList &c : celulas)
                for (const QString &texto : c)
                    coluna = qMax(coluna, medida.horizontalAdvance(texto) + corpo);
            if (W - coluna * n >= NomeMinimo || corpo <= 8)
                break;
        }
        const qreal nome = W - coluna * n, cabecalho = corpo * 2.8;

        const QFontMetricsF medida(fonte(false, corpo));
        QVector<qreal> alturas;
        for (const Linha &l : linhas) {
            const QRectF r = medida.boundingRect(QRectF(0, 0, nome - 2 * Margem, 1000), Qt::TextWordWrap,
                                                 l.empresa.nome);
            alturas << qMax(corpo * 2.4, r.height() + 10);
        }
        // Primeira linha de cada página, mais o fim.
        QVector<int> inicios{0};
        qreal usado = Topo + cabecalho;
        for (int i = 0; i < alturas.size(); ++i) {
            if (i > inicios.last() && usado + alturas[i] > H - 2) {
                inicios << i;
                usado = Topo + cabecalho;
            }
            usado += alturas[i];
        }
        inicios << alturas.size();

        // Cada coluna é um bloco centralizado, alinhado pela direita.
        QVector<qreal> blocos(n, 0);
        const QFontMetricsF negrito(fonte(true, corpo));
        for (const QStringList &c : celulas)
            for (int i = 0; i < n; ++i)
                blocos[i] = qMax(blocos[i], negrito.horizontalAdvance(c[i]));

        const QColor zebra(geral ? "#d9d9d9" : "#dce6f1"), traco("#c9d1da");
        const auto escreve = [&](const QRectF &r, const QString &texto, const QColor &cor, bool forte,
                                 int alinhamento = Qt::AlignHCenter) {
            p.setFont(fonte(forte, corpo));
            p.setPen(cor);
            p.drawText(r, alinhamento | Qt::AlignVCenter | Qt::TextWordWrap, texto);
        };

        const int paginas = inicios.size() - 1;
        for (int pagina = 0; pagina < paginas; ++pagina) {
            if (pagina > 0 && !pdf.newPage())
                return false;
            p.setFont(fonte(true, 28));
            p.setPen(Texto);
            p.drawText(QRectF(2, 0, W - 4, 44), Qt::AlignLeft | Qt::AlignVCenter, titulo);
            p.setFont(fonte(false, 18));
            p.setPen(Cinza);
            p.drawText(QRectF(2, 0, W - 4, 44), Qt::AlignRight | Qt::AlignVCenter,
                       QString("Página %1 de %2").arg(pagina + 1).arg(paginas));

            qreal altura = cabecalho;
            for (int i = inicios[pagina]; i < inicios[pagina + 1]; ++i)
                altura += alturas[i];
            const QPainterPath cartao = abrirCartao(p, {0, Topo, W, altura}, 16);
            p.fillRect(QRectF(0, Topo, W, cabecalho), Azul);
            escreve({0, Topo, nome, cabecalho}, "Razão Social", Qt::white, true);
            for (int c = 0; c < n; ++c)
                escreve({nome + c * coluna, Topo, coluna, cabecalho}, colunas[c], Qt::white, true);

            qreal y = Topo + cabecalho;
            for (int i = inicios[pagina]; i < inicios[pagina + 1]; y += alturas[i], ++i) {
                const qreal h = alturas[i];
                if (i % 2 == 0)
                    p.fillRect(QRectF(0, y, W, h), zebra);
                p.fillRect(QRectF(0, y, W, 1), traco);
                escreve({Margem, y, nome - 2 * Margem, h}, linhas[i].empresa.nome, Texto, false);
                for (int c = 0; c < n; ++c) {
                    const bool ultima = c == n - 1; // Total ou Diferença
                    const QColor cor = geral && ultima ? (negativas[i] ? Vermelho : Verde) : Texto;
                    escreve({nome + c * coluna, y, (coluna + blocos[c]) / 2, h}, celulas[i][c], cor, ultima,
                            Qt::AlignRight);
                }
            }
            for (int c = 0; c < n; ++c) {
                const qreal x = nome + c * coluna;
                p.fillRect(QRectF(x, Topo, 1, cabecalho), Qt::white);
                p.fillRect(QRectF(x, Topo + cabecalho, 1, y - Topo - cabecalho), traco);
            }
            fecharCartao(p, cartao);
        }
        return true;
    });
}

QString nomeDeArquivo(QString nome) {
    nome.replace(QRegularExpression(R"([\\/:*?"<>|\x00-\x1f])"), "-");
    nome = nome.left(100).trimmed();
    while (nome.endsWith('.'))
        nome.chop(1);
    return nome.isEmpty() ? QString("empresa") : nome;
}

QString exportarSeparados(const QString &base, const QString &pasta, const QVector<Linha> &linhas, int ano,
                          QString *criada) {
    if (linhas.isEmpty())
        return "Não há empresas para exportar.";
    // Sempre uma pasta nova: arquivos de uma exportação antiga não se misturam com os que vão para os clientes.
    QDir destino(base);
    QString nome = pasta;
    for (int n = 2; destino.exists(nome); ++n)
        nome = QString("%1 (%2)").arg(pasta).arg(n);
    if (!destino.mkdir(nome) || !destino.cd(nome))
        return "Não foi possível criar a pasta em " + QDir::toNativeSeparators(base);
    *criada = destino.absolutePath();

    for (const Linha &l : linhas) {
        const QString empresa = nomeDeArquivo(l.empresa.nome);
        QString arquivo = QString("%1 - %2.pdf").arg(empresa).arg(ano);
        for (int n = 2; destino.exists(arquivo); ++n)
            arquivo = QString("%1 (%2) - %3.pdf").arg(empresa).arg(n).arg(ano);
        const QString erro = exportarPdf(destino.filePath(arquivo), {l}, ano);
        if (!erro.isEmpty())
            return l.empresa.nome + ": " + erro;
    }
    return {};
}

#include "janela.h"
#include "icones.h"
#include "relatorio.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDate>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QOperatingSystemVersion>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QScrollArea>
#include <QStandardPaths>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <uxtheme.h>

#include "cores.h"

namespace {
QColor fundoDaLinha(int linha) { return linha % 2 ? cores().painel : cores().zebra; }

// Coloca a pontuação enquanto se digita, sem tirar o cursor do lugar.
void pontuarAoDigitar(QLineEdit *campo, const char *molde) {
    campo->setPlaceholderText(QString(molde).replace('#', '0'));
    QObject::connect(campo, &QLineEdit::textEdited, campo, [campo, molde](const QString &texto) {
        const auto conta = [](QChar c) { return c.isLetterOrNumber(); };
        const QString antes = texto.left(campo->cursorPosition());
        int digitados = std::count_if(antes.begin(), antes.end(), conta);
        const QString novo = mascarar(texto, molde);
        int posicao = 0;
        while (posicao < novo.size() && digitados > 0)
            digitados -= conta(novo.at(posicao++));
        campo->setText(novo);
        campo->setCursorPosition(posicao);
    });
}

void prepararTabela(QTableView *t) {
    t->verticalHeader()->setDefaultSectionSize(48);
    t->horizontalHeader()->setHighlightSections(false);
    t->setWordWrap(false);
}

QFrame *divisor(Qt::Orientation o) {
    auto *f = new QFrame;
    f->setObjectName("divisor");
    if (o == Qt::Horizontal)
        f->setFixedHeight(1);
    else
        f->setFixedWidth(1);
    return f;
}

// O estilo do Qt não alterna as cores de um cabeçalho, então ele é pintado aqui.
class NomesDasEmpresas : public QHeaderView {
public:
    explicit NomesDasEmpresas(QWidget *pai) : QHeaderView(Qt::Vertical, pai) {}

protected:
    void paintSection(QPainter *p, const QRect &r, int linha) const override {
        const QColor traco = cores().divisoria;
        p->save();
        p->fillRect(r, fundoDaLinha(linha));
        p->fillRect(r.left(), r.bottom(), r.width(), 1, traco);
        p->fillRect(r.right(), r.top(), 1, r.height(), traco);
        p->setPen(cores().tinta);
        p->setFont(font());
        // Nome comprido quebra em duas linhas em vez de ser cortado.
        p->drawText(r.adjusted(14, 2, -14, -2), Qt::AlignCenter | Qt::TextWordWrap,
                    model()->headerData(linha, Qt::Vertical).toString());
        p->restore();
    }
};

// Os nomes ficam no cabeçalho lateral, que não sai da tela ao rolar os meses.
void cabecalhoDeNomes(QTableView *t) {
    t->setVerticalHeader(new NomesDasEmpresas(t));
    t->verticalHeader()->setDefaultSectionSize(48);
    t->verticalHeader()->setFixedWidth(270);
    t->verticalHeader()->setVisible(true);
    // O canto da tabela não tem texto próprio no Qt.
    if (auto *canto = t->findChild<QAbstractButton *>()) {
        auto *titulo = new QLabel("Razão Social");
        titulo->setObjectName("canto");
        titulo->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *dentro = new QHBoxLayout(canto);
        dentro->setContentsMargins(0, 0, 0, 0);
        dentro->addWidget(titulo, 0, Qt::AlignCenter);
    }
}

// Centraliza os valores como um bloco na coluna, alinhados entre si pela direita.
class ValoresCentralizados : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *p, const QStyleOptionViewItem &opcao, const QModelIndex &i) const override {
        QStyleOptionViewItem o(opcao);
        initStyleOption(&o, i);
        const QString texto = o.text;
        o.text.clear();
        o.widget->style()->drawControl(QStyle::CE_ItemViewItem, &o, p, o.widget);

        // shortcut: mede a coluna a cada célula; guardar a largura se a lista passar de centenas.
        const QFontMetrics medida(o.font);
        int bloco = 0;
        for (int r = 0; r < i.model()->rowCount(); ++r)
            bloco = qMax(bloco, medida.horizontalAdvance(i.sibling(r, i.column()).data().toString()));
        const int direita = qMin(o.rect.left() + (o.rect.width() + bloco) / 2, o.rect.right() - 4);

        p->save();
        p->setFont(o.font);
        p->setPen(o.palette.color(QPalette::Text));
        p->drawText(QRect(o.rect.left(), o.rect.top(), direita - o.rect.left(), o.rect.height()),
                    Qt::AlignRight | Qt::AlignVCenter, texto);
        p->restore();
    }
};

// Desenhada sempre no mesmo tamanho; em janela pequena, aparecem as barras de rolagem.
class Previa : public QWidget {
public:
    Linha linha;
    int ano = 0;

    Previa() { setMinimumSize(TamanhoRelatorio.width() + 40, TamanhoRelatorio.height() + 32); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), cores().fundo);
        if (!linha.empresa.id) {
            p.setPen(cores().suave);
            p.drawText(rect(), Qt::AlignCenter, "Nenhuma empresa para mostrar.");
            return;
        }
        const qreal esquerda = (width() - TamanhoRelatorio.width()) / 2;
        desenharRelatorio(p, QRectF(QPointF(esquerda, 16), QSizeF(TamanhoRelatorio)), linha, ano, cores());
    }
};
}

class Grade::Modelo : public QAbstractTableModel {
public:
    Grade *grade;
    QVector<Linha> linhas;

    explicit Modelo(Grade *g) : QAbstractTableModel(g), grade(g) {}
    void definir(const QVector<Linha> &novas) {
        beginResetModel();
        linhas = novas;
        endResetModel();
    }
    int rowCount(const QModelIndex &p = {}) const override { return p.isValid() ? 0 : linhas.size(); }
    int columnCount(const QModelIndex &p = {}) const override { return p.isValid() ? 0 : 13; }
    Qt::ItemFlags flags(const QModelIndex &i) const override {
        const Qt::ItemFlags base = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
        return i.column() < 12 ? base | Qt::ItemIsEditable : base;
    }
    QVariant headerData(int secao, Qt::Orientation o, int papel) const override {
        static const char *const Titulos[] = {"JAN", "FEV", "MAR", "ABR", "MAI", "JUN", "JUL",
                                              "AGO", "SET", "OUT", "NOV", "DEZ", "Total"};
        if (o == Qt::Horizontal)
            return papel == Qt::DisplayRole ? QVariant(Titulos[secao]) : QVariant();
        if (papel == Qt::DisplayRole)
            return linhas[secao].empresa.nome;
        if (papel == Qt::ToolTipRole)
            return linhas[secao].empresa.nome;
        return {};
    }
    QVariant data(const QModelIndex &i, int papel) const override {
        const Linha &l = linhas[i.row()];
        const bool total = i.column() == 12;
        const Centavos v = total ? l.total(grade->tipo) : l.meses(grade->tipo)[i.column()];
        if (papel == Qt::DisplayRole)
            return v ? formatarValor(v) : QString();
        if (papel == Qt::EditRole)
            return v ? formatarValor(v).remove('.') : QString();
        if (papel == Qt::TextAlignmentRole)
            return int(Qt::AlignCenter);
        if (papel == Qt::BackgroundRole)
            return fundoDaLinha(i.row());
        if (papel == Qt::FontRole && total) {
            QFont f = grade->font();
            f.setBold(true);
            return f;
        }
        return {};
    }
    bool setData(const QModelIndex &i, const QVariant &valor, int papel) override {
        if (papel != Qt::EditRole)
            return false;
        const auto v = lerValor(valor.toString());
        if (!v) {
            const QString digitado = valor.toString();
            QTimer::singleShot(0, grade, [g = grade, digitado] {
                QMessageBox::warning(g, "Valor inválido",
                                     "\"" + digitado + "\" não é um valor. Digite, por exemplo, 1.234,56.");
            });
            return false;
        }
        const Linha &l = linhas[i.row()];
        if (*v == l.meses(grade->tipo)[i.column()])
            return true;
        return grade->aplicar({{l.empresa.id, grade->ano, grade->tipo, i.column(), *v}}, true);
    }
};

Grade::Grade(Banco &b, Tipo t) : banco(b), tipo(t), modelo(new Modelo(this)) {
    setModel(modelo);
    prepararTabela(this);
    cabecalhoDeNomes(this);
    setItemDelegate(new ValoresCentralizados(this));
    setEditTriggers(DoubleClicked | EditKeyPressed | AnyKeyPressed);
    // A coluna cresce com o conteúdo: um valor nunca aparece cortado.
    horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
}

void Grade::resizeEvent(QResizeEvent *e) {
    QTableView::resizeEvent(e);
    horizontalHeader()->setMinimumSectionSize(qMax(64, viewport()->width() / 13));
}

void Grade::carregar(const QVector<Linha> &linhas, int novoAno) {
    if (novoAno != ano)
        historico.clear();
    ano = novoAno;
    modelo->definir(linhas);
}

bool Grade::aplicar(const QVector<Lancamento> &novos, bool guardarAnterior) {
    QVector<Lancamento> anteriores;
    for (const Lancamento &n : novos)
        for (const Linha &l : modelo->linhas)
            if (l.empresa.id == n.empresa)
                anteriores.push_back({n.empresa, n.ano, n.tipo, n.mes, l.meses(n.tipo)[n.mes]});
    const QString erro = banco.gravar(novos);
    if (!erro.isEmpty()) {
        QMessageBox::critical(this, "Não foi possível salvar", erro);
        return false;
    }
    if (guardarAnterior)
        historico.push_back(anteriores);
    for (const Lancamento &n : novos)
        for (int r = 0; r < modelo->linhas.size(); ++r)
            if (modelo->linhas[r].empresa.id == n.empresa) {
                modelo->linhas[r].meses(n.tipo)[n.mes] = n.valor;
                emit modelo->dataChanged(modelo->index(r, n.mes), modelo->index(r, 12));
            }
    return true;
}

void Grade::desfazer() {
    if (!historico.isEmpty() && aplicar(historico.last(), false))
        historico.removeLast();
}

// Cola um bloco copiado do Excel. Ou entra tudo, ou nada.
bool Grade::colar(const QString &texto) {
    QStringList registros = QString(texto).remove('\r').split('\n');
    if (registros.size() > 1 && registros.last().isEmpty())
        registros.removeLast();
    QModelIndexList alvos = selectionModel()->selectedIndexes();
    if (alvos.isEmpty() && currentIndex().isValid())
        alvos << currentIndex();
    if (alvos.isEmpty() || texto.isEmpty())
        return false;

    const auto recusar = [this](const QString &motivo) {
        QMessageBox::warning(this, "Nada foi colado", motivo);
        return false;
    };
    QVector<Lancamento> novos;
    const auto incluir = [&](int linha, int mes, const QString &celula) {
        const auto v = lerValor(celula);
        if (v)
            novos.push_back({modelo->linhas[linha].empresa.id, ano, tipo, mes, *v});
        return v.has_value();
    };

    if (registros.size() == 1 && !registros[0].contains('\t')) { // um valor: preenche a seleção
        for (const QModelIndex &i : alvos)
            if (i.column() < 12 && !incluir(i.row(), i.column(), registros[0]))
                return recusar("\"" + registros[0] + "\" não é um valor.");
    } else {
        int topo = alvos.first().row(), esquerda = alvos.first().column();
        for (const QModelIndex &i : alvos) {
            topo = qMin(topo, i.row());
            esquerda = qMin(esquerda, i.column());
        }
        for (int r = 0; r < registros.size(); ++r) {
            const QStringList celulas = registros[r].split('\t');
            if (topo + r >= modelo->linhas.size() || esquerda + celulas.size() > 12)
                return recusar("O bloco copiado não cabe a partir da célula escolhida.");
            for (int c = 0; c < celulas.size(); ++c)
                if (!incluir(topo + r, esquerda + c, celulas[c]))
                    return recusar("\"" + celulas[c] + "\" não é um valor.");
        }
    }
    return !novos.isEmpty() && aplicar(novos, true);
}

void Grade::copiar() {
    QModelIndexList marcadas = selectionModel()->selectedIndexes();
    if (marcadas.isEmpty())
        return;
    std::sort(marcadas.begin(), marcadas.end());
    QString texto;
    int linha = marcadas.first().row();
    bool inicio = true;
    for (const QModelIndex &i : marcadas) {
        if (i.row() != linha) {
            texto += '\n';
            linha = i.row();
            inicio = true;
        }
        if (!inicio)
            texto += '\t';
        texto += i.data().toString();
        inicio = false;
    }
    QApplication::clipboard()->setText(texto);
}

void Grade::keyPressEvent(QKeyEvent *e) {
    if (e->matches(QKeySequence::Copy))
        copiar();
    else if (e->matches(QKeySequence::Paste))
        colar(QApplication::clipboard()->text());
    else if (e->matches(QKeySequence::Undo))
        desfazer();
    else if (e->key() == Qt::Key_Delete) {
        QVector<Lancamento> zerar;
        for (const QModelIndex &i : selectionModel()->selectedIndexes())
            if (i.column() < 12 && modelo->linhas[i.row()].meses(tipo)[i.column()])
                zerar.push_back({modelo->linhas[i.row()].empresa.id, ano, tipo, i.column(), 0});
        if (!zerar.isEmpty())
            aplicar(zerar, true);
    } else
        QTableView::keyPressEvent(e);
}

void Grade::closeEditor(QWidget *editor, QAbstractItemDelegate::EndEditHint dica) {
    QTableView::closeEditor(editor, dica);
    // Enter desce para a próxima empresa, como no Excel.
    if (dica == QAbstractItemDelegate::SubmitModelCache) {
        const QModelIndex abaixo = model()->index(currentIndex().row() + 1, currentIndex().column());
        if (abaixo.isValid())
            setCurrentIndex(abaixo);
    }
}

Janela::Janela(Banco &b) : banco(b) {
    setWindowTitle("Entradas x Saídas");
    setWindowIcon(QIcon(":/icone.ico"));
    auto *centro = new QWidget;
    centro->setObjectName("fundo");
    centro->setAttribute(Qt::WA_StyledBackground);
    auto *tudo = new QHBoxLayout(centro);
    // Desenha o ícone agora e de novo quando o modo de cor mudar.
    const auto pintar = [this](std::function<void()> f) {
        f();
        pintores << std::move(f);
    };
    tudo->setContentsMargins(0, 8, 8, 8);
    tudo->setSpacing(0);

    auto *barra = new QWidget;
    barra->setFixedWidth(240);
    auto *menu = new QVBoxLayout(barra);
    menu->setContentsMargins(12, 6, 12, 4);
    menu->setSpacing(6);
    auto *marca = new QHBoxLayout;
    marca->setContentsMargins(11, 4, 0, 0);
    marca->setSpacing(10);
    auto *figura = new QLabel;
    figura->setPixmap(QIcon(":/icone.ico").pixmap(28, 28));
    auto *nomeDoPrograma = new QLabel("Entradas x Saídas");
    nomeDoPrograma->setObjectName("marca");
    marca->addWidget(figura);
    marca->addWidget(nomeDoPrograma, 1);
    menu->addLayout(marca);
    auto *tituloAno = new QLabel("Ano de referência");
    tituloAno->setObjectName("secao");
    menu->addWidget(tituloAno);
    auto *seletor = new QFrame;
    seletor->setObjectName("ano");
    auto *passos = new QHBoxLayout(seletor);
    passos->setContentsMargins(3, 3, 3, 3);
    const auto passo = [this, pintar](const char *figura, const QString &nome, int direcao) {
        auto *botao = new QPushButton;
        pintar([botao, figura] { botao->setIcon(icone(figura, cores().menuIcone)); });
        botao->setProperty("passo", true);
        botao->setIconSize(QSize(16, 16));
        botao->setToolTip(nome);
        botao->setAccessibleName(nome);
        connect(botao, &QPushButton::clicked, this, [this, direcao] { mudarAno(anoAtual + direcao); });
        return botao;
    };
    anoAnterior = passo("anterior", "Ano anterior", -1);
    anoSeguinte = passo("proximo", "Próximo ano", 1);
    anoAnterior->setObjectName("anoAnterior");
    anoSeguinte->setObjectName("anoSeguinte");
    rotuloAno = new QLabel;
    rotuloAno->setObjectName("valorAno");
    rotuloAno->setAlignment(Qt::AlignCenter);
    passos->addWidget(anoAnterior);
    passos->addWidget(rotuloAno, 1);
    passos->addWidget(anoSeguinte);
    menu->addWidget(seletor);
    menu->addSpacing(14);

    busca = new QLineEdit;
    busca->setObjectName("busca");
    busca->setPlaceholderText("Buscar empresa");
    busca->setToolTip("Ctrl+F");
    busca->setClearButtonEnabled(true);
    QAction *lupa = busca->addAction(QIcon(), QLineEdit::LeadingPosition);
    pintar([lupa] { lupa->setIcon(icone("busca", cores().menuSuave)); });
    auto *atalhoBusca = new QAction(this);
    atalhoBusca->setShortcut(QKeySequence::Find);
    connect(atalhoBusca, &QAction::triggered, this, [this] { busca->setFocus(); });
    addAction(atalhoBusca);
    menu->addWidget(busca);

    const auto secao = [menu](const QString &texto) {
        auto *rotulo = new QLabel(texto);
        rotulo->setObjectName("secao");
        menu->addWidget(rotulo);
    };
    const auto botaoDeMenu = [menu, pintar](const QString &texto, const char *figura) {
        auto *botao = new QPushButton("  " + texto);
        pintar([botao, figura] {
            QIcon desenho = icone(figura, cores().menuIcone);
            // O item da página aberta leva o ícone azul.
            desenho.addPixmap(icone(figura, cores().menuAtivo).pixmap(96, 96), QIcon::Normal, QIcon::On);
            botao->setIcon(desenho);
        });
        botao->setProperty("menu", true);
        botao->setIconSize(QSize(18, 18));
        menu->addWidget(botao);
        return botao;
    };
    secao("Menu");
    QVector<QPushButton *> navegacao{botaoDeMenu("Relatório para Impressão", "imprimir"),
                                     botaoDeMenu("Entradas", "entradas"),
                                     botaoDeMenu("Saídas (Faturamento)", "saidas"),
                                     botaoDeMenu("Relatório Geral", "geral"),
                                     botaoDeMenu("Banco de Dados", "empresas")};
    menu->addStretch();
    secao("Dados");
    connect(botaoDeMenu("Salvar cópia", "copia"), &QPushButton::clicked, this, &Janela::salvarCopia);
    connect(botaoDeMenu("Importar empresas", "importar"), &QPushButton::clicked, this, &Janela::importar);
    auto *versao = new QLabel("Versão " APP_VERSION);
    versao->setObjectName("secao");
    menu->addWidget(versao);

    auto *painel = new QFrame;
    painel->setObjectName("painel");
    auto *dentro = new QVBoxLayout(painel);
    dentro->setContentsMargins(1, 1, 1, 10);
    abas = new QStackedWidget;
    dentro->addWidget(abas);
    tudo->addWidget(barra);
    tudo->addWidget(painel, 1);

    for (int i = 0; i < navegacao.size(); ++i) {
        navegacao[i]->setCheckable(true);
        navegacao[i]->setAutoExclusive(true);
        connect(navegacao[i], &QPushButton::clicked, this, [this, i] { abas->setCurrentIndex(i); });
    }
    connect(abas, &QStackedWidget::currentChanged, this,
            [navegacao](int i) { navegacao[i]->setChecked(true); });
    navegacao.first()->setChecked(true);

    // Cada página tem o mesmo cabeçalho: título, resumo e as ações à direita.
    const auto pagina = [this](const QString &titulo, const QVector<QWidget *> &acoes, QWidget *corpo) {
        auto *nova = new QWidget;
        auto *v = new QVBoxLayout(nova);
        v->setContentsMargins(0, 0, 0, 0);
        v->setSpacing(0);
        auto *cabecalho = new QHBoxLayout;
        cabecalho->setContentsMargins(28, 22, 24, 22);
        cabecalho->setSpacing(12);
        auto *textos = new QVBoxLayout;
        textos->setSpacing(6);
        auto *rotulo = new QLabel(titulo);
        rotulo->setObjectName("titulo");
        auto *resumo = new QLabel;
        resumo->setObjectName("sub");
        subtitulos << resumo;
        textos->addWidget(rotulo);
        textos->addWidget(resumo);
        cabecalho->addLayout(textos);
        cabecalho->addStretch();
        for (QWidget *acao : acoes)
            cabecalho->addWidget(acao);
        v->addLayout(cabecalho);
        v->addWidget(divisor(Qt::Horizontal));
        v->addWidget(corpo, 1);
        abas->addWidget(nova);
    };

    // Relatório para Impressão
    auto *impressao = new QWidget;
    auto *colunas = new QHBoxLayout(impressao);
    colunas->setContentsMargins(0, 0, 0, 0);
    colunas->setSpacing(0);
    lista = new QListWidget;
    lista->setFixedWidth(270);
    lista->setSpacing(1);
    lista->setContentsMargins(8, 8, 8, 8);
    lista->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    previa = new Previa;
    auto *rolagem = new QScrollArea;
    rolagem->setWidgetResizable(true);
    rolagem->setFrameShape(QFrame::NoFrame);
    rolagem->setWidget(previa);
    colunas->addSpacing(8);
    colunas->addWidget(lista);
    colunas->addSpacing(4);
    colunas->addWidget(divisor(Qt::Vertical));
    colunas->addWidget(rolagem, 1);
    auto *exportarTodos = new QPushButton("Exportar todos os relatórios");
    exportarTodos->setProperty("principal", true);
    exportarNegativos = new QPushButton;
    // Os dois botões de várias empresas abrem a mesma escolha: um PDF só ou um arquivo por empresa.
    const auto comMenu = [this, pintar](QPushButton *botao, bool principal, const QString &nome,
                                        std::function<QVector<Linha>()> quais) {
        auto *menu = new QMenu(this);
        menu->setWindowFlag(Qt::FramelessWindowHint);
        menu->setWindowFlag(Qt::NoDropShadowWindowHint);
        menu->setAttribute(Qt::WA_TranslucentBackground); // sem isto, os cantos arredondados ficam pretos
        QAction *unico = menu->addAction("Um PDF único, com todas", this, [this, nome, quais] {
            exportar(quais(), QString("%1-%2").arg(nome).arg(ano()));
        });
        QAction *separados = menu->addAction("Um arquivo por empresa, para enviar", this, [this, nome, quais] {
            exportarPorEmpresa(quais(), QString("%1 %2").arg(nome).arg(ano()));
        });
        botao->setMenu(menu);
        pintar([botao, principal, unico, separados] {
            botao->setIcon(icone("abaixo", principal ? cores().principalTexto : cores().suave));
            unico->setIcon(icone("documento"));
            separados->setIcon(icone("pasta"));
        });
        botao->setIconSize(QSize(20, 20));
        botao->setLayoutDirection(Qt::RightToLeft); // seta à direita do texto
        menu->setLayoutDirection(Qt::LeftToRight);
    };
    exportarEsta = new QPushButton("Exportar esta empresa");
    pagina("Relatório para Impressão", {exportarEsta, exportarNegativos, exportarTodos}, impressao);

    connect(lista, &QListWidget::currentRowChanged, this, [this] { mostrarPrevia(); });
    comMenu(exportarTodos, true, "Relatorios", [this] { return todas; });
    comMenu(exportarNegativos, false, "Negativos", [this] {
        QVector<Linha> negativas;
        for (const Linha &l : todas)
            if (l.negativa())
                negativas.push_back(l);
        return negativas;
    });
    connect(exportarEsta, &QPushButton::clicked, this, [this] {
        const Linha &l = static_cast<Previa *>(previa)->linha;
        exportar({l}, QString("%1 - %2").arg(nomeDeArquivo(l.empresa.nome)).arg(ano()));
    });

    // Entradas e Saídas
    entradas = new Grade(banco, Tipo::Entradas);
    saidas = new Grade(banco, Tipo::Saidas);
    // As três abas de tabela exportam a tabela inteira, lida do banco na hora do clique.
    const auto botaoDaTabela = [this](Tabela qual, const QString &nome) {
        auto *botao = new QPushButton("Exportar tabela em PDF");
        botao->setProperty("principal", true);
        connect(botao, &QPushButton::clicked, this, [this, qual, nome] {
            const QVector<Linha> linhas = banco.linhas(ano());
            salvarPdf(QString("%1 %2").arg(nome).arg(ano()),
                      QString("Tabela com %1 empresa(s) salva").arg(linhas.size()),
                      [&](const QString &arquivo) { return exportarTabela(arquivo, qual, linhas, ano()); });
        });
        return botao;
    };
    pagina("Entradas", {botaoDaTabela(Tabela::Entradas, "Entradas")}, entradas);
    pagina("Saídas (Faturamento)", {botaoDaTabela(Tabela::Saidas, "Saidas")}, saidas);

    // Relatório Geral
    geral = new QTableView;
    modeloGeral = new QStandardItemModel(this);
    geral->setModel(modeloGeral);
    prepararTabela(geral);
    cabecalhoDeNomes(geral);
    geral->setEditTriggers(QAbstractItemView::NoEditTriggers);
    geral->setItemDelegate(new ValoresCentralizados(geral));
    pagina("Relatório Geral", {botaoDaTabela(Tabela::Geral, "Relatorio Geral")}, geral);

    // O teclado vai direto para a tabela, e não para o botão de exportar.
    connect(abas, &QStackedWidget::currentChanged, this, [this](int i) {
        if (QWidget *tabela = QVector<QWidget *>{nullptr, entradas, saidas, geral, nullptr}.value(i))
            tabela->setFocus();
    });

    // Banco de Dados
    auto *adicionar = new QPushButton("Adicionar empresa");
    adicionar->setProperty("principal", true);
    editar = new QPushButton("Editar");
    remover = new QPushButton("Remover");
    mostrarRemovidas = new QCheckBox("Mostrar removidas");
    cadastro = new QTableWidget(0, 3);
    cadastro->setHorizontalHeaderLabels({"Nome", "Inscrição Estadual", "CNPJ"});
    prepararTabela(cadastro);
    cadastro->verticalHeader()->hide();
    cadastro->verticalHeader()->setDefaultSectionSize(52);
    cadastro->setEditTriggers(QAbstractItemView::NoEditTriggers);
    cadastro->setSelectionBehavior(QAbstractItemView::SelectRows);
    cadastro->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    cadastro->setColumnWidth(1, 230);
    cadastro->setColumnWidth(2, 250);
    pagina("Banco de Dados", {mostrarRemovidas, editar, remover, adicionar}, cadastro);

    const auto botoesDeCadastro = [this] {
        const auto linhas = cadastro->selectionModel()->selectedRows();
        const bool reativar = !linhas.isEmpty() &&
                              !cadastro->item(linhas.first().row(), 0)->data(Qt::UserRole + 1).toBool();
        editar->setEnabled(linhas.size() == 1);
        remover->setEnabled(!linhas.isEmpty());
        remover->setText(reativar ? "Reativar" : "Remover");
    };
    connect(cadastro, &QTableWidget::itemSelectionChanged, this, botoesDeCadastro);
    connect(adicionar, &QPushButton::clicked, this, [this] { editarEmpresa({}); });
    const auto editarSelecionada = [this] {
        const auto ids = empresasSelecionadas();
        if (ids.size() != 1)
            return;
        for (const Empresa &e : banco.empresas(true))
            if (e.id == ids.first())
                return editarEmpresa(e);
    };
    connect(editar, &QPushButton::clicked, this, editarSelecionada);
    connect(cadastro, &QTableWidget::cellDoubleClicked, this, editarSelecionada);
    connect(remover, &QPushButton::clicked, this, &Janela::removerOuReativar);
    connect(mostrarRemovidas, &QCheckBox::toggled, this, [this] { recarregar(); });

    setCentralWidget(centro);
    resize(1280, 780);

    const int salvo = banco.config("ano").toInt();
    mudarAno(salvo ? salvo : QDate::currentDate().year());
    lista->setFocus(); // sem isso, a seta do ano abre com o contorno de foco
    connect(busca, &QLineEdit::textChanged, this, [this] { recarregar(); });
    connect(abas, &QStackedWidget::currentChanged, this, [this] { recarregar(); });
}

// A barra do Windows fica só com os botões (o ícone e o nome estão no menu lateral e seguem na
// barra de tarefas). No Windows 11, ela e o menu usam o Mica, o mesmo material das Configurações,
// claro ou escuro conforme o modo, puxando de leve a cor do papel de parede.
void vestirJanela(QMainWindow &janela) {
    // O Mica existe a partir do Windows 11 22H2; antes disso, tudo fica opaco.
    const bool vidro = QOperatingSystemVersion::current().microVersion() >= 22621;
    if (vidro)
        janela.setAttribute(Qt::WA_TranslucentBackground); // antes de a janela nativa existir
    const HWND h = reinterpret_cast<HWND>(janela.winId());
    WTA_OPTIONS opcoes{WTNCA_NODRAWCAPTION | WTNCA_NODRAWICON, WTNCA_NODRAWCAPTION | WTNCA_NODRAWICON};
    SetWindowThemeAttribute(h, WTA_NONCLIENT, &opcoes, sizeof opcoes);
    // O vidro acompanha o modo do programa, para o texto do menu continuar legível sobre ele.
    const BOOL escuro = cores().escura;
    DwmSetWindowAttribute(h, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &escuro, sizeof escuro);
    if (vidro) {
        janela.centralWidget()->setProperty("vidro", true); // tira o fundo sólido
        const int mica = 2; // DWMSBT_MAINWINDOW
        DwmSetWindowAttribute(h, 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &mica, sizeof mica);
        const MARGINS tudo{-1, -1, -1, -1};
        DwmExtendFrameIntoClientArea(h, &tudo);
    } else {
        const COLORREF cor = RGB(cores().janela.red(), cores().janela.green(), cores().janela.blue());
        DwmSetWindowAttribute(h, 35 /* DWMWA_CAPTION_COLOR */, &cor, sizeof cor);
    }
}

int Janela::ano() const { return anoAtual; }

// Vai de 2020 (ou do primeiro ano com valores) até o ano que vem.
void Janela::mudarAno(int novo) {
    const QVector<int> usados = banco.anosComValores();
    const int primeiro = usados.isEmpty() ? 2020 : qMin(2020, usados.first());
    int ultimo = QDate::currentDate().year() + 1;
    if (!usados.isEmpty())
        ultimo = qMax(ultimo, usados.last());
    anoAtual = qBound(primeiro, novo, ultimo);
    rotuloAno->setText(QString::number(anoAtual));
    anoAnterior->setEnabled(anoAtual > primeiro);
    anoSeguinte->setEnabled(anoAtual < ultimo);
    banco.definirConfig("ano", QString::number(anoAtual));
    recarregar();
}

void Janela::aplicarTema() {
    for (const auto &pintor : pintores)
        pintor();
    recarregar();
    previa->update();
}

void Janela::recarregar() {
    todas = banco.linhas(ano());
    const QString filtro = busca->text().trimmed();
    QVector<Linha> visiveis;
    int negativas = 0;
    for (const Linha &l : todas) {
        negativas += l.negativa();
        if (l.empresa.nome.contains(filtro, Qt::CaseInsensitive))
            visiveis.push_back(l);
    }

    const qint64 escolhida = lista->currentItem() ? lista->currentItem()->data(Qt::UserRole).toLongLong() : 0;
    lista->blockSignals(true);
    lista->clear();
    int linhaEscolhida = 0;
    for (const Linha &l : visiveis) {
        auto *item = new QListWidgetItem(l.empresa.nome, lista);
        item->setData(Qt::UserRole, l.empresa.id);
        item->setToolTip(l.negativa() ? l.empresa.nome + " (total do ano negativo)" : l.empresa.nome);
        if (l.negativa())
            item->setIcon(icone("negativa"));
        if (l.empresa.id == escolhida)
            linhaEscolhida = lista->count() - 1;
    }
    lista->setCurrentRow(linhaEscolhida);
    lista->blockSignals(false);
    mostrarPrevia();
    exportarNegativos->setText(QString("Exportar apenas negativos (%1)").arg(negativas));
    exportarNegativos->setEnabled(negativas > 0);

    entradas->carregar(visiveis, ano());
    saidas->carregar(visiveis, ano());

    modeloGeral->clear();
    modeloGeral->setHorizontalHeaderLabels({"Entradas", "Entradas + 25%", "Saídas", "Diferença"});
    for (const Linha &l : visiveis) {
        const Centavos e = l.total(Tipo::Entradas), s = l.total(Tipo::Saidas), d = diferenca(s, e);
        QList<QStandardItem *> celulas;
        for (Centavos valor : {e, com25(e), s, d}) {
            auto *item = new QStandardItem(formatarValor(valor));
            celulas << item;
        }
        QFont negrito = geral->font();
        negrito.setBold(true);
        celulas[3]->setFont(negrito);
        celulas[3]->setForeground(d < 0 ? cores().vermelho : cores().verde);
        for (QStandardItem *item : celulas)
            item->setBackground(fundoDaLinha(modeloGeral->rowCount()));
        modeloGeral->appendRow(celulas);
        auto *nome = new QStandardItem(l.empresa.nome);
        nome->setToolTip(l.empresa.nome);
        modeloGeral->setVerticalHeaderItem(modeloGeral->rowCount() - 1, nome);
    }
    geral->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    cadastro->setRowCount(0);
    for (const Empresa &e : banco.empresas(mostrarRemovidas->isChecked())) {
        if (!e.nome.contains(filtro, Qt::CaseInsensitive))
            continue;
        const int r = cadastro->rowCount();
        cadastro->insertRow(r);
        const QStringList textos{e.ativa ? e.nome : e.nome + "  (removida)", e.inscricao, e.cnpj};
        for (int c = 0; c < 3; ++c) {
            auto *item = new QTableWidgetItem(textos[c]);
            item->setTextAlignment(Qt::AlignCenter);
            item->setBackground(fundoDaLinha(r));
            if (!e.ativa)
                item->setForeground(cores().suave);
            cadastro->setItem(r, c, item);
        }
        cadastro->item(r, 0)->setData(Qt::UserRole, e.id);
        cadastro->item(r, 0)->setData(Qt::UserRole + 1, e.ativa);
    }
    editar->setEnabled(false);
    remover->setEnabled(false);
    remover->setText("Remover");

    const QString resumo = QString("Ano %1 · %2 empresas · %3 negativas%4")
                               .arg(ano())
                               .arg(todas.size())
                               .arg(negativas)
                               .arg(filtro.isEmpty() ? QString() : QString(" · busca: %1").arg(visiveis.size()));
    const QString ajuda = QString("Ano %1 · Enter confirma, Ctrl+V cola do Excel, Delete apaga, Ctrl+Z desfaz").arg(ano());
    for (int i = 0; i < subtitulos.size(); ++i)
        subtitulos[i]->setText(i == 1 || i == 2 ? ajuda : resumo);
}

void Janela::mostrarPrevia() {
    auto *p = static_cast<Previa *>(previa);
    p->linha = {};
    p->ano = ano();
    if (const auto *item = lista->currentItem()) {
        const qint64 id = item->data(Qt::UserRole).toLongLong();
        for (const Linha &l : todas)
            if (l.empresa.id == id)
                p->linha = l;
    }
    exportarEsta->setEnabled(p->linha.empresa.id != 0);
    p->update();
}

void Janela::exportar(const QVector<Linha> &linhas, const QString &sugestao) {
    salvarPdf(sugestao, QString("%1 relatório(s) salvo(s)").arg(linhas.size()),
              [&](const QString &arquivo) { return exportarPdf(arquivo, linhas, ano()); });
}

void Janela::salvarPdf(const QString &sugestao, const QString &feito,
                       const std::function<QString(const QString &)> &gravar) {
    QString pasta = banco.config("pasta-pdf");
    if (!QDir(pasta).exists())
        pasta = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString arquivo =
        QFileDialog::getSaveFileName(this, "Salvar relatório", pasta + "/" + sugestao + ".pdf", "PDF (*.pdf)");
    if (arquivo.isEmpty())
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const QString erro = gravar(arquivo);
    QApplication::restoreOverrideCursor();
    if (!erro.isEmpty()) {
        QMessageBox::critical(this, "Não foi possível exportar", erro);
        return;
    }
    banco.definirConfig("pasta-pdf", QFileInfo(arquivo).absolutePath());
    QMessageBox caixa(QMessageBox::Information, "PDF salvo",
                      feito + " em:\n" + QDir::toNativeSeparators(arquivo),
                      QMessageBox::NoButton, this);
    auto *abrir = caixa.addButton("Abrir PDF", QMessageBox::AcceptRole);
    caixa.addButton("Fechar", QMessageBox::RejectRole);
    caixa.exec();
    if (caixa.clickedButton() == abrir)
        QDesktopServices::openUrl(QUrl::fromLocalFile(arquivo));
}

void Janela::exportarPorEmpresa(const QVector<Linha> &linhas, const QString &nomeDaPasta) {
    QString base = banco.config("pasta-pdf");
    if (!QDir(base).exists())
        base = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    base = QFileDialog::getExistingDirectory(this, "Onde criar a pasta \"" + nomeDaPasta + "\"?", base);
    if (base.isEmpty())
        return;
    QString criada;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const QString erro = exportarSeparados(base, nomeDaPasta, linhas, ano(), &criada);
    QApplication::restoreOverrideCursor();
    if (!erro.isEmpty()) {
        QMessageBox::critical(this, "Não foi possível exportar tudo", erro);
        return;
    }
    banco.definirConfig("pasta-pdf", base);
    QMessageBox caixa(QMessageBox::Information, "Arquivos salvos",
                      QString("%1 arquivo(s) PDF, um por empresa, em:\n%2")
                          .arg(linhas.size())
                          .arg(QDir::toNativeSeparators(criada)),
                      QMessageBox::NoButton, this);
    auto *abrir = caixa.addButton("Abrir pasta", QMessageBox::AcceptRole);
    caixa.addButton("Fechar", QMessageBox::RejectRole);
    caixa.exec();
    if (caixa.clickedButton() == abrir)
        QDesktopServices::openUrl(QUrl::fromLocalFile(criada));
}

void Janela::editarEmpresa(Empresa empresa) {
    QDialog d(this);
    d.setWindowTitle(empresa.id ? "Editar empresa" : "Adicionar empresa");
    d.setMinimumWidth(480);
    auto *form = new QFormLayout(&d);
    form->setContentsMargins(24, 24, 24, 20);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(16);
    auto *nome = new QLineEdit(empresa.nome);
    auto *inscricao = new QLineEdit(empresa.inscricao);
    auto *cnpj = new QLineEdit(empresa.cnpj);
    inscricao->setObjectName("inscricao");
    cnpj->setObjectName("cnpj");
    pontuarAoDigitar(inscricao, MoldeInscricao);
    pontuarAoDigitar(cnpj, MoldeCnpj);
    form->addRow("Nome:", nome);
    form->addRow("Inscrição Estadual:", inscricao);
    form->addRow("CNPJ:", cnpj);
    auto *caixa = new QDialogButtonBox(QDialogButtonBox::Cancel);
    auto *salvar = caixa->addButton("Salvar", QDialogButtonBox::AcceptRole);
    salvar->setProperty("principal", true);
    salvar->setDefault(true);
    form->addRow(caixa);
    connect(caixa, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    connect(caixa, &QDialogButtonBox::accepted, &d, [&] {
        const QString numero = cnpj->text().trimmed();
        const QString estadual = inscricao->text().trimmed();
        QStringList problemas;
        if (!numero.isEmpty() && !cnpjValido(numero))
            problemas << "O CNPJ " + numero + " não passa na conferência dos dígitos.";
        if (!estadual.isEmpty() && mascarar(estadual, MoldeInscricao).size() != int(qstrlen(MoldeInscricao)))
            problemas << "A Inscrição Estadual " + estadual + " não tem 9 números.";
        if (!problemas.isEmpty()) {
            QMessageBox pergunta(QMessageBox::Warning, "Confira os dados", problemas.join("\n"),
                                 QMessageBox::NoButton, &d);
            auto *corrigir = pergunta.addButton("Corrigir", QMessageBox::RejectRole);
            pergunta.addButton("Salvar assim mesmo", QMessageBox::AcceptRole);
            pergunta.exec();
            if (pergunta.clickedButton() == corrigir)
                return;
        }
        empresa.nome = nome->text();
        empresa.inscricao = estadual;
        empresa.cnpj = numero;
        const QString erro = banco.salvarEmpresa(empresa);
        if (!erro.isEmpty())
            QMessageBox::warning(&d, "Não foi salvo", erro);
        else
            d.accept();
    });
    if (d.exec() == QDialog::Accepted)
        recarregar();
}

QVector<qint64> Janela::empresasSelecionadas() const {
    QVector<qint64> ids;
    for (const QModelIndex &i : cadastro->selectionModel()->selectedRows())
        ids << cadastro->item(i.row(), 0)->data(Qt::UserRole).toLongLong();
    return ids;
}

void Janela::removerOuReativar() {
    const QVector<qint64> ids = empresasSelecionadas();
    if (ids.isEmpty())
        return;
    const bool reativar = remover->text() == "Reativar";
    if (!reativar) {
        const QString quem = ids.size() == 1
                                 ? cadastro->item(cadastro->selectionModel()->selectedRows().first().row(), 0)->text()
                                 : QString("%1 empresas").arg(ids.size());
        QMessageBox pergunta(QMessageBox::Question, "Remover",
                             "Remover " + quem +
                                 "?\n\nOs valores já lançados ficam guardados, e a empresa pode ser reativada.",
                             QMessageBox::NoButton, this);
        auto *confirmar = pergunta.addButton("Remover", QMessageBox::AcceptRole);
        pergunta.addButton("Cancelar", QMessageBox::RejectRole);
        pergunta.exec();
        if (pergunta.clickedButton() != confirmar)
            return;
    }
    const QString erro = banco.definirAtiva(ids, reativar);
    if (!erro.isEmpty())
        QMessageBox::critical(this, "Não foi possível salvar", erro);
    recarregar();
}

void Janela::importar() {
    const QString arquivo = QFileDialog::getOpenFileName(
        this, "Importar empresas: Nome;Inscrição Estadual;CNPJ",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), "CSV (*.csv)");
    if (arquivo.isEmpty())
        return;
    int incluidas = 0;
    const QString erro = banco.importarCsv(arquivo, &incluidas);
    recarregar();
    if (!erro.isEmpty())
        QMessageBox::critical(this, "Falha na importação", erro);
    else
        QMessageBox::information(this, "Importação", QString("%1 empresa(s) incluída(s).").arg(incluidas));
}

void Janela::salvarCopia() {
    const QString sugestao = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
                             "/entradas-saidas-copia-" + QDate::currentDate().toString("yyyy-MM-dd") + ".db";
    const QString arquivo = QFileDialog::getSaveFileName(this, "Salvar cópia de segurança", sugestao, "Banco (*.db)");
    if (arquivo.isEmpty())
        return;
    const QString erro = banco.copiarPara(arquivo);
    if (!erro.isEmpty())
        QMessageBox::critical(this, "A cópia falhou", erro);
    else
        QMessageBox::information(this, "Cópia salva", QDir::toNativeSeparators(arquivo));
}

#pragma once

#include "dados.h"

#include <QAbstractTableModel>
#include <QMainWindow>
#include <QTableView>
#include <functional>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTableWidget;
class QStackedWidget;

// Grade de Entradas ou de Saídas: uma linha por empresa, um mês por coluna.
class Grade : public QTableView {
public:
    Grade(Banco &banco, Tipo tipo);
    void carregar(const QVector<Linha> &linhas, int ano);
    bool colar(const QString &texto);
    void desfazer();

protected:
    void resizeEvent(QResizeEvent *evento) override;
    void keyPressEvent(QKeyEvent *evento) override;
    void closeEditor(QWidget *editor, QAbstractItemDelegate::EndEditHint dica) override;

private:
    class Modelo;
    bool aplicar(const QVector<Lancamento> &novos, bool guardarAnterior);
    void copiar();

    Banco &banco;
    Tipo tipo;
    int ano = 0;
    Modelo *modelo;
    QVector<QVector<Lancamento>> historico;
};

// Aparência da janela no Windows; chamar antes de mostrar e quando o modo de cor mudar.
void vestirJanela(QMainWindow &janela);

class Janela : public QMainWindow {
public:
    explicit Janela(Banco &banco);

    QStackedWidget *abas;
    Grade *entradas, *saidas;

    // Refaz o que guarda cor (ícones e tabelas) depois que o modo claro ou escuro muda.
    void aplicarTema();

private:
    int ano() const;
    void mudarAno(int novo);
    void recarregar();
    void mostrarPrevia();
    void exportar(const QVector<Linha> &linhas, const QString &sugestao);
    // Pergunta onde salvar, grava e oferece abrir o PDF.
    void salvarPdf(const QString &sugestao, const QString &feito,
                   const std::function<QString(const QString &)> &gravar);
    void exportarPorEmpresa(const QVector<Linha> &linhas, const QString &nomeDaPasta);
    void editarEmpresa(Empresa empresa);
    void removerOuReativar();
    void importar();
    void salvarCopia();
    QVector<qint64> empresasSelecionadas() const;

    Banco &banco;
    QVector<std::function<void()>> pintores; // um por ícone, para redesenhar na troca de modo
    QVector<Linha> todas; // do ano escolhido, sem o filtro de busca
    int anoAtual = 0;
    QLabel *rotuloAno;
    QPushButton *anoAnterior, *anoSeguinte;
    QLineEdit *busca;
    QVector<QLabel *> subtitulos;
    QListWidget *lista;
    QWidget *previa;
    QPushButton *exportarNegativos, *exportarEsta;
    QTableView *geral;
    class QStandardItemModel *modeloGeral;
    QTableWidget *cadastro;
    QCheckBox *mostrarRemovidas;
    QPushButton *editar, *remover;
};

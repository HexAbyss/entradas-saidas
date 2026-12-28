#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>
#include <array>
#include <optional>

using Centavos = qint64;

// Vazio ou "-" vale zero; nullopt quando o texto não é um valor.
std::optional<Centavos> lerValor(QString texto);
QString formatarValor(Centavos valor);
Centavos com25(Centavos entradas);
Centavos diferenca(Centavos saidas, Centavos entradas);
bool cnpjValido(const QString &texto);

// Moldes: cada '#' é um número (ou letra, no CNPJ); o resto é a pontuação.
inline constexpr char MoldeInscricao[] = "##.######-#";
inline constexpr char MoldeCnpj[] = "##.###.###/####-##";
// Pontua enquanto se digita. Com caracteres a mais, devolve sem pontuação, para nada se perder.
QString mascarar(const QString &texto, const char *molde);
// Pontua só o que está completo; o resto fica como veio.
QString formatar(const QString &texto, const char *molde);

enum class Tipo { Entradas = 0, Saidas = 1 };

struct Empresa {
    qint64 id = 0;
    QString nome, inscricao, cnpj;
    bool ativa = true;
};

struct Linha {
    Empresa empresa;
    std::array<Centavos, 12> entradas{}, saidas{};

    std::array<Centavos, 12> &meses(Tipo t) { return t == Tipo::Entradas ? entradas : saidas; }
    const std::array<Centavos, 12> &meses(Tipo t) const { return t == Tipo::Entradas ? entradas : saidas; }
    Centavos total(Tipo t) const;
    bool negativa() const { return diferenca(total(Tipo::Saidas), total(Tipo::Entradas)) < 0; }
};

struct Lancamento {
    qint64 empresa;
    int ano;
    Tipo tipo;
    int mes; // 0 a 11
    Centavos valor;
};

// Os métodos que gravam devolvem a mensagem de erro, ou vazio quando deu certo.
class Banco {
public:
    ~Banco();
    QString abrir(const QString &arquivo);

    QVector<Empresa> empresas(bool incluirRemovidas) const;
    // Empresas ativas, mais as removidas que têm valores no ano.
    QVector<Linha> linhas(int ano) const;
    QVector<int> anosComValores() const;

    QString salvarEmpresa(Empresa &empresa);
    QString definirAtiva(const QVector<qint64> &ids, bool ativa);
    QString gravar(const QVector<Lancamento> &lancamentos);
    QString copiarPara(const QString &destino);
    QString importarCsv(const QString &arquivo, int *incluidas);

    QString config(const QString &chave) const;
    void definirConfig(const QString &chave, const QString &valor);

private:
    QSqlDatabase db;
};

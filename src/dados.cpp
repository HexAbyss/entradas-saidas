#include "dados.h"

#include <QCollator>
#include <QFile>
#include <QHash>
#include <QLocale>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringDecoder>
#include <QUuid>
#include <algorithm>
#include <numeric>

std::optional<Centavos> lerValor(QString texto) {
    texto.remove("R$").remove(' ').remove(QChar(0xA0)).remove('\r');
    if (texto.isEmpty() || texto == "-")
        return 0;
    static const QRegularExpression brasileiro(R"(^(-?)(\d{1,3}(?:\.\d{3})+|\d+)(?:,(\d{1,2}))?$)");
    static const QRegularExpression comPonto(R"(^(-?)(\d+)\.(\d{1,2})$)");
    auto m = brasileiro.match(texto);
    if (!m.hasMatch())
        m = comPonto.match(texto);
    if (!m.hasMatch())
        return std::nullopt;
    const QString inteiro = m.captured(2).remove('.');
    if (inteiro.size() > 12)
        return std::nullopt;
    const Centavos valor = inteiro.toLongLong() * 100 + m.captured(3).leftJustified(2, '0').toLongLong();
    return m.captured(1).isEmpty() ? valor : -valor;
}

QString formatarValor(Centavos valor) {
    static const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    const quint64 abs = static_cast<quint64>(qAbs(valor));
    return QString("%1%2,%3")
        .arg(valor < 0 ? "-" : "", br.toString(abs / 100))
        .arg(abs % 100, 2, 10, QChar('0'));
}

// Arredonda metade para longe do zero, como a planilha exibe.
static Centavos porQuatro(Centavos n) { return n >= 0 ? (n + 2) / 4 : -((-n + 2) / 4); }

Centavos com25(Centavos entradas) { return porQuatro(entradas * 5); }
Centavos diferenca(Centavos saidas, Centavos entradas) { return porQuatro(saidas * 4 - entradas * 5); }

bool cnpjValido(const QString &texto) {
    QString s = texto.toUpper();
    s.remove(QRegularExpression(R"([./\- ])"));
    // Letras são aceitas nos 12 primeiros caracteres (CNPJ alfanumérico de 2026).
    static const QRegularExpression formato(R"(^[0-9A-Z]{12}[0-9]{2}$)");
    if (!formato.match(s).hasMatch() || s.count(s.at(0)) == s.size())
        return false;
    const auto digito = [&s](int n) {
        int soma = 0, peso = 2;
        for (int i = n - 1; i >= 0; --i) {
            soma += (s.at(i).unicode() - '0') * peso;
            peso = peso == 9 ? 2 : peso + 1;
        }
        return soma % 11 < 2 ? 0 : 11 - soma % 11;
    };
    return digito(12) == s.at(12).digitValue() && digito(13) == s.at(13).digitValue();
}

// O CNPJ aceita letras desde 2026; a Inscrição Estadual, só números.
static QString semPontuacao(const QString &texto, const char *molde) {
    const bool letras = molde == QLatin1String(MoldeCnpj);
    QString limpo;
    for (const QChar ch : texto.toUpper())
        if ((ch >= '0' && ch <= '9') || (letras && ch >= 'A' && ch <= 'Z'))
            limpo += ch;
    return limpo;
}

QString mascarar(const QString &texto, const char *molde) {
    const QString limpo = semPontuacao(texto, molde);
    if (limpo.size() > QByteArray(molde).count('#'))
        return limpo;
    QString pronto;
    for (int i = 0; i < limpo.size(); ++molde)
        pronto += *molde == '#' ? limpo.at(i++) : QChar(*molde);
    return pronto;
}

QString formatar(const QString &texto, const char *molde) {
    static const QRegularExpression pontuacao(R"([./\- ])");
    const QString limpo = QString(texto).remove(pontuacao).toUpper();
    const bool completo = limpo == semPontuacao(limpo, molde) && limpo.size() == QByteArray(molde).count('#');
    return completo ? mascarar(limpo, molde) : texto.trimmed();
}

Centavos Linha::total(Tipo t) const {
    const auto &m = meses(t);
    return std::accumulate(m.begin(), m.end(), Centavos{0});
}

// Qt grava QString nula como NULL; as colunas de texto não aceitam.
static QString texto(const QString &s) { return s.isNull() ? QString("") : s.trimmed(); }

Banco::~Banco() {
    if (!db.isValid())
        return;
    const QString nome = db.connectionName();
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(nome);
}

QString Banco::abrir(const QString &arquivo) {
    db = QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString());
    db.setDatabaseName(arquivo);
    if (!db.open())
        return db.lastError().text();
    QSqlQuery q(db);
    if (!q.exec("PRAGMA quick_check") || !q.next() || q.value(0).toString() != "ok")
        return "O arquivo do banco de dados está danificado.";
    for (const char *sql : {
             "PRAGMA foreign_keys = ON",
             "CREATE TABLE IF NOT EXISTS empresa("
             " id INTEGER PRIMARY KEY, nome TEXT NOT NULL,"
             " inscricao TEXT NOT NULL, cnpj TEXT NOT NULL,"
             " ativa INTEGER NOT NULL DEFAULT 1)",
             "CREATE TABLE IF NOT EXISTS lancamento("
             " empresa_id INTEGER NOT NULL REFERENCES empresa(id),"
             " ano INTEGER NOT NULL, tipo INTEGER NOT NULL,"
             " mes INTEGER NOT NULL CHECK(mes BETWEEN 0 AND 11),"
             " centavos INTEGER NOT NULL,"
             " PRIMARY KEY(empresa_id, ano, tipo, mes))",
             "CREATE TABLE IF NOT EXISTS config(chave TEXT PRIMARY KEY, valor TEXT NOT NULL)"}) {
        if (!q.exec(sql))
            return q.lastError().text();
    }
    // Cadastros gravados sem pontuação recebem o formato padrão.
    for (Empresa e : empresas(true)) {
        if (formatar(e.inscricao, MoldeInscricao) == e.inscricao && formatar(e.cnpj, MoldeCnpj) == e.cnpj)
            continue;
        q.prepare("UPDATE empresa SET inscricao = ?, cnpj = ? WHERE id = ?");
        q.addBindValue(texto(formatar(e.inscricao, MoldeInscricao)));
        q.addBindValue(texto(formatar(e.cnpj, MoldeCnpj)));
        q.addBindValue(e.id);
        if (!q.exec())
            return q.lastError().text();
    }
    return {};
}

QVector<Empresa> Banco::empresas(bool incluirRemovidas) const {
    QVector<Empresa> lista;
    QSqlQuery q(db);
    q.exec("SELECT id, nome, inscricao, cnpj, ativa FROM empresa");
    while (q.next()) {
        Empresa e{q.value(0).toLongLong(), q.value(1).toString(), q.value(2).toString(),
                  q.value(3).toString(), q.value(4).toBool()};
        if (e.ativa || incluirRemovidas)
            lista.push_back(e);
    }
    QCollator ordem(QLocale(QLocale::Portuguese, QLocale::Brazil));
    ordem.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(lista.begin(), lista.end(),
              [&ordem](const Empresa &a, const Empresa &b) { return ordem.compare(a.nome, b.nome) < 0; });
    return lista;
}

QVector<Linha> Banco::linhas(int ano) const {
    QHash<qint64, Linha> valores;
    QSqlQuery q(db);
    q.prepare("SELECT empresa_id, tipo, mes, centavos FROM lancamento WHERE ano = ?");
    q.addBindValue(ano);
    q.exec();
    while (q.next()) {
        Linha &l = valores[q.value(0).toLongLong()];
        l.meses(static_cast<Tipo>(q.value(1).toInt()))[q.value(2).toInt()] = q.value(3).toLongLong();
    }
    QVector<Linha> linhas;
    for (const Empresa &e : empresas(true)) {
        if (!e.ativa && !valores.contains(e.id))
            continue;
        Linha l = valores.value(e.id);
        l.empresa = e;
        linhas.push_back(l);
    }
    return linhas;
}

QVector<int> Banco::anosComValores() const {
    QVector<int> anos;
    QSqlQuery q(db);
    q.exec("SELECT DISTINCT ano FROM lancamento ORDER BY ano");
    while (q.next())
        anos.push_back(q.value(0).toInt());
    return anos;
}

QString Banco::salvarEmpresa(Empresa &empresa) {
    const QString nome = texto(empresa.nome).simplified();
    if (nome.isEmpty())
        return "Informe o nome da empresa.";
    for (const Empresa &outra : empresas(true)) {
        if (outra.id != empresa.id && outra.nome.compare(nome, Qt::CaseInsensitive) == 0)
            return outra.ativa ? "Já existe uma empresa com esse nome."
                               : "Essa empresa foi removida antes. Marque \"Mostrar removidas\" e reative.";
    }
    empresa.nome = nome;
    empresa.inscricao = formatar(empresa.inscricao, MoldeInscricao);
    empresa.cnpj = formatar(empresa.cnpj, MoldeCnpj);
    QSqlQuery q(db);
    q.prepare(empresa.id ? "UPDATE empresa SET nome = ?, inscricao = ?, cnpj = ? WHERE id = ?"
                         : "INSERT INTO empresa(nome, inscricao, cnpj) VALUES(?, ?, ?)");
    q.addBindValue(empresa.nome);
    q.addBindValue(texto(empresa.inscricao));
    q.addBindValue(texto(empresa.cnpj));
    if (empresa.id)
        q.addBindValue(empresa.id);
    if (!q.exec())
        return q.lastError().text();
    if (!empresa.id)
        empresa.id = q.lastInsertId().toLongLong();
    return {};
}

QString Banco::definirAtiva(const QVector<qint64> &ids, bool ativa) {
    db.transaction();
    QSqlQuery q(db);
    q.prepare("UPDATE empresa SET ativa = ? WHERE id = ?");
    for (qint64 id : ids) {
        q.addBindValue(ativa ? 1 : 0);
        q.addBindValue(id);
        if (!q.exec()) {
            db.rollback();
            return q.lastError().text();
        }
    }
    return db.commit() ? QString() : db.lastError().text();
}

QString Banco::gravar(const QVector<Lancamento> &lancamentos) {
    if (!db.transaction())
        return db.lastError().text();
    QSqlQuery inserir(db), apagar(db);
    inserir.prepare("INSERT OR REPLACE INTO lancamento(empresa_id, ano, tipo, mes, centavos) VALUES(?, ?, ?, ?, ?)");
    apagar.prepare("DELETE FROM lancamento WHERE empresa_id = ? AND ano = ? AND tipo = ? AND mes = ?");
    for (const Lancamento &l : lancamentos) {
        // Zero não é guardado: assim "tem valores no ano" continua verdadeiro.
        QSqlQuery &q = l.valor ? inserir : apagar;
        q.addBindValue(l.empresa);
        q.addBindValue(l.ano);
        q.addBindValue(static_cast<int>(l.tipo));
        q.addBindValue(l.mes);
        if (l.valor)
            q.addBindValue(l.valor);
        if (!q.exec()) {
            const QString erro = q.lastError().text();
            db.rollback();
            return erro;
        }
    }
    return db.commit() ? QString() : db.lastError().text();
}

QString Banco::copiarPara(const QString &destino) {
    const QString parcial = destino + ".parcial";
    QFile::remove(parcial);
    QSqlQuery q(db);
    q.prepare("VACUUM INTO ?");
    q.addBindValue(parcial);
    if (!q.exec())
        return q.lastError().text();
    QFile::remove(destino);
    return QFile::rename(parcial, destino) ? QString() : "Não foi possível gravar " + destino;
}

QString Banco::importarCsv(const QString &arquivo, int *incluidas) {
    *incluidas = 0;
    QFile f(arquivo);
    if (!f.open(QIODevice::ReadOnly))
        return f.errorString();
    const QByteArray bytes = f.readAll();
    QStringDecoder utf8(QStringDecoder::Utf8);
    QString conteudo = utf8(bytes);
    if (utf8.hasError()) // o Excel em português salva CSV em ANSI
        conteudo = QString::fromLatin1(bytes);
    conteudo.remove(QChar(0xFEFF));

    QStringList nomes;
    for (const Empresa &e : empresas(true))
        nomes << e.nome.toCaseFolded();

    for (const QString &registro : conteudo.split('\n', Qt::SkipEmptyParts)) {
        const QStringList campos = registro.trimmed().split(';');
        Empresa e;
        e.nome = campos.value(0).simplified();
        e.inscricao = campos.value(1);
        e.cnpj = campos.value(2);
        if (e.nome.isEmpty() || e.nome.compare("Nome", Qt::CaseInsensitive) == 0 || nomes.contains(e.nome.toCaseFolded()))
            continue;
        const QString erro = salvarEmpresa(e);
        if (!erro.isEmpty())
            return erro;
        nomes << e.nome.toCaseFolded();
        ++*incluidas;
    }
    return {};
}

QString Banco::config(const QString &chave) const {
    QSqlQuery q(db);
    q.prepare("SELECT valor FROM config WHERE chave = ?");
    q.addBindValue(chave);
    return q.exec() && q.next() ? q.value(0).toString() : QString();
}

void Banco::definirConfig(const QString &chave, const QString &valor) {
    QSqlQuery q(db);
    q.prepare("INSERT OR REPLACE INTO config(chave, valor) VALUES(?, ?)");
    q.addBindValue(chave);
    q.addBindValue(texto(valor));
    q.exec();
}

#include "atualizacao.h"
#include "dados.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QVersionNumber>
#include <atomic>
#include <memory>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <winhttp.h>

namespace {
// Metade pública da chave que assina as releases. Trocar esta chave impede os programas já instalados de atualizar.
constexpr char ChavePublica[] = "9e8f6494815aa6975129fd30f83f91e4e597f5f8f80170ac39187e4fb71cedd4503d0ee4efd7e822d239d66ab895f387672797d8a78cb6cee57496699dcf1f42";
constexpr char Releases[] = "https://github.com/HexAbyss/entradas-saidas/releases/";
constexpr char Pacote[] = "EntradasSaidas.zip";
constexpr qint64 MaiorPacote = 200 * 1024 * 1024;

// Só HTTPS, com limite de tamanho e de tempo.
std::optional<QByteArray> baixar(const QString &url, qint64 maximo, std::atomic<qint64> *recebido = nullptr) {
    const std::wstring endereco = url.toStdWString();
    URL_COMPONENTS partes{};
    partes.dwStructSize = sizeof partes;
    wchar_t servidor[256], caminho[2048];
    partes.lpszHostName = servidor;
    partes.dwHostNameLength = 256;
    partes.lpszUrlPath = caminho;
    partes.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(endereco.c_str(), 0, 0, &partes) || partes.nScheme != INTERNET_SCHEME_HTTPS)
        return std::nullopt;

    using Alca = std::unique_ptr<void, decltype(&WinHttpCloseHandle)>;
    Alca sessao(WinHttpOpen(L"EntradasSaidas", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0),
                &WinHttpCloseHandle);
    if (!sessao)
        return std::nullopt;
    WinHttpSetTimeouts(sessao.get(), 10000, 10000, 15000, 30000);
    Alca conexao(WinHttpConnect(sessao.get(), servidor, partes.nPort, 0), &WinHttpCloseHandle);
    if (!conexao)
        return std::nullopt;
    Alca pedido(WinHttpOpenRequest(conexao.get(), L"GET", caminho, nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE),
                &WinHttpCloseHandle);
    if (!pedido)
        return std::nullopt;
    DWORD regra = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    WinHttpSetOption(pedido.get(), WINHTTP_OPTION_REDIRECT_POLICY, &regra, sizeof regra);
    DWORD status = 0, tamanho = sizeof status;
    if (!WinHttpSendRequest(pedido.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(pedido.get(), nullptr) ||
        !WinHttpQueryHeaders(pedido.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &tamanho, WINHTTP_NO_HEADER_INDEX) ||
        status != 200)
        return std::nullopt;

    QByteArray dados;
    const ULONGLONG comeco = GetTickCount64();
    for (;;) {
        DWORD disponivel = 0, lido = 0;
        if (!WinHttpQueryDataAvailable(pedido.get(), &disponivel))
            return std::nullopt;
        if (!disponivel)
            return dados;
        if (dados.size() + disponivel > maximo || GetTickCount64() - comeco > 10 * 60 * 1000)
            return std::nullopt;
        const qsizetype antes = dados.size();
        dados.resize(antes + disponivel);
        if (!WinHttpReadData(pedido.get(), dados.data() + antes, disponivel, &lido))
            return std::nullopt;
        dados.resize(antes + lido);
        if (recebido)
            *recebido = dados.size();
    }
}

// Não fecha com Esc nem com o X enquanto os arquivos estão sendo trocados.
class Progresso : public QDialog {
public:
    using QDialog::QDialog;
    void reject() override {}
};

void atualizar(QWidget *janela, Banco &banco, const QString &pastaDeDados, const Atualizacao &nova,
               const std::function<void()> &reiniciar) {
    // Uma cópia do banco de antes da versão nova, além das cópias diárias.
    const QString copia = QString("%1/copias/antes-de-%2.db").arg(pastaDeDados, nova.versao);
    QDir().mkpath(pastaDeDados + "/copias");
    QFile::remove(copia);
    const QString falhaNaCopia = banco.copiarPara(copia);
    if (!falhaNaCopia.isEmpty()) {
        QMessageBox::critical(janela, "Não foi possível atualizar",
                              "A cópia de segurança antes da atualização falhou:\n" + falhaNaCopia);
        return;
    }

    Progresso dialogo(janela, Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint);
    dialogo.setWindowTitle("Atualizando");
    dialogo.setMinimumWidth(420);
    auto *coluna = new QVBoxLayout(&dialogo);
    coluna->setContentsMargins(24, 24, 24, 24);
    coluna->setSpacing(14);
    coluna->addWidget(new QLabel("Baixando a versão " + nova.versao + ". O programa vai reabrir sozinho."));
    auto *barra = new QProgressBar;
    barra->setRange(0, 100);
    coluna->addWidget(barra);

    auto recebido = std::make_shared<std::atomic<qint64>>(0);
    auto erro = std::make_shared<QString>();
    const QString pasta = QCoreApplication::applicationDirPath();
    std::unique_ptr<QThread> trabalho(QThread::create([nova, pasta, recebido, erro] {
        const auto zip = baixar(Releases + QString("download/v%1/%2").arg(nova.versao, Pacote), nova.tamanho,
                                recebido.get());
        if (!zip || zip->size() != nova.tamanho ||
            QCryptographicHash::hash(*zip, QCryptographicHash::Sha256).toHex() != nova.sha256.toLatin1())
            *erro = "O download falhou. Verifique a internet e abra o programa de novo.";
        else
            *erro = instalarPacote(*zip, pasta);
    }));
    QTimer relogio;
    QObject::connect(&relogio, &QTimer::timeout, &dialogo,
                     [&] { barra->setValue(int(*recebido * 100 / nova.tamanho)); });
    QObject::connect(trabalho.get(), &QThread::finished, &dialogo, &QDialog::accept);
    relogio.start(100);
    trabalho->start();
    dialogo.exec();
    trabalho->wait();

    if (erro->isEmpty())
        reiniciar();
    else
        QMessageBox::critical(janela, "Não foi possível atualizar", *erro);
}
}

bool assinaturaValida(const QByteArray &chave, const QByteArray &dados, const QByteArray &assinatura) {
    if (chave.size() != 64 || assinatura.size() != 64)
        return false;
    QByteArray resumo = QCryptographicHash::hash(dados, QCryptographicHash::Sha256), copia = assinatura;
    const BCRYPT_ECCKEY_BLOB cabecalho{BCRYPT_ECDSA_PUBLIC_P256_MAGIC, 32};
    QByteArray blob = QByteArray(reinterpret_cast<const char *>(&cabecalho), sizeof cabecalho) + chave;
    BCRYPT_ALG_HANDLE algoritmo = nullptr;
    if (BCryptOpenAlgorithmProvider(&algoritmo, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) != 0)
        return false;
    BCRYPT_KEY_HANDLE k = nullptr;
    const bool confere =
        BCryptImportKeyPair(algoritmo, nullptr, BCRYPT_ECCPUBLIC_BLOB, &k, reinterpret_cast<PUCHAR>(blob.data()),
                            ULONG(blob.size()), 0) == 0 &&
        BCryptVerifySignature(k, nullptr, reinterpret_cast<PUCHAR>(resumo.data()), ULONG(resumo.size()),
                              reinterpret_cast<PUCHAR>(copia.data()), ULONG(copia.size()), 0) == 0;
    if (k)
        BCryptDestroyKey(k);
    BCryptCloseAlgorithmProvider(algoritmo, 0);
    return confere;
}

std::optional<Atualizacao> lerManifesto(const QByteArray &manifesto, const QByteArray &assinatura,
                                        const QByteArray &chave, const QString &instalada) {
    if (!assinaturaValida(chave, manifesto, assinatura))
        return std::nullopt;
    const QJsonObject o = QJsonDocument::fromJson(manifesto).object();
    Atualizacao nova{o["versao"].toString(), o["notas"].toString(), o["sha256"].toString(),
                     o["tamanho"].toInteger()};
    static const QRegularExpression versao(R"(\A\d{1,6}\.\d{1,6}\.\d{1,6}\z)"), resumo(R"(\A[0-9a-f]{64}\z)");
    if (o["programa"].toString() != "EntradasSaidas" || !versao.match(nova.versao).hasMatch() ||
        !resumo.match(nova.sha256).hasMatch() || nova.tamanho < 1 || nova.tamanho > MaiorPacote)
        return std::nullopt;
    // Versão igual ou menor é ignorada: um manifesto antigo não faz o programa voltar atrás.
    if (QVersionNumber::fromString(nova.versao) <= QVersionNumber::fromString(instalada))
        return std::nullopt;
    return nova;
}

QString instalarPacote(const QByteArray &zip, const QString &pasta) {
    const QString trabalho = pasta + "/atualizacao-temp", novo = trabalho + "/novo";
    QDir(trabalho).removeRecursively();
    const QString semGravacao = "Não foi possível gravar na pasta do programa. Nada foi alterado.";
    QFile arquivo(trabalho + "/pacote.zip");
    if (!QDir().mkpath(novo) || !arquivo.open(QIODevice::WriteOnly) || arquivo.write(zip) != zip.size())
        return semGravacao;
    arquivo.close();

    // O tar do próprio Windows; o caminho completo evita pegar outro tar que esteja no PATH.
    QProcess tar;
    tar.start(qEnvironmentVariable("SystemRoot") + "/System32/tar.exe", {"-xf", arquivo.fileName(), "-C", novo});
    if (!tar.waitForFinished(120000) || tar.exitStatus() != QProcess::NormalExit || tar.exitCode() != 0 ||
        !QFile::exists(novo + "/EntradasSaidas.exe")) {
        QDir(trabalho).removeRecursively();
        return "O pacote baixado não abriu. Nada foi alterado.";
    }

    // Um arquivo em uso no Windows não pode ser sobrescrito, mas pode ser renomeado.
    // shortcut: se o computador desligar no meio da troca, é preciso extrair o pacote de novo à mão.
    QDir raiz;
    QVector<QPair<QString, bool>> trocados; // destino e se havia um arquivo antes
    QDirIterator itens(novo, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    bool falhou = false;
    while (!falhou && itens.hasNext()) {
        const QString origem = itens.next();
        const QString destino = pasta + origem.mid(novo.size());
        raiz.mkpath(QFileInfo(destino).path());
        const bool havia = QFile::exists(destino);
        if (havia) {
            QFile::remove(destino + ".old");
            if (!raiz.rename(destino, destino + ".old")) {
                falhou = true;
                break;
            }
        }
        if (!raiz.rename(origem, destino)) {
            if (havia)
                raiz.rename(destino + ".old", destino);
            falhou = true;
            break;
        }
        trocados.push_back({destino, havia});
    }
    if (falhou) {
        for (const auto &[destino, havia] : trocados) {
            QFile::remove(destino);
            if (havia)
                raiz.rename(destino + ".old", destino);
        }
        QDir(trabalho).removeRecursively();
        return "Um arquivo do programa não pôde ser trocado. Nada foi alterado.";
    }

    // Anota o que sobrou renomeado, para apagar só isso na próxima abertura.
    QFile lista(pasta + "/atualizacao-antigos.txt");
    if (lista.open(QIODevice::WriteOnly | QIODevice::Append))
        for (const auto &[destino, havia] : trocados)
            if (havia)
                lista.write((destino.mid(pasta.size() + 1) + ".old\n").toUtf8());
    QDir(trabalho).removeRecursively();
    return {};
}

void apagarRestos(const QString &pasta) {
    QDir(pasta + "/atualizacao-temp").removeRecursively();
    QFile lista(pasta + "/atualizacao-antigos.txt");
    if (!lista.open(QIODevice::ReadOnly))
        return;
    QByteArray ficaram;
    for (const QByteArray &linha : lista.readAll().split('\n')) {
        const QString nome = QString::fromUtf8(linha.trimmed());
        if (!nome.endsWith(".old") || nome.contains("..") || QDir::isAbsolutePath(nome))
            continue;
        if (!QFile::remove(pasta + "/" + nome) && QFile::exists(pasta + "/" + nome))
            ficaram += linha.trimmed() + '\n'; // a versão anterior ainda está fechando
    }
    lista.close();
    if (ficaram.isEmpty())
        lista.remove();
    else if (lista.open(QIODevice::WriteOnly))
        lista.write(ficaram);
}

void verificarAtualizacao(QWidget *janela, Banco &banco, const QString &pastaDeDados,
                          std::function<void()> reiniciar) {
    auto achada = std::make_shared<std::optional<Atualizacao>>();
    QThread *busca = QThread::create([achada] {
        const QString manifesto = Releases + QString("latest/download/update.json");
        const auto dados = baixar(manifesto, 128 * 1024);
        const auto assinatura = dados ? baixar(manifesto + ".sig", 64) : std::nullopt;
        if (assinatura) // sem internet, o programa só segue em frente
            *achada = lerManifesto(*dados, *assinatura, QByteArray::fromHex(ChavePublica), APP_VERSION);
    });
    QObject::connect(busca, &QThread::finished, janela, [janela, &banco, pastaDeDados, reiniciar, achada] {
        if (!*achada)
            return;
        const Atualizacao &nova = **achada;
        QMessageBox pergunta(QMessageBox::Information, "Atualização disponível",
                             QString("A versão %1 está disponível. Você está na %2.").arg(nova.versao, APP_VERSION),
                             QMessageBox::NoButton, janela);
        pergunta.setTextFormat(Qt::PlainText);
        pergunta.setInformativeText(nova.notas + (nova.notas.isEmpty() ? "" : "\n\n") +
                                    "Os seus dados não são alterados.");
        auto *agora = pergunta.addButton("Atualizar agora", QMessageBox::AcceptRole);
        pergunta.addButton("Depois", QMessageBox::RejectRole);
        pergunta.setDefaultButton(agora);
        pergunta.exec();
        if (pergunta.clickedButton() == agora)
            atualizar(janela, banco, pastaDeDados, nova, reiniciar);
    });
    QObject::connect(busca, &QThread::finished, busca, &QObject::deleteLater);
    busca->start();
}

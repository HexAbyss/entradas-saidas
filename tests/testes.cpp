// Uso: testes <pasta de saída>. Grava as capturas das abas e um PDF de amostra.
#include "atualizacao.h"
#include "dados.h"
#include "estilo.h"
#include "janela.h"
#include "relatorio.h"

#include <QComboBox>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QProcess>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <cstdio>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>

static int falhas = 0;
#define CONFERE(x)                                                       \
    do {                                                                 \
        if (!(x)) {                                                      \
            std::fprintf(stderr, "falhou na linha %d: %s\n", __LINE__, #x); \
            ++falhas;                                                    \
        }                                                                \
    } while (false)

static void escrever(const QString &caminho, const QByteArray &conteudo) {
    QDir().mkpath(QFileInfo(caminho).path());
    QFile f(caminho);
    CONFERE(f.open(QIODevice::WriteOnly) && f.write(conteudo) == conteudo.size());
}

static QByteArray ler(const QString &caminho) {
    QFile f(caminho);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// Atualização: só entra o que foi assinado com a chave certa, e a troca de arquivos é tudo ou nada.
static void testarAtualizacao(const QString &saida) {
    BCRYPT_ALG_HANDLE algoritmo = nullptr;
    BCRYPT_KEY_HANDLE chave = nullptr;
    CONFERE(BCryptOpenAlgorithmProvider(&algoritmo, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) == 0);
    CONFERE(BCryptGenerateKeyPair(algoritmo, &chave, 256, 0) == 0 && BCryptFinalizeKeyPair(chave, 0) == 0);
    QByteArray blob(sizeof(BCRYPT_ECCKEY_BLOB) + 64, 0);
    ULONG n = 0;
    CONFERE(BCryptExportKey(chave, nullptr, BCRYPT_ECCPUBLIC_BLOB, reinterpret_cast<PUCHAR>(blob.data()),
                            ULONG(blob.size()), &n, 0) == 0);
    const QByteArray publica = blob.mid(sizeof(BCRYPT_ECCKEY_BLOB));
    const auto assinar = [&](const QByteArray &dados) {
        QByteArray resumo = QCryptographicHash::hash(dados, QCryptographicHash::Sha256), assinatura(64, 0);
        CONFERE(BCryptSignHash(chave, nullptr, reinterpret_cast<PUCHAR>(resumo.data()), ULONG(resumo.size()),
                               reinterpret_cast<PUCHAR>(assinatura.data()), 64, &n, 0) == 0);
        return assinatura;
    };

    const QByteArray manifesto = "{\"programa\":\"EntradasSaidas\",\"versao\":\"1.2.0\",\"notas\":\"Novidades\","
                                 "\"sha256\":\"" + QByteArray(64, 'a') + "\",\"tamanho\":10}";
    const QByteArray assinatura = assinar(manifesto);
    const auto nova = lerManifesto(manifesto, assinatura, publica, "1.1.9");
    CONFERE(nova && nova->versao == "1.2.0" && nova->notas == "Novidades" && nova->tamanho == 10);
    CONFERE(!lerManifesto(manifesto, assinatura, publica, "1.2.0"));  // já está nela
    CONFERE(!lerManifesto(manifesto, assinatura, publica, "1.10.0")); // nunca volta atrás
    CONFERE(!lerManifesto(QByteArray(manifesto).replace("1.2.0", "1.3.0"), assinatura, publica, "1.0.0"));
    CONFERE(!lerManifesto(manifesto, assinatura, QByteArray(64, 'k'), "1.0.0"));
    const QByteArray outro = QByteArray(manifesto).replace("EntradasSaidas", "OutroPrograma");
    CONFERE(!lerManifesto(outro, assinar(outro), publica, "1.0.0"));
    BCryptDestroyKey(chave);
    BCryptCloseAlgorithmProvider(algoritmo, 0);

    const QString programa = saida + "/programa", origem = saida + "/pacote";
    QDir(programa).removeRecursively();
    QDir(origem).removeRecursively();
    escrever(programa + "/EntradasSaidas.exe", "velho");
    escrever(programa + "/plugins/a.dll", "velho");
    escrever(programa + "/empresas.csv", "meus dados");
    escrever(origem + "/EntradasSaidas.exe", "novo");
    escrever(origem + "/plugins/a.dll", "novo");
    escrever(origem + "/plugins/b.dll", "novo");
    CONFERE(QProcess::execute(qEnvironmentVariable("SystemRoot") + "/System32/tar.exe",
                              {"-a", "-c", "-f", saida + "/pacote.zip", "-C", origem, "."}) == 0);
    const QByteArray zip = ler(saida + "/pacote.zip");

    CONFERE(!instalarPacote("isto não é um zip", programa).isEmpty());
    CONFERE(ler(programa + "/EntradasSaidas.exe") == "velho");

    // Um arquivo preso no meio da troca desfaz o que já tinha sido trocado.
    const std::wstring preso = QDir::toNativeSeparators(programa + "/plugins/a.dll").toStdWString();
    HANDLE trava = CreateFileW(preso.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CONFERE(trava != INVALID_HANDLE_VALUE);
    CONFERE(!instalarPacote(zip, programa).isEmpty());
    CloseHandle(trava);
    CONFERE(ler(programa + "/EntradasSaidas.exe") == "velho" && ler(programa + "/plugins/a.dll") == "velho");
    CONFERE(!QFile::exists(programa + "/plugins/b.dll"));

    CONFERE(instalarPacote(zip, programa).isEmpty());
    CONFERE(ler(programa + "/EntradasSaidas.exe") == "novo" && ler(programa + "/plugins/a.dll") == "novo");
    CONFERE(ler(programa + "/plugins/b.dll") == "novo" && ler(programa + "/empresas.csv") == "meus dados");
    CONFERE(QFile::exists(programa + "/plugins/a.dll.old"));
    apagarRestos(programa);
    CONFERE(!QFile::exists(programa + "/plugins/a.dll.old") && !QFile::exists(programa + "/EntradasSaidas.exe.old"));
    CONFERE(!QFile::exists(programa + "/atualizacao-antigos.txt") && !QDir(programa + "/atualizacao-temp").exists());
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    aplicarEstilo(app);
    const QString saida = argc > 1 ? argv[1] : "capturas";
    QDir().mkpath(saida);

    CONFERE(lerValor("1.234,56") == 123456);
    CONFERE(lerValor("R$ 1.500") == 150000);
    CONFERE(lerValor("1500.5") == 150050);
    CONFERE(lerValor("-10,1") == -1010);
    CONFERE(lerValor("") == 0);
    CONFERE(!lerValor("abc"));
    CONFERE(!lerValor("1,234.56"));
    CONFERE(!lerValor("12.34.56"));
    CONFERE(formatarValor(123456789) == "1.234.567,89");
    CONFERE(formatarValor(-5) == "-0,05");
    CONFERE(com25(10000) == 12500);
    CONFERE(com25(2) == 3);
    CONFERE(diferenca(12500, 10000) == 0);
    CONFERE(diferenca(10000, 10000) == -2500);
    CONFERE(cnpjValido("11.222.333/0001-81"));
    CONFERE(!cnpjValido("11.222.333/0001-82"));
    CONFERE(cnpjValido("12.ABC.345/01DE-35"));
    CONFERE(!cnpjValido("00.000.000/0000-00"));
    CONFERE(mascarar("0612", MoldeInscricao) == "06.12");
    CONFERE(mascarar("061234567", MoldeInscricao) == "06.123456-7");
    CONFERE(mascarar("11222333000181", MoldeCnpj) == "11.222.333/0001-81");
    CONFERE(mascarar("12abc34501de35", MoldeCnpj) == "12.ABC.345/01DE-35");
    CONFERE(mascarar("0612345678", MoldeInscricao) == "0612345678"); // a mais: não corta
    CONFERE(formatar("06765432-1", MoldeInscricao) == "06.765432-1");
    CONFERE(formatar("11.444.777.0001/61", MoldeCnpj) == "11.444.777/0001-61");
    CONFERE(formatar("ISENTO", MoldeInscricao) == "ISENTO");
    CONFERE(formatar("123", MoldeInscricao) == "123");

    testarAtualizacao(saida);

    const QString arquivo = saida + "/teste.db";
    QFile::remove(arquivo);
    Banco banco;
    CONFERE(banco.abrir(arquivo).isEmpty());
    Empresa zeta{0, "Zeta Comércio", "", ""};
    Empresa alfa{0, "  Álvaro   Materiais ", "06.000000-0", "11.222.333/0001-81"};
    CONFERE(banco.salvarEmpresa(zeta).isEmpty());
    CONFERE(banco.salvarEmpresa(alfa).isEmpty());
    CONFERE(alfa.nome == "Álvaro Materiais");
    Empresa repetida{0, "zeta comércio", "", ""};
    CONFERE(!banco.salvarEmpresa(repetida).isEmpty());
    CONFERE(banco.empresas(false).first().id == alfa.id); // acento não vai para o fim

    CONFERE(banco.gravar({{zeta.id, 2024, Tipo::Entradas, 0, 100000},
                          {zeta.id, 2024, Tipo::Saidas, 0, 90000},
                          {alfa.id, 2025, Tipo::Saidas, 2, 5000}})
                .isEmpty());
    CONFERE(banco.linhas(2024).size() == 2);
    CONFERE(banco.linhas(2024)[1].negativa());
    CONFERE(banco.linhas(2025)[1].total(Tipo::Saidas) == 0); // anos separados

    CONFERE(banco.definirAtiva({zeta.id}, false).isEmpty());
    CONFERE(banco.linhas(2024).size() == 2); // histórico fica
    CONFERE(banco.linhas(2025).size() == 1);
    CONFERE(banco.definirAtiva({zeta.id}, true).isEmpty());

    CONFERE(banco.gravar({{alfa.id, 2025, Tipo::Saidas, 2, 0}}).isEmpty());
    CONFERE(banco.anosComValores() == QVector<int>{2024});

    QFile csv(saida + "/lista.csv");
    CONFERE(csv.open(QIODevice::WriteOnly));
    csv.write("Nome;Inscricao;CNPJ\r\nZeta Com\xC3\xA9rcio;;\r\nNova Ltda;123;456\r\n");
    csv.close();
    int incluidas = 0;
    CONFERE(banco.importarCsv(csv.fileName(), &incluidas).isEmpty());
    CONFERE(incluidas == 1);

    Empresa semPontos{0, "Sem Pontos", "069876543", "11444777000161"};
    CONFERE(banco.salvarEmpresa(semPontos).isEmpty());
    CONFERE(semPontos.inscricao == "06.987654-3" && semPontos.cnpj == "11.444.777/0001-61");
    CONFERE(banco.definirAtiva({semPontos.id}, false).isEmpty()); // fora das contagens abaixo

    CONFERE(banco.copiarPara(saida + "/copia.db").isEmpty());
    CONFERE(QFile::exists(saida + "/copia.db"));

    const QString pdf = saida + "/amostra.pdf";
    CONFERE(exportarPdf(pdf, banco.linhas(2024), 2024).isEmpty());
    QFile gerado(pdf);
    CONFERE(gerado.open(QIODevice::ReadOnly));
    CONFERE(gerado.readAll().contains("/Count 3"));
    CONFERE(!exportarPdf(pdf, {}, 2024).isEmpty());

    // Tabelas das abas: deitadas, com nomes compridos, valores grandes e várias páginas.
    QVector<Linha> muitas;
    for (int i = 0; i < 90; ++i) {
        Linha l;
        l.empresa.nome = i % 7 ? QString("Comercial de Exemplo %1 LTDA").arg(i)
                               : QString("Distribuidora de Materiais de Construção e Ferragens %1 LTDA ME").arg(i);
        for (int mes = 0; mes < 12; ++mes) {
            l.entradas[mes] = 100000000 + i * 1234567 + mes;
            l.saidas[mes] = i % 3 ? 190000000 : 0;
        }
        muitas << l;
    }
    const std::pair<Tabela, const char *> tabelas[] = {
        {Tabela::Entradas, "tabela-entradas"}, {Tabela::Saidas, "tabela-saidas"}, {Tabela::Geral, "tabela-geral"}};
    for (const auto &[qual, nome] : tabelas) {
        const QString destino = saida + "/" + nome + ".pdf";
        CONFERE(exportarTabela(destino, qual, muitas, 2024).isEmpty());
        QFile f(destino);
        CONFERE(f.open(QIODevice::ReadOnly));
        const QByteArray conteudo = f.readAll();
        CONFERE(conteudo.contains("/MediaBox [0 0 842")); // A4 deitado
        CONFERE(!conteudo.contains("/Count 1\n"));
    }
    CONFERE(!exportarTabela(pdf + ".x", Tabela::Geral, {}, 2024).isEmpty());

    CONFERE(nomeDeArquivo("A/B: \"C\" LTDA.") == "A-B- -C- LTDA");
    const QString base = saida + "/separados";
    QDir(base).removeRecursively();
    CONFERE(QDir().mkpath(base));
    QString primeira, segunda;
    CONFERE(exportarSeparados(base, "Relatorios 2024", banco.linhas(2024), 2024, &primeira).isEmpty());
    CONFERE(QDir(primeira).entryList({"*.pdf"}).size() == 3);
    CONFERE(QDir(primeira).exists("Zeta Comércio - 2024.pdf"));
    CONFERE(exportarSeparados(base, "Relatorios 2024", banco.linhas(2024), 2024, &segunda).isEmpty());
    CONFERE(segunda.endsWith("Relatorios 2024 (2)")); // não mistura com a exportação anterior

    banco.definirConfig("ano", "2024");
    Janela janela(banco);
    janela.resize(1366, 768);
    janela.show();
    app.processEvents();

    // Colar um bloco do Excel, recusar lixo e desfazer.
    janela.abas->setCurrentIndex(1);
    janela.entradas->setCurrentIndex(janela.entradas->model()->index(0, 0));
    CONFERE(janela.entradas->colar("1.000,00\t2.000,00\r\n300\t\r\n"));
    CONFERE(banco.linhas(2024)[0].entradas[1] == 200000);
    CONFERE(banco.linhas(2024)[1].entradas[0] == 30000);
    janela.entradas->desfazer();
    CONFERE(banco.linhas(2024)[0].total(Tipo::Entradas) == 0);
    CONFERE(banco.linhas(2024)[2].entradas[0] == 100000);
    CONFERE(janela.entradas->colar("1.000,00\t2.000,00\n300\t400"));

    // Muitas linhas e um valor grande, para as capturas mostrarem o uso real.
    for (int i = 1; i <= 24; ++i) {
        Empresa e{0, QString("Comercial de Exemplo %1 LTDA").arg(i, 2, 10, QChar('0')), "060000000", ""};
        CONFERE(banco.salvarEmpresa(e).isEmpty());
        CONFERE(banco.gravar({{e.id, 2024, Tipo::Entradas, i % 12, 100000 * i},
                              {e.id, 2024, Tipo::Saidas, i % 12, i % 3 ? 150000 * i : 1234567890}})
                    .isEmpty());
    }

    const char *const nomes[] = {"1-impressao", "2-entradas", "3-saidas", "4-geral", "5-banco"};
    for (int i = 0; i < janela.abas->count(); ++i) {
        janela.abas->setCurrentIndex(i);
        app.processEvents();
        CONFERE(janela.grab().save(saida + "/" + nomes[i] + ".png"));
    }

    // Ao abrir uma aba de lançamento, o teclado está na tabela, não no botão.
    janela.abas->setCurrentIndex(1);
    app.processEvents();
    CONFERE(dynamic_cast<Grade *>(janela.focusWidget()));

    // Maximizada em tela grande, a fonte tem de ser a mesma.
    janela.resize(1920, 1080);
    janela.abas->setCurrentIndex(0);
    app.processEvents();
    CONFERE(janela.grab().save(saida + "/6-impressao-grande.png"));

    for (QPushButton *botao : janela.findChildren<QPushButton *>()) {
        if (QMenu *menu = botao->menu()) {
            menu->popup(botao->mapToGlobal(QPoint(0, botao->height())));
            app.processEvents();
            CONFERE(menu->actions().size() == 2);
            CONFERE(menu->grab().save(saida + "/7-menu.png"));
            menu->close();
        }
    }

    // Trocar o modo de cor com o programa aberto repinta as tabelas; o PDF continua claro.
    const auto *cadastro = janela.findChild<QTableWidget *>();
    aplicarEstilo(app, true);
    janela.aplicarTema();
    CONFERE(cadastro->item(0, 0)->background().color() == Escura.zebra);
    for (int i = 0; i < janela.abas->count(); ++i) {
        janela.abas->setCurrentIndex(i);
        app.processEvents();
        CONFERE(janela.grab().save(saida + "/escuro-" + nomes[i] + ".png"));
    }
    for (QPushButton *botao : janela.findChildren<QPushButton *>()) {
        if (QMenu *menu = botao->menu()) {
            menu->popup(botao->mapToGlobal(QPoint(0, botao->height())));
            app.processEvents();
            CONFERE(menu->grab().save(saida + "/escuro-7-menu.png"));
            menu->close();
        }
    }
    QTimer::singleShot(200, &janela, [&] {
        if (QWidget *dialogo = QApplication::activeModalWidget()) {
            dialogo->grab().save(saida + "/escuro-8-cadastro.png");
            static_cast<QDialog *>(dialogo)->reject();
        }
    });
    for (QPushButton *botao : janela.findChildren<QPushButton *>())
        if (botao->text() == "Adicionar empresa")
            botao->click();
    aplicarEstilo(app, false);
    janela.aplicarTema();
    CONFERE(cadastro->item(0, 0)->background().color() == Clara.zebra);

    // No cadastro, só os números são digitados; a pontuação entra sozinha.
    bool abriu = false;
    QTimer::singleShot(200, &janela, [&] {
        QWidget *dialogo = QApplication::activeModalWidget();
        if (!dialogo)
            return;
        abriu = true;
        const auto tecla = [](QLineEdit *campo, int chave, const QString &texto) {
            QKeyEvent evento(QEvent::KeyPress, chave, Qt::NoModifier, texto);
            QApplication::sendEvent(campo, &evento);
        };
        auto *inscricao = dialogo->findChild<QLineEdit *>("inscricao");
        auto *cnpj = dialogo->findChild<QLineEdit *>("cnpj");
        for (const QChar c : QString("061234567"))
            tecla(inscricao, 0, c);
        for (const QChar c : QString("11222333000181"))
            tecla(cnpj, 0, c);
        CONFERE(inscricao->text() == "06.123456-7");
        CONFERE(cnpj->text() == "11.222.333/0001-81");
        CONFERE(dialogo->grab().save(saida + "/8-cadastro.png"));
        // Apagar e corrigir no meio mantém o cursor no lugar.
        inscricao->setCursorPosition(4); // 06.1|23456-7
        tecla(inscricao, Qt::Key_Backspace, {});
        tecla(inscricao, 0, "5");
        CONFERE(inscricao->text() == "06.523456-7");
        CONFERE(inscricao->cursorPosition() == 4);
        static_cast<QDialog *>(dialogo)->reject();
    });
    for (QPushButton *botao : janela.findChildren<QPushButton *>())
        if (botao->text() == "Adicionar empresa")
            botao->click();
    CONFERE(abriu);

    janela.findChild<QPushButton *>("anoSeguinte")->click();
    CONFERE(banco.config("ano") == "2025");
    janela.findChild<QPushButton *>("anoAnterior")->click();
    CONFERE(banco.config("ano") == "2024");

    std::printf(falhas ? "%d falha(s)\n" : "tudo certo\n", falhas);
    return falhas ? 1 : 0;
}

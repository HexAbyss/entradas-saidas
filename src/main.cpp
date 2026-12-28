#include "atualizacao.h"
#include "dados.h"
#include "estilo.h"
#include "janela.h"

#include <QDate>
#include <QDir>
#include <QLibraryInfo>
#include <QLockFile>
#include <QMessageBox>
#include <QProcess>
#include <QStandardPaths>
#include <QStyleHints>
#include <QTranslator>

namespace {
// Uma cópia por dia de uso; ficam as 30 mais recentes.
void copiaDoDia(Banco &banco, const QString &pasta) {
    QDir copias(pasta + "/copias");
    copias.mkpath(".");
    const QString hoje = copias.filePath("dados-" + QDate::currentDate().toString("yyyy-MM-dd") + ".db");
    if (QFile::exists(hoje) || banco.empresas(true).isEmpty())
        return;
    const QString erro = banco.copiarPara(hoje);
    if (!erro.isEmpty()) {
        QMessageBox::warning(nullptr, "Entradas x Saídas", "A cópia de segurança automática falhou:\n" + erro);
        return;
    }
    const QStringList antigas = copias.entryList({"dados-*.db"}, QDir::Files, QDir::Name);
    for (int i = 0; i < antigas.size() - 30; ++i)
        copias.remove(antigas[i]);
}
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("EntradasSaidas");
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    QTranslator traducao;
    for (const QString &pasta : {app.applicationDirPath() + "/translations",
                                 QLibraryInfo::path(QLibraryInfo::TranslationsPath)}) {
        if (traducao.load("qt_pt_BR", pasta) || traducao.load("qtbase_pt_BR", pasta)) {
            app.installTranslator(&traducao);
            break;
        }
    }
    const auto modoEscuro = [&app] { return app.styleHints()->colorScheme() == Qt::ColorScheme::Dark; };
    aplicarEstilo(app, modoEscuro());

    QString pasta = qEnvironmentVariable("ENTRADAS_SAIDAS_DADOS");
    if (pasta.isEmpty())
        pasta = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (!QDir().mkpath(pasta)) {
        QMessageBox::critical(nullptr, "Entradas x Saídas", "Não foi possível criar a pasta de dados:\n" + pasta);
        return 1;
    }
    QLockFile trava(pasta + "/aberto.lock");
    trava.setStaleLockTime(0);
    if (!trava.tryLock(100)) {
        QMessageBox::warning(nullptr, "Entradas x Saídas",
                             trava.error() == QLockFile::LockFailedError
                                 ? "O programa já está aberto."
                                 : "Não foi possível gravar na pasta de dados:\n" + pasta);
        return 1;
    }

    const QString arquivo = pasta + "/dados.db";
    Banco banco;
    const QString erro = banco.abrir(arquivo);
    if (!erro.isEmpty()) {
        QMessageBox::critical(nullptr, "Entradas x Saídas",
                              "Não foi possível abrir o banco de dados:\n" + erro + "\n\nAs cópias ficam em:\n" +
                                  QDir::toNativeSeparators(pasta + "/copias"));
        return 1;
    }

    // Primeira abertura: carrega a lista que acompanha o programa.
    const QString inicial = app.applicationDirPath() + "/empresas.csv";
    if (banco.empresas(true).isEmpty() && QFile::exists(inicial)) {
        int incluidas = 0;
        const QString falha = banco.importarCsv(inicial, &incluidas);
        if (!falha.isEmpty())
            QMessageBox::warning(nullptr, "Entradas x Saídas", "A lista inicial não foi importada:\n" + falha);
    }
    copiaDoDia(banco, pasta);

    apagarRestos(app.applicationDirPath());
    Janela janela(banco);
    vestirJanela(janela);
    janela.showMaximized();
    // Trocar o Windows entre claro e escuro troca o programa na hora. Na fila, para vir depois do Qt.
    QObject::connect(
        app.styleHints(), &QStyleHints::colorSchemeChanged, &janela,
        [&] {
            aplicarEstilo(app, modoEscuro());
            vestirJanela(janela);
            janela.aplicarTema();
        },
        Qt::QueuedConnection);
    bool reiniciar = false;
    verificarAtualizacao(&janela, banco, pasta, [&] {
        reiniciar = true;
        app.quit();
    });
    const int fim = app.exec();
    if (reiniciar) {
        trava.unlock(); // a versão nova precisa da trava
        QProcess::startDetached(app.applicationFilePath(), {}, app.applicationDirPath());
    }
    return fim;
}

#pragma once

#include <QByteArray>
#include <QString>
#include <functional>
#include <optional>

class Banco;
class QWidget;

// O programa se atualiza pela release mais recente do GitHub, que leva um manifesto assinado
// (ver docs/UPDATING.md). A chave privada não está no repositório.
struct Atualizacao {
    QString versao, notas, sha256;
    qint64 tamanho = 0;
};

// Chave de 64 bytes (ECDSA P-256, X e Y) e assinatura de 64 bytes sobre o SHA-256 dos dados.
bool assinaturaValida(const QByteArray &chave, const QByteArray &dados, const QByteArray &assinatura);
// Só devolve algo se a assinatura confere e a versão é mais nova que a instalada.
std::optional<Atualizacao> lerManifesto(const QByteArray &manifesto, const QByteArray &assinatura,
                                        const QByteArray &chave, const QString &instalada);
// Troca os arquivos da pasta do programa pelos do pacote. Se algo falhar, volta tudo. Vazio quando deu certo.
QString instalarPacote(const QByteArray &zip, const QString &pasta);
// Apaga os arquivos antigos que uma atualização anterior deixou renomeados.
void apagarRestos(const QString &pasta);
// Consulta em segundo plano; havendo versão nova, pergunta, instala e chama "reiniciar".
void verificarAtualizacao(QWidget *janela, Banco &banco, const QString &pastaDeDados,
                          std::function<void()> reiniciar);

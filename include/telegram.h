#pragma once

#include <Arduino.h>

// Envia uma mensagem para o chat configurado em secrets.h (TELEGRAM_CHAT_ID).
void telegramNotify(const String &text);

// Busca comandos novos (getUpdates) e aplica no ar-condicionado. Nao bloqueia:
// respeita um intervalo minimo entre polls, entao pode ser chamada a cada loop().
void telegramPoll();

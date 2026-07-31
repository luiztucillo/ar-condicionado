#pragma once

#include <WebServer.h>

extern WebServer server;

// Registra as rotas ("/", "/api/...") e inicia o servidor.
void apiServerBegin();

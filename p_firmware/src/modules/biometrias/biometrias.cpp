#include "modules/biometrias/biometrias.h"

namespace BiometriasModule {

namespace {

void esperarSemBloquear(unsigned long intervaloMs, void (*duranteEspera)()) {
  unsigned long inicioEspera = millis();
  while (millis() - inicioEspera < intervaloMs) {
    if (duranteEspera != nullptr) {
      duranteEspera();
    }
    yield();
  }
}

}

void init(Contexto& contexto, HardwareSerial& serial, Adafruit_Fingerprint& sensor) {
  contexto.disponivel = false;
  contexto.serial = &serial;
  contexto.sensor = &sensor;
  contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
}

bool iniciar(Contexto& contexto, int baudRate, int rxPin, int txPin) {
  contexto.serial->begin(baudRate, SERIAL_8N1, rxPin, txPin);
  contexto.sensor->begin(baudRate);

  if (contexto.sensor->verifyPassword()) {
    contexto.disponivel = true;
    return true;
  }

  contexto.disponivel = false;
  return false;
}

void imprimirStatus(Contexto& contexto) {
  if (!contexto.disponivel) {
    Serial.println("AS608 nao disponivel.");
    return;
  }

  contexto.sensor->getTemplateCount();

  Serial.println("AS608 funcionando.");
  Serial.print("Digitais cadastradas: ");
  Serial.println(contexto.sensor->templateCount);
}

int definirArmarioPorDigital(int idDigital) {
  if (idDigital == 1) {
    return 1;
  }

  if (idDigital == 2) {
    return 2;
  }

  return 0;
}

int procurarDigital(
  Contexto& contexto,
  unsigned long tempoLimiteMs,
  void (*duranteEspera)()
) {
  if (!contexto.disponivel) {
    Serial.println("AS608 nao disponivel.");
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::SensorIndisponivel;
    return -1;
  }

  unsigned long inicioBusca = millis();
  uint8_t p = FINGERPRINT_NOFINGER;

  Serial.println("Aguardando dedo no sensor...");

  while (millis() - inicioBusca < tempoLimiteMs) {
    p = contexto.sensor->getImage();

    if (p == FINGERPRINT_OK) {
      Serial.println();
      Serial.println("Imagem capturada.");
      break;
    }

    if (p == FINGERPRINT_NOFINGER) {
      Serial.print(".");
      if (duranteEspera != nullptr) {
        duranteEspera();
      }
      esperarSemBloquear(200, duranteEspera);
      continue;
    }

    Serial.print("Erro ao capturar imagem. Codigo: ");
    Serial.println(p);
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
    return -1;
  }

  if (p != FINGERPRINT_OK) {
    Serial.println();
    Serial.println("Tempo esgotado. Nenhum dedo detectado.");
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Timeout;
    return -1;
  }

  p = contexto.sensor->image2Tz();

  if (p != FINGERPRINT_OK) {
    Serial.print("Erro ao converter imagem. Codigo: ");
    Serial.println(p);
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
    return -1;
  }

  p = contexto.sensor->fingerSearch();

  if (p == FINGERPRINT_OK) {
    Serial.print("Digital encontrada. ID: ");
    Serial.print(contexto.sensor->fingerID);
    Serial.print(" | Confianca: ");
    Serial.println(contexto.sensor->confidence);
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Sucesso;
    return contexto.sensor->fingerID;
  }

  if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("Digital nao encontrada.");
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::NaoEncontrada;
    return -1;
  }

  Serial.print("Erro na busca. Codigo: ");
  Serial.println(p);
  contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
  return -1;
}

uint16_t lerIdPeloSerial(void (*duranteEspera)()) {
  Serial.println();
  Serial.println("Digite o ID da digital para cadastrar, de 1 a 127:");
  Serial.println("Use 1 para armario 1 ou 2 para armario 2 neste teste.");

  while (!Serial.available()) {
    esperarSemBloquear(20, duranteEspera);
  }

  int id = Serial.parseInt();

  while (Serial.available()) {
    Serial.read();
  }

  if (id < 1 || id > 127) {
    Serial.println("ID invalido. Use de 1 a 127.");
    return 0;
  }

  return static_cast<uint16_t>(id);
}

int cadastrarDigital(
  Contexto& contexto,
  uint16_t id,
  unsigned long tempoLimiteMs,
  void (*duranteEspera)(),
  void (*aoAtualizarEtapa)(const char* etapa, const char* mensagem)
) {
  if (!contexto.disponivel) {
    Serial.println("AS608 nao disponivel.");
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::SensorIndisponivel;
    return -1;
  }

  int p = -1;
  unsigned long inicioPrimeiraLeituraMs = millis();

  Serial.print("Cadastrando digital no ID #");
  Serial.println(id);

  Serial.println("Coloque o dedo no sensor...");
  if (aoAtualizarEtapa != nullptr) {
    aoAtualizarEtapa("aguardando_primeira_leitura", "Coloque o dedo no sensor.");
  }

  while (p != FINGERPRINT_OK) {
    if (millis() - inicioPrimeiraLeituraMs >= tempoLimiteMs) {
      Serial.println("Timeout na primeira leitura do cadastro biometrico.");
      contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Timeout;
      return -1;
    }

    p = contexto.sensor->getImage();

    if (p == FINGERPRINT_OK) {
      Serial.println("Imagem capturada.");
      if (aoAtualizarEtapa != nullptr) {
        aoAtualizarEtapa("primeira_leitura_ok", "Digital capturada. Remova o dedo.");
      }
    } else if (p == FINGERPRINT_NOFINGER) {
      Serial.print(".");
      esperarSemBloquear(300, duranteEspera);
    } else {
      Serial.print("Erro ao capturar imagem. Codigo: ");
      Serial.println(p);
      contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
      return -1;
    }
  }

  p = contexto.sensor->image2Tz(1);

  if (p != FINGERPRINT_OK) {
    Serial.print("Erro ao converter primeira imagem. Codigo: ");
    Serial.println(p);
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
    return -1;
  }

  Serial.println();
  Serial.println("Remova o dedo.");
  esperarSemBloquear(2000, duranteEspera);

  while (contexto.sensor->getImage() != FINGERPRINT_NOFINGER) {
    esperarSemBloquear(100, duranteEspera);
  }

  Serial.println("Coloque o mesmo dedo novamente...");
  if (aoAtualizarEtapa != nullptr) {
    aoAtualizarEtapa("aguardando_segunda_leitura", "Coloque o mesmo dedo novamente.");
  }

  p = -1;
  unsigned long inicioSegundaLeituraMs = millis();

  while (p != FINGERPRINT_OK) {
    if (millis() - inicioSegundaLeituraMs >= tempoLimiteMs) {
      Serial.println("Timeout na segunda leitura do cadastro biometrico.");
      contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Timeout;
      return -1;
    }

    p = contexto.sensor->getImage();

    if (p == FINGERPRINT_OK) {
      Serial.println("Segunda imagem capturada.");
    } else if (p == FINGERPRINT_NOFINGER) {
      Serial.print(".");
      esperarSemBloquear(300, duranteEspera);
    } else {
      Serial.print("Erro ao capturar segunda imagem. Codigo: ");
      Serial.println(p);
      contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
      return -1;
    }
  }

  p = contexto.sensor->image2Tz(2);

  if (p != FINGERPRINT_OK) {
    Serial.print("Erro ao converter segunda imagem. Codigo: ");
    Serial.println(p);
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
    return -1;
  }

  Serial.println();
  Serial.println("Criando modelo da digital...");
  if (aoAtualizarEtapa != nullptr) {
    aoAtualizarEtapa("cadastro_processando", "Processando cadastro biometrico.");
  }

  p = contexto.sensor->createModel();

  if (p == FINGERPRINT_OK) {
    Serial.println("Modelo criado com sucesso.");
  } else if (p == FINGERPRINT_ENROLLMISMATCH) {
    Serial.println("As digitais nao bateram. Tente novamente com o mesmo dedo.");
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
    return -1;
  } else {
    Serial.print("Erro ao criar modelo. Codigo: ");
    Serial.println(p);
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
    return -1;
  }

  Serial.print("Gravando modelo no ID #");
  Serial.println(id);

  p = contexto.sensor->storeModel(id);

  if (p == FINGERPRINT_OK) {
    Serial.println("Digital cadastrada com sucesso.");
    contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Sucesso;
    return id;
  }

  Serial.print("Erro ao salvar digital. Codigo: ");
  Serial.println(p);
  contexto.ultimoResultadoBusca = ResultadoBuscaDigital::Erro;
  return -1;
}

int encontrarSensorIdLivre(Contexto& contexto) {
  if (!contexto.disponivel) {
    return -1;
  }

  for (int id = 1; id <= 127; ++id) {
    uint8_t resultado = contexto.sensor->loadModel(id);
    if (resultado != FINGERPRINT_OK) {
      return id;
    }
  }

  return -1;
}

ResultadoBuscaDigital obterUltimoResultadoBusca(const Contexto& contexto) {
  return contexto.ultimoResultadoBusca;
}

}

#pragma once

#include <Arduino.h>

namespace Constants {

constexpr uint8_t SOLENOIDE_LIGADA = HIGH;
constexpr uint8_t SOLENOIDE_DESLIGADA = LOW;

constexpr unsigned long TEMPO_ACIONAMENTO_MS = 800;
constexpr unsigned long JANELA_ESTABILIZACAO_RPC_ABERTURA_MS = 500;
constexpr unsigned long TEMPO_LEITURA_DIGITAL_MS = 15000;
constexpr unsigned long TIMEOUT_BOTAO_BIOMETRIA_MS = 15000;
constexpr unsigned long TIMEOUT_BIOMETRIA_COMANDO_MS = 15000;
constexpr unsigned long COOLDOWN_BOTAO_LOCAL_MS = 5000;
constexpr unsigned long BLOQUEIO_APOS_FALHAS_BIOMETRIA_MS = 30000;
constexpr unsigned long INTERVALO_PISCAR_BIOMETRIA_MS = 250;
constexpr unsigned long TEMPO_DEBOUNCE_MS = 50;
constexpr unsigned long INTERVALO_POLLING_SUPABASE_MS = 3000;
constexpr unsigned long INTERVALO_HEARTBEAT_MS = 60000;
constexpr unsigned long INTERVALO_SINCRONIZAR_SESSOES_ATIVAS_MS = 60000;
constexpr unsigned long INTERVALO_ENTRE_TENTATIVAS_ABERTURA_MS = 300;
constexpr unsigned long INTERVALO_REENVIO_CONFIRMACAO_ABERTURA_MS = 2000;
constexpr unsigned long INTERVALO_REENVIO_FINALIZACAO_RETIRADA_LOCAL_MS = 2000;
constexpr unsigned long INTERVALO_RECONEXAO_WIFI_MS = 10000;
constexpr unsigned long TIMEOUT_CONEXAO_WIFI_MS = 20000;
constexpr unsigned long TEMPO_FALHA_REDE_PROLONGADA_MS = 60000;
constexpr unsigned long INTERVALO_ATUALIZACAO_RTC_MS = 21600000;
constexpr unsigned long TIMEOUT_SINCRONIZACAO_HORARIO_MS = 10000;
constexpr uint8_t MAX_TENTATIVAS_ABERTURA = 3;
constexpr uint8_t MAX_FALHAS_BIOMETRIA_LOCAL = 3;
constexpr uint8_t MAX_TENTATIVAS_ABERTURA_LOCAL = 3;
constexpr uint8_t MAX_TENTATIVAS_FINALIZACAO_RETIRADA_LOCAL = 3;
constexpr uint8_t MAX_FALHAS_WIFI_ANTES_DE_REINICIAR_CONEXAO = 3;
constexpr size_t MAX_EVENTOS_OFFLINE = 20;
constexpr bool USAR_NTP_PARA_RTC = true;
constexpr bool DEBUG_JSON_COMPLETO = false;
constexpr bool DEBUG_DIAGNOSTICO_COMPLETO = DEBUG_JSON_COMPLETO;

constexpr char SUPABASE_RPC_ENDPOINT_PREFIX[] = "/rest/v1/rpc/";
constexpr char RPC_HEARTBEAT[] = "esp32_heartbeat";
constexpr char RPC_ASSUMIR_COMANDO[] = "esp32_assumir_proximo_comando";
constexpr char RPC_CONCLUIR_GENERICO[] = "esp32_concluir_comando_generico";
constexpr char RPC_CONCLUIR_CADASTRO_BIOMETRIA[] = "esp32_concluir_cadastro_biometria";
constexpr char RPC_ATUALIZAR_BIOMETRIA[] = "esp32_atualizar_biometria";
constexpr char RPC_CONCLUIR_VERIFICACAO_BIOMETRIA[] = "esp32_concluir_verificacao_biometria";
constexpr char RPC_CONCLUIR_ABERTURA[] = "esp32_concluir_abertura";
constexpr char RPC_FALHAR_COMANDO[] = "esp32_falhar_comando";
constexpr char RPC_ATUALIZAR_ESTADO_FISICO[] = "esp32_atualizar_estado_fisico";
constexpr char RPC_REGISTRAR_EVENTO_OFFLINE[] = "esp32_registrar_evento_offline";
constexpr char RPC_FINALIZAR_RETIRADA_LOCAL[] = "esp32_finalizar_retirada_local";
constexpr char RPC_CANCELAR_BIOMETRIA_TIMEOUT[] = "esp32_cancelar_biometria_timeout";
constexpr char RPC_SINCRONIZAR_SESSOES_ATIVAS[] = "esp32_sincronizar_sessoes_ativas";

constexpr uint8_t LED_ROXO_R = 128;
constexpr uint8_t LED_ROXO_G = 0;
constexpr uint8_t LED_ROXO_B = 255;

constexpr unsigned long TEMPO_ACIONAMENTO = TEMPO_ACIONAMENTO_MS;
constexpr unsigned long TEMPO_LEITURA_DIGITAL = TEMPO_LEITURA_DIGITAL_MS;
constexpr unsigned long TEMPO_DEBOUNCE = TEMPO_DEBOUNCE_MS;
constexpr unsigned long INTERVALO_POLLING_SUPABASE = INTERVALO_POLLING_SUPABASE_MS;

}

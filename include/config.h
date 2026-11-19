#pragma once
#include <stdint.h>

namespace cfg {
constexpr const char* VERSION="0.5.2";
// Modulo ativo confirmado pelo usuario: VCC=3V3, GND=GND, I/O=GPIO3.
// LOW apita e HIGH silencia. Som habilitado somente no firmware CASA.
#if defined(NODE_ROLE) && NODE_ROLE == 1
constexpr bool SPEAKER_ENABLED=true;
#else
constexpr bool SPEAKER_ENABLED=false;
#endif
constexpr bool SPEAKER_ACTIVE_LOW=true;
// PRIMEIRA VERSAO DE BANCADA: nao energiza o rele por padrao.
constexpr bool OUTPUT_ENABLED = false;
#ifdef RELAY_BENCH_TEST
// SOMENTE bancada: todos os bornes de parafuso do rele devem estar vazios.
constexpr bool RELAY_BENCH_ENABLED=true;
#else
constexpr bool RELAY_BENCH_ENABLED=false;
#endif
constexpr bool RELAY_PIN_ENABLED=OUTPUT_ENABLED||RELAY_BENCH_ENABLED;
constexpr bool COMMISSIONING_VALIDATED = false;
static_assert(!OUTPUT_ENABLED || COMMISSIONING_VALIDATED,
              "Valide quadro, sensores, radio e tempos antes de habilitar a saida");
constexpr int SCK=4, MISO=5, MOSI=6, NSS=7, RESET=10;
constexpr int SWITCH=1, BUTTON=0, SPEAKER=3, LED_PUMP=20, LED_FAULT=21;
constexpr int FLOAT=0, FLOW=1, RELAY=0;
// Entradas opcionais: SOMENTE contatos secos/isolados em baixa tensao.
constexpr int CONTACTOR_FEEDBACK=-1, LOCAL_OK=-1;
// Modulo fotografado: JD-VCC=5 V, VCC=3,3 V, jumper removido, IN1 direto.
constexpr bool RELAY_ACTIVE_HIGH=false;
constexpr bool FLOAT_DEMAND_LOW=true; // confirmar por continuidade e montagem
constexpr long FREQUENCY_HZ=433000000;
constexpr int SF=7, TX_DBM=10;
constexpr long BANDWIDTH_HZ=125000;
constexpr uint8_t SYNC_WORD=0x37;
constexpr uint32_t HEARTBEAT_MS=60000, LEASE_MS=75000;
constexpr uint32_t REPLY_WINDOW_MS=4000, STATUS_MS=5000;
constexpr uint32_t DEBOUNCE_MS=50, FLOAT_STABLE_MS=2000;
constexpr uint32_t FLOW_WINDOW_MS=1000;
constexpr uint32_t MIN_FLOW_PULSES=2;
// Valores demonstrativos para bancada; NAO sao limites validados da bomba.
constexpr uint32_t START_FLOW_MS=30000, LOST_FLOW_MS=5000;
constexpr uint32_t MANUAL_MAX_MS=10UL*60UL*1000UL; // 10 min nesta bancada
constexpr uint32_t AUTO_MAX_MS=14400000; // 4 h, limite solicitado pelo usuario; validacao hidraulica pendente
constexpr uint32_t EXTRA_FILL_MS=0; // habilitar so depois de medir a reserva
constexpr uint32_t MIN_OFF_MS=60000, FEEDBACK_MS=1500;
// Substituir os 32 bytes pelo MESMO segredo aleatorio nos tres firmwares.
// A chave vazia so e permitida na bancada com a saida fisica desabilitada.
constexpr uint8_t KEY[32]={0};
constexpr bool keyReady() {
  for (auto b: KEY) if (b) return true;
  return false;
}
static_assert(!OUTPUT_ENABLED || keyReady(), "Configure uma chave privada antes de ativar o rele");
}

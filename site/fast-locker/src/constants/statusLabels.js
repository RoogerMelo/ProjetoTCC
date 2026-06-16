export const TERMINAL_SESSION_STATUSES = [
  'finalizada',
  'cancelada',
  'falha',
];

export const NON_TERMINAL_SESSION_STATUSES = [
  'solicitada',
  'aguardando_cadastro_biometria',
  'aguardando_verificacao_biometria',
  'aguardando_abertura',
  'aguardando_deposito',
  'ativa',
  'encerramento_solicitado',
  'aguardando_retirada',
  'aguardando_fechamento',
  'aguardando_nova_tentativa',
  'aguardando_suporte',
];

export const ARMARIO_STATUS_LABELS = {
  disponivel: 'Disponivel',
  em_uso: 'Em uso',
  tolerancia: 'Tolerancia',
  erro_temporario: 'Erro temporario',
  bloqueado: 'Bloqueado',
  manutencao_requerida: 'Manutencao requerida',
  erro: 'Erro',
};

export const ESTADO_FISICO_LABELS = {
  aberto: 'Aberto',
  fechado: 'Fechado',
  desconhecido: 'Desconhecido',
  erro: 'Erro',
};

export const SESSION_STATUS_LABELS = {
  solicitada: 'Solicitada',
  aguardando_cadastro_biometria: 'Aguardando cadastro biometrico',
  aguardando_verificacao_biometria: 'Aguardando verificacao biometrica',
  aguardando_abertura: 'Aguardando abertura',
  aguardando_deposito: 'Aguardando deposito',
  ativa: 'Ativa',
  encerramento_solicitado: 'Encerramento solicitado',
  aguardando_retirada: 'Aguardando retirada',
  aguardando_fechamento: 'Aguardando fechamento',
  aguardando_nova_tentativa: 'Aguardando nova tentativa',
  aguardando_suporte: 'Aguardando suporte',
  finalizada: 'Finalizada',
  cancelada: 'Cancelada',
  falha: 'Falha',
  falha_abertura: 'Falha na abertura',
  falha_fechamento: 'Falha no fechamento',
};

export const COMMAND_STATUS_LABELS = {
  pendente: 'Pendente',
  em_execucao: 'Em execucao',
  concluido: 'Concluido',
  falhou: 'Falhou',
  expirado: 'Expirado',
  cancelado: 'Cancelado',
};

export const ALL_STATUS_LABELS = {
  ...ARMARIO_STATUS_LABELS,
  ...ESTADO_FISICO_LABELS,
  ...SESSION_STATUS_LABELS,
  ...COMMAND_STATUS_LABELS,
};

export const ARMARIO_STATUS_OPTIONS = Object.keys(ARMARIO_STATUS_LABELS);
export const ESTADO_FISICO_OPTIONS = Object.keys(ESTADO_FISICO_LABELS);

const STATUS_TONES = {
  disponivel: 'success',
  ativa: 'success',
  finalizada: 'success',
  concluido: 'success',
  fechado: 'success',

  em_uso: 'danger',
  erro: 'danger',
  falha: 'danger',
  cancelada: 'danger',
  falhou: 'danger',
  falha_abertura: 'danger',
  falha_fechamento: 'danger',

  solicitada: 'info',
  aguardando_abertura: 'info',
  aguardando_deposito: 'info',
  aguardando_retirada: 'info',
  aguardando_fechamento: 'info',
  aberto: 'info',
  em_execucao: 'info',

  aguardando_cadastro_biometria: 'biometric',
  aguardando_verificacao_biometria: 'biometric',
  encerramento_solicitado: 'biometric',

  aguardando_nova_tentativa: 'warning',
  erro_temporario: 'warning',
  manutencao_requerida: 'warning',
  expirado: 'warning',

  aguardando_suporte: 'neutral',
  bloqueado: 'neutral',
  desconhecido: 'neutral',
  pendente: 'neutral',
  cancelado: 'neutral',
};

export function getStatusLabel(status) {
  if (!status) {
    return '-';
  }

  return ALL_STATUS_LABELS[status] || status;
}

export function getStatusTone(status) {
  if (!status) {
    return 'neutral';
  }

  return STATUS_TONES[status] || 'neutral';
}

export function isTerminalSessionStatus(status) {
  return TERMINAL_SESSION_STATUSES.includes(status);
}

export function isNonTerminalSessionStatus(status) {
  return NON_TERMINAL_SESSION_STATUSES.includes(status);
}

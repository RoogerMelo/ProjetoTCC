CREATE TYPE status_armario AS ENUM (
    'disponivel',
    'em_uso',
    'tolerancia',
    'erro_temporario',
    'bloqueado',
    'manutencao_requerida',
    'erro'
);

CREATE TYPE status_sessao AS ENUM (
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
    'falha_abertura',
    'falha_fechamento',
    'aguardando_suporte',
    'finalizada',
    'cancelada',
    'falha'
);

CREATE TYPE status_comando AS ENUM (
    'pendente',
    'em_execucao',
    'concluido',
    'falhou',
    'cancelado',
    'expirado'
);

CREATE TYPE status_biometria AS ENUM (
    'ativa',
    'inativa',
    'excluida',
    'falha_cadastro'
);

CREATE TYPE status_dispositivo AS ENUM (
    'online',
    'offline',
    'manutencao',
    'bloqueado',
    'desconhecido'
);

CREATE TYPE status_fisico AS ENUM (
    'fechado',
    'aberto',
    'desconhecido',
    'erro'
);

CREATE TYPE tipo_dispositivo AS ENUM (
    'controlador_locker',
    'controlador_leds',
    'outro'
);

CREATE TYPE tipo_comando AS ENUM (
    'cadastrar_biometria',
    'verificar_biometria_inicio',
    'verificar_biometria_retirada',
    'abrir_para_deposito',
    'abrir_para_retirada',
    'validar_fechamento',
    'sincronizar_estado',
    'diagnostico',
    'reiniciar_dispositivo'
);

CREATE TYPE origem_evento AS ENUM (
    'site',
    'esp32',
    'supabase',
    'admin',
    'sistema'
);

CREATE TYPE tipo_evento AS ENUM (
    'sessao_solicitada',
    'sessao_ativa',
    'sessao_finalizada',
    'sessao_cancelada',
    'sessao_falha',

    'cadastro_biometria_solicitado',
    'cadastro_biometria_sucesso',
    'cadastro_biometria_falha',

    'biometria_validada',
    'biometria_invalidada',

    'abertura_solicitada',
    'abertura_concluida',
    'falha_abertura',

    'fechamento_detectado',
    'falha_fechamento',

    'comando_recebido',
    'comando_executado',
    'comando_falhou',
    'comando_expirado',

    'dispositivo_online',
    'dispositivo_offline',

    'falha_comunicacao',

    'rtc_sincronizado',
    'falha_sincronizacao_rtc',

    'evento_offline_registrado',
    'evento_offline_sincronizado',

    'retorno_fisico_incoerente',

    'manutencao_requerida',

    'diagnostico'
);
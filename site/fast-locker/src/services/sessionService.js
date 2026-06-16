import { supabase } from './supabaseClient';
import { TERMINAL_SESSION_STATUSES } from '../constants/statusLabels';

export async function criarSolicitacaoUso(usuarioId, armarioId) {
  const { data, error } = await supabase.rpc('criar_solicitacao_uso', {
    p_usuario_id: usuarioId,
    p_armario_id: armarioId,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function reconciliarFluxo() {
  const { data, error } = await supabase.rpc('reconciliar_fluxo');

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function buscarSessaoPorId(sessaoId) {
  const { data, error } = await supabase
    .from('sessoes')
    .select(`
      id,
      usuario_id,
      armario_id,
      biometria_id,
      status,
      inicio_sessao,
      fim_sessao,
      ciclos_tentar_novamente,
      criado_em,
      atualizado_em,
      armarios (
        id,
        identificador,
        localizacao_id,
        dispositivo_id,
        locker_local_id,
        status,
        estado_fisico,
        ultimo_estado_fisico_em,
        ultima_falha_em,
        atualizado_em,
        dispositivos (
          id,
          identificador,
          mac_id,
          status,
          ultimo_contato_em,
          rssi,
          versao_firmware
        ),
        localizacoes (
          id,
          nome,
          endereco,
          cidade,
          estado
        )
      )
    `)
    .eq('id', sessaoId)
    .single();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function buscarSessaoAtivaDoUsuario(usuarioId) {
  const { data, error } = await supabase
    .from('sessoes')
    .select(`
      id,
      status,
      criado_em,
      atualizado_em,
      armarios (
        id,
        identificador,
        dispositivo_id,
        locker_local_id,
        status,
        estado_fisico,
        dispositivos (
          id,
          identificador,
          status
        ),
        localizacoes (
          nome,
          cidade,
          estado
        )
      )
    `)
    .eq('usuario_id', usuarioId)
    .order('criado_em', { ascending: false })
    .limit(10);

  if (error) {
    throw new Error(error.message);
  }

  return data.find(
    (sessao) => !TERMINAL_SESSION_STATUSES.includes(sessao.status),
  ) || null;
}

export async function listarHistoricoUsuario(usuarioId) {
  const { data, error } = await supabase
    .from('sessoes')
    .select(`
      id,
      status,
      inicio_sessao,
      fim_sessao,
      criado_em,
      armarios (
        identificador,
        localizacoes (
          nome,
          cidade,
          estado
        )
      )
    `)
    .eq('usuario_id', usuarioId)
    .order('criado_em', { ascending: false });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function listarComandosRecentesDaSessao(sessaoId, limit = 5) {
  const { data, error } = await supabase
    .from('comandos')
    .select(`
      id,
      sessao_id,
      armario_id,
      dispositivo_id,
      tipo,
      status,
      payload,
      diagnostico,
      mensagem_erro,
      criado_em,
      atualizado_em,
      executado_em
    `)
    .eq('sessao_id', sessaoId)
    .order('criado_em', { ascending: false })
    .limit(limit);

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function buscarUltimoComandoBiometrico(sessaoId) {
  const { data, error } = await supabase
    .from('comandos')
    .select(`
      id,
      sessao_id,
      tipo,
      status,
      payload,
      diagnostico,
      mensagem_erro,
      criado_em,
      atualizado_em,
      executado_em
    `)
    .eq('sessao_id', sessaoId)
    .eq('tipo', 'cadastrar_biometria')
    .order('criado_em', { ascending: false })
    .limit(1)
    .maybeSingle();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function buscarUltimoComandoFalhoDaSessao(sessaoId) {
  const { data, error } = await supabase
    .from('comandos')
    .select(`
      id,
      sessao_id,
      armario_id,
      dispositivo_id,
      tipo,
      status,
      payload,
      diagnostico,
      mensagem_erro,
      criado_em,
      atualizado_em,
      executado_em
    `)
    .eq('sessao_id', sessaoId)
    .eq('status', 'falhou')
    .order('criado_em', { ascending: false })
    .limit(1)
    .maybeSingle();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function confirmarDeposito(usuarioId, sessaoId) {
  const { data, error } = await supabase.rpc('confirmar_deposito', {
    p_usuario_id: usuarioId,
    p_sessao_id: sessaoId,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function solicitarEncerramento(usuarioId, sessaoId) {
  const { data, error } = await supabase.rpc('solicitar_encerramento', {
    p_usuario_id: usuarioId,
    p_sessao_id: sessaoId,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function confirmarFinalizacao(usuarioId, sessaoId) {
  const { data, error } = await supabase.rpc('confirmar_finalizacao', {
    p_usuario_id: usuarioId,
    p_sessao_id: sessaoId,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function tentarNovamenteAbertura(usuarioId, sessaoId) {
  const { data, error } = await supabase.rpc('tentar_novamente_abertura', {
    p_usuario_id: usuarioId,
    p_sessao_id: sessaoId,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function tentarNovamenteBiometria(usuarioId, sessaoId) {
  const { data, error } = await supabase.rpc('tentar_novamente_biometria', {
    p_usuario_id: usuarioId,
    p_sessao_id: sessaoId,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

import { supabase } from './supabaseClient';

export async function listarAdminLocalizacoes() {
  const { data, error } = await supabase
    .from('localizacoes')
    .select('id, nome, cidade, estado, ativo')
    .order('nome', { ascending: true });

  if (error) throw new Error(error.message);

  return data;
}

export async function cadastrarDispositivo({
  localizacaoId,
  identificador,
  macId,
  versaoFirmware,
}) {
  const { data, error } = await supabase
    .from('dispositivos')
    .insert({
      localizacao_id: localizacaoId,
      identificador,
      mac_id: macId || null,
      versao_firmware: versaoFirmware || null,
    })
    .select()
    .single();

  if (error) throw new Error(error.message);

  return data;
}

export async function listarAdminArmarios() {
  const { data, error } = await supabase
    .from('armarios')
    .select(`
      id,
      localizacao_id,
      dispositivo_id,
      locker_local_id,
      identificador,
      status,
      estado_fisico,
      ultima_falha_em,
      atualizado_em,
      localizacoes (
        id,
        nome,
        cidade,
        estado
      ),
      dispositivos (
        id,
        identificador,
        mac_id,
        status
      )
    `)
    .order('identificador', { ascending: true });

  if (error) throw new Error(error.message);

  return data;
}

export async function cadastrarArmario({
  localizacaoId,
  identificador,
  dispositivoId,
  lockerLocalId,
  status,
  estadoFisico,
}) {
  const { data, error } = await supabase
    .from('armarios')
    .insert({
      localizacao_id: localizacaoId,
      identificador,
      dispositivo_id: dispositivoId || null,
      locker_local_id: lockerLocalId ? Number(lockerLocalId) : null,
      status,
      estado_fisico: estadoFisico,
    })
    .select()
    .single();

  if (error) throw new Error(error.message);

  return data;
}

export async function atualizarArmario(
  armarioId,
  {
    localizacaoId,
    identificador,
    dispositivoId,
    lockerLocalId,
    status,
    estadoFisico,
  },
) {
  const { data, error } = await supabase
    .from('armarios')
    .update({
      localizacao_id: localizacaoId,
      identificador,
      dispositivo_id: dispositivoId || null,
      locker_local_id: lockerLocalId ? Number(lockerLocalId) : null,
      status,
      estado_fisico: estadoFisico,
    })
    .eq('id', armarioId)
    .select()
    .single();

  if (error) throw new Error(error.message);

  return data;
}

export async function listarAdminDispositivos() {
  const { data, error } = await supabase
    .from('dispositivos')
    .select(`
      id,
      localizacao_id,
      identificador,
      tipo,
      status,
      ultimo_contato_em,
      rssi,
      versao_firmware,
      mac_id,
      localizacoes (
        nome,
        cidade,
        estado
      )
    `)
    .order('criado_em', { ascending: false });

  if (error) throw new Error(error.message);

  return data;
}

export async function listarAdminSessoes() {
  const { data, error } = await supabase
    .from('sessoes')
    .select(`
      id,
      armario_id,
      status,
      inicio_sessao,
      fim_sessao,
      ciclos_tentar_novamente,
      criado_em,
      usuarios (
        nome,
        email
      ),
      armarios (
        identificador
      )
    `)
    .order('criado_em', { ascending: false })
    .limit(100);

  if (error) throw new Error(error.message);

  return data;
}

export async function adminCancelarSessao(sessaoId, motivo) {
  const { data, error } = await supabase.rpc('admin_cancelar_sessao', {
    p_sessao_id: sessaoId,
    p_motivo: motivo,
  });

  if (error) throw new Error(error.message);

  return data;
}

export async function listarAdminComandos() {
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
      tentativas,
      max_tentativas,
      mensagem_erro,
      criado_em,
      atualizado_em,
      executado_em,
      expira_em,
      armarios (
        identificador
      ),
      dispositivos (
        identificador
      )
    `)
    .order('criado_em', { ascending: false })
    .limit(100);

  if (error) throw new Error(error.message);

  return data;
}

export async function listarAdminEventos() {
  const { data, error } = await supabase
    .from('eventos')
    .select(`
      id,
      sessao_id,
      armario_id,
      dispositivo_id,
      tipo,
      descricao,
      origem,
      criado_em,
      criado_local_em,
      sincronizado_em,
      armarios (
        identificador
      ),
      dispositivos (
        identificador
      )
    `)
    .order('criado_em', { ascending: false })
    .limit(100);

  if (error) throw new Error(error.message);

  return data;
}

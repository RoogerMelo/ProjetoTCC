import { supabase } from './supabaseClient';

export async function listarLocalizacoes() {
  const { data, error } = await supabase
    .from('localizacoes')
    .select('id, nome, descricao, endereco, cidade, estado, cep, ativo')
    .eq('ativo', true)
    .order('nome', { ascending: true });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function buscarLocalizacaoPorId(localizacaoId) {
  const { data, error } = await supabase
    .from('localizacoes')
    .select('id, nome, descricao, endereco, cidade, estado, cep, ativo')
    .eq('id', localizacaoId)
    .single();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function listarArmariosPorLocalizacao(localizacaoId) {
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
      ultimo_estado_fisico_em,
      ultima_falha_em,
      atualizado_em,
      dispositivos (
        id,
        identificador,
        status,
        mac_id,
        ultimo_contato_em,
        rssi,
        versao_firmware
      )
    `)
    .eq('localizacao_id', localizacaoId)
    .order('identificador', { ascending: true });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

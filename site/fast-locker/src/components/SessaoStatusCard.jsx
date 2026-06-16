import StatusBadge from './StatusBadge';
import SessaoChecklist from './SessaoChecklist';

const ETAPAS_BIOMETRIA_LABELS = {
  aguardando_primeira_leitura: 'Coloque o dedo no sensor.',
  primeira_leitura_ok: 'Remova o dedo.',
  aguardando_segunda_leitura: 'Coloque o mesmo dedo novamente.',
  cadastro_processando: 'Processando cadastro biometrico.',
};

function obterMensagemBiometrica(comandoBiometrico) {
  const mensagemUsuario = comandoBiometrico?.diagnostico?.mensagem_usuario;

  if (mensagemUsuario) {
    return mensagemUsuario;
  }

  const etapaBiometria = comandoBiometrico?.diagnostico?.etapa_biometria;

  if (etapaBiometria) {
    return ETAPAS_BIOMETRIA_LABELS[etapaBiometria] || etapaBiometria;
  }

  return 'Aguardando o sensor biometrico iniciar o cadastro.';
}

function obterMensagemStatus(sessao) {
  switch (sessao.status) {
    case 'aguardando_cadastro_biometria':
      return 'Cadastro biometrico em andamento.';
    case 'aguardando_verificacao_biometria':
      return 'Aproxime o dedo do sensor para validar sua biometria.';
    case 'aguardando_abertura':
      return 'Aguardando abertura do armario.';
    case 'aguardando_deposito':
      return 'Guarde o objeto e feche a porta.';
    case 'ativa':
      return 'Seu objeto esta guardado.';
    case 'encerramento_solicitado':
      return 'Aguardando validacao biometrica para retirada.';
    case 'aguardando_retirada':
      return 'Aguardando abertura para retirada.';
    case 'aguardando_fechamento':
      return 'Retire o objeto e feche a porta.';
    case 'aguardando_nova_tentativa':
      return 'Nao foi possivel concluir a etapa. Tente novamente.';
    case 'aguardando_suporte':
      return 'Armario enviado para suporte. Procure o administrador.';
    case 'finalizada':
      return 'Sessao finalizada.';
    case 'cancelada':
      return 'Sessao cancelada.';
    case 'falha':
      return 'Falha na sessao. Procure suporte.';
    case 'solicitada':
      return 'Sessao solicitada.';
    default:
      return 'Acompanhe as instrucoes para concluir sua sessao.';
  }
}

function SessaoStatusCard({
  sessao,
  armario,
  comandoBiometrico,
  comandosRecentes,
  ultimoComandoFalho,
  processando,
  onAction,
}) {
  const mensagemStatus = obterMensagemStatus(sessao);
  const mensagemBiometrica =
    sessao.status === 'aguardando_cadastro_biometria'
      ? obterMensagemBiometrica(comandoBiometrico)
      : null;

  const tipoUltimoComandoFalho = ultimoComandoFalho?.tipo;
  const retryBiometria =
    tipoUltimoComandoFalho === 'verificar_biometria_inicio' ||
    tipoUltimoComandoFalho === 'verificar_biometria_retirada';
  const retryAbertura =
    tipoUltimoComandoFalho === 'abrir_para_deposito' ||
    tipoUltimoComandoFalho === 'abrir_para_retirada';
  const localizacaoNome = armario?.localizacoes?.nome || 'Localizacao indisponivel';
  const identificadorArmario = armario?.identificador || 'Armario nao identificado';

  return (
    <article className="card session-card">
      <div className="page-header">
        <span className="page-eyebrow">Fluxo guiado</span>
        <h2>Acompanhe sua sessao em tempo real</h2>
        <p className="page-subtitle">
          Veja apenas a instrucao atual e conclua cada etapa sem precisar lidar
          com detalhes tecnicos.
        </p>
      </div>

      <div className="session-card__overview">
        <div className="summary-card">
          <span className="page-eyebrow">Armario</span>
          <strong>{identificadorArmario}</strong>
          <span>{localizacaoNome}</span>
        </div>

        <div className="summary-card">
          <span className="page-eyebrow">Status atual</span>
          <StatusBadge status={sessao.status} />
          <span>{mensagemStatus}</span>
        </div>
      </div>

      <div className="session-stage">
        <span className="page-eyebrow">Instrucao atual</span>
        <strong>{mensagemStatus}</strong>
        {mensagemBiometrica && <span>{mensagemBiometrica}</span>}
      </div>

      <SessaoChecklist sessao={sessao} comandosRecentes={comandosRecentes} />

      <div className="page-actions">
        {sessao.status === 'aguardando_deposito' && (
          <button
            type="button"
            disabled={processando}
            onClick={() => onAction('confirmar_deposito')}
          >
            {processando ? 'Confirmando...' : 'Confirmar deposito'}
          </button>
        )}

        {sessao.status === 'ativa' && (
          <button
            type="button"
            disabled={processando}
            onClick={() => onAction('solicitar_encerramento')}
          >
            {processando ? 'Solicitando...' : 'Retirar objeto'}
          </button>
        )}

        {sessao.status === 'aguardando_fechamento' && (
          <button
            type="button"
            disabled={processando}
            onClick={() => onAction('confirmar_finalizacao')}
          >
            {processando ? 'Finalizando...' : 'Confirmar finalizacao'}
          </button>
        )}

        {sessao.status === 'aguardando_nova_tentativa' && retryBiometria && (
          <button
            type="button"
            disabled={processando}
            onClick={() => onAction('tentar_novamente_biometria')}
          >
            {processando ? 'Tentando...' : 'Tentar biometria novamente'}
          </button>
        )}

        {((sessao.status === 'aguardando_nova_tentativa' && retryAbertura) ||
          sessao.status === 'falha_abertura') && (
          <button
            type="button"
            disabled={processando}
            onClick={() => onAction('tentar_novamente_abertura')}
          >
            {processando ? 'Tentando...' : 'Tentar abrir novamente'}
          </button>
        )}

        {['finalizada', 'cancelada', 'falha'].includes(sessao.status) && (
          <button
            type="button"
            disabled={processando}
            className="button-secondary"
            onClick={() => onAction('voltar_home')}
          >
            Voltar para Home
          </button>
        )}
      </div>
    </article>
  );
}

export default SessaoStatusCard;

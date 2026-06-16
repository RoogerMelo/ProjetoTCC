function comandoConcluido(comandosRecentes, tipos) {
  return comandosRecentes.some(
    (comando) =>
      tipos.includes(comando.tipo) && comando.status === 'concluido',
  );
}

function SessaoChecklist({ sessao, comandosRecentes }) {
  const cadastroBiometricoConcluido = comandoConcluido(comandosRecentes, [
    'cadastrar_biometria',
  ]);

  const biometriaValidadaConcluida = comandoConcluido(comandosRecentes, [
    'verificar_biometria_inicio',
    'verificar_biometria_retirada',
  ]);

  const aberturaConcluida = comandoConcluido(comandosRecentes, [
    'abrir_para_deposito',
    'abrir_para_retirada',
  ]);

  const fluxoRetiradaIniciado = [
    'encerramento_solicitado',
    'aguardando_retirada',
    'aguardando_fechamento',
    'finalizada',
  ].includes(sessao.status);

  const etapasDeposito = [
    {
      label: 'Sessao solicitada',
      concluida: true,
      ativa: sessao.status === 'solicitada',
    },
    {
      label: 'Cadastro biometrico',
      concluida:
        cadastroBiometricoConcluido ||
        ![
          'solicitada',
          'aguardando_cadastro_biometria',
          'aguardando_verificacao_biometria',
          'aguardando_abertura',
          'aguardando_deposito',
        ].includes(sessao.status),
      ativa: sessao.status === 'aguardando_cadastro_biometria',
    },
    {
      label: 'Biometria validada',
      concluida:
        biometriaValidadaConcluida ||
        [
          'aguardando_abertura',
          'aguardando_deposito',
          'ativa',
          'encerramento_solicitado',
          'aguardando_retirada',
          'aguardando_fechamento',
          'finalizada',
        ].includes(sessao.status),
      ativa: sessao.status === 'aguardando_verificacao_biometria',
    },
    {
      label: 'Armario aberto',
      concluida:
        aberturaConcluida ||
        [
          'aguardando_deposito',
          'ativa',
          'encerramento_solicitado',
          'aguardando_retirada',
          'aguardando_fechamento',
          'finalizada',
        ].includes(sessao.status),
      ativa: sessao.status === 'aguardando_abertura',
    },
    {
      label: 'Objeto guardado / porta fechada',
      concluida:
        ['ativa', 'encerramento_solicitado', 'aguardando_retirada', 'aguardando_fechamento', 'finalizada'].includes(
          sessao.status,
        ),
      ativa: sessao.status === 'aguardando_deposito',
    },
    {
      label: 'Sessao ativa',
      concluida:
        ['ativa', 'encerramento_solicitado', 'aguardando_retirada', 'aguardando_fechamento', 'finalizada'].includes(
          sessao.status,
        ),
      ativa: sessao.status === 'ativa',
    },
  ];

  const etapasRetirada = [
    {
      label: 'Retirada solicitada',
      concluida: fluxoRetiradaIniciado,
      ativa: sessao.status === 'encerramento_solicitado',
    },
    {
      label: 'Biometria validada',
      concluida:
        comandoConcluido(comandosRecentes, ['verificar_biometria_retirada']) ||
        ['aguardando_retirada', 'aguardando_fechamento', 'finalizada'].includes(
          sessao.status,
        ),
      ativa: sessao.status === 'encerramento_solicitado',
    },
    {
      label: 'Armario aberto',
      concluida:
        comandoConcluido(comandosRecentes, ['abrir_para_retirada']) ||
        ['aguardando_fechamento', 'finalizada'].includes(sessao.status),
      ativa: sessao.status === 'aguardando_retirada',
    },
    {
      label: 'Objeto retirado / porta fechada',
      concluida: ['finalizada'].includes(sessao.status),
      ativa: sessao.status === 'aguardando_fechamento',
    },
    {
      label: 'Sessao finalizada',
      concluida: sessao.status === 'finalizada',
      ativa: false,
    },
  ];

  const etapas = fluxoRetiradaIniciado ? etapasRetirada : etapasDeposito;

  return (
    <section className="session-stage">
      <h3>Andamento</h3>

      <div className="session-checklist">
        {etapas.map((etapa) => (
          <div
            key={etapa.label}
            className={[
              'session-checklist__item',
              etapa.ativa ? 'session-checklist__item--active' : '',
              etapa.concluida ? 'session-checklist__item--done' : '',
            ].join(' ').trim()}
          >
            <span className="session-checklist__dot" aria-hidden="true">
              {etapa.concluida ? '✓' : etapa.ativa ? '•' : ''}
            </span>

            <span className="session-checklist__label">{etapa.label}</span>
          </div>
        ))}
      </div>
    </section>
  );
}

export default SessaoChecklist;

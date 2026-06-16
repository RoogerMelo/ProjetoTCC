import { useEffect, useState } from 'react';

import Layout from '../components/Layout';
import StatusBadge from '../components/StatusBadge';
import { obterUsuarioAtual } from '../services/authService';
import { listarHistoricoUsuario } from '../services/sessionService';

function Historico() {
  const [sessoes, setSessoes] = useState([]);
  const [carregando, setCarregando] = useState(true);
  const [erro, setErro] = useState('');

  useEffect(() => {
    async function carregarHistorico() {
      try {
        const usuario = await obterUsuarioAtual();

        if (!usuario) {
          setErro('Usuario nao autenticado.');
          return;
        }

        const dados = await listarHistoricoUsuario(usuario.id);
        setSessoes(dados);
      } catch (error) {
        console.error(error);
        setErro('Nao foi possivel carregar o historico.');
      } finally {
        setCarregando(false);
      }
    }

    carregarHistorico();
  }, []);

  return (
    <Layout>
      <div className="page-stack">
        <header className="page-header">
          <span className="page-eyebrow">Registros</span>
          <h1>Historico</h1>
          <p className="page-subtitle">
            Acompanhe suas sessoes anteriores e veja onde cada uso foi realizado.
          </p>
        </header>

        {carregando && <p>Carregando historico...</p>}
        {erro && <p className="feedback feedback--error">{erro}</p>}

        {!carregando && !erro && sessoes.length === 0 && (
          <div className="card empty-state">Nenhuma sessao encontrada.</div>
        )}

        {!carregando && !erro && (
          <div className="grid-cards">
            {sessoes.map((sessao) => (
              <article key={sessao.id} className="card history-card">
                <div className="summary-card__meta">
                  <div>
                    <span className="page-eyebrow">Sessao</span>
                    <h2>{sessao.armarios?.identificador || 'Armario'}</h2>
                  </div>
                  <StatusBadge status={sessao.status} />
                </div>

                <div className="history-card__meta">
                  <p>
                    <strong>Localizacao:</strong>{' '}
                    {sessao.armarios?.localizacoes?.nome || '-'}
                  </p>

                  <p>
                    <strong>Criado em:</strong>{' '}
                    {new Date(sessao.criado_em).toLocaleString('pt-BR')}
                  </p>

                  {sessao.fim_sessao && (
                    <p>
                      <strong>Finalizado em:</strong>{' '}
                      {new Date(sessao.fim_sessao).toLocaleString('pt-BR')}
                    </p>
                  )}
                </div>
              </article>
            ))}
          </div>
        )}
      </div>
    </Layout>
  );
}

export default Historico;

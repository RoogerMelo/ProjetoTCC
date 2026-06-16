import { useEffect, useState } from 'react';
import { Link } from 'react-router-dom';

import Layout from '../components/Layout';
import BrandLockup from '../components/BrandLockup';
import StatusBadge from '../components/StatusBadge';
import { obterUsuarioAtual } from '../services/authService';
import {
  buscarSessaoAtivaDoUsuario,
  reconciliarFluxo,
} from '../services/sessionService';

function Home() {
  const [sessaoAtiva, setSessaoAtiva] = useState(null);
  const [carregando, setCarregando] = useState(true);

  useEffect(() => {
    async function carregar() {
      try {
        const usuario = await obterUsuarioAtual();

        if (!usuario) {
          return;
        }

        try {
          await reconciliarFluxo();
        } catch (error) {
          console.error('Erro ao reconciliar fluxo na Home:', error);
        }

        const sessao = await buscarSessaoAtivaDoUsuario(usuario.id);
        setSessaoAtiva(sessao);
      } catch (error) {
        console.error(error);
      } finally {
        setCarregando(false);
      }
    }

    carregar();
  }, []);

  return (
    <Layout>
      <div className="page-stack">
        <section className="hero-panel card">
          <div className="hero-panel__copy">

            <div className="page-header">
              <h1>Guarde e retire</h1>
              <p className="page-subtitle">
                Escolha a localização, e siga o passo a passo:
              </p>
            </div>

            <div className="hero-panel__actions">
              {!sessaoAtiva && !carregando && (
                <Link to="/localizacoes">
                  <button>Escolher localizacao</button>
                </Link>
              )}

              {sessaoAtiva && !carregando && (
                <Link to={`/sessao/${sessaoAtiva.id}`}>
                  <button>Continuar sessao</button>
                </Link>
              )}

              <Link to="/historico">
                <button className="button-secondary">Ver historico</button>

              </Link>
            </div>
          </div>
        </section>

        {sessaoAtiva && !carregando && (
          <section className="card summary-card">
            <div className="summary-card__meta">
              <div>
                <span className="page-eyebrow">Sessao atual</span>
                <h2>Voce possui uma sessao em andamento</h2>
              </div>
              <StatusBadge status={sessaoAtiva.status} />
            </div>

            <p>
              Seu armario atual e{' '}
              <strong>{sessaoAtiva.armarios?.identificador || '-'}</strong>.
              Continue o fluxo antes de iniciar um novo uso.
            </p>

            <div className="page-actions">
              <Link to={`/sessao/${sessaoAtiva.id}`}>
                <button>Continuar sessao</button>
              </Link>
            </div>
          </section>
        )}
      </div>
    </Layout>
  );
}

export default Home;

import { useEffect, useState } from 'react';
import { Link, useNavigate, useParams } from 'react-router-dom';

import Layout from '../components/Layout';
import SessaoStatusCard from '../components/SessaoStatusCard';
import { obterUsuarioAtual } from '../services/authService';
import {
  buscarSessaoPorId,
  buscarUltimoComandoBiometrico,
  buscarUltimoComandoFalhoDaSessao,
  confirmarDeposito,
  confirmarFinalizacao,
  listarComandosRecentesDaSessao,
  reconciliarFluxo,
  solicitarEncerramento,
  tentarNovamenteAbertura,
  tentarNovamenteBiometria,
} from '../services/sessionService';

function Sessao() {
  const { sessaoId } = useParams();
  const navigate = useNavigate();

  const [sessao, setSessao] = useState(null);
  const [comandosRecentes, setComandosRecentes] = useState([]);
  const [comandoBiometrico, setComandoBiometrico] = useState(null);
  const [ultimoComandoFalho, setUltimoComandoFalho] = useState(null);
  const [carregando, setCarregando] = useState(true);
  const [processando, setProcessando] = useState(false);
  const [erro, setErro] = useState('');

  async function safeReconciliarFluxo() {
    try {
      await reconciliarFluxo();
    } catch (error) {
      console.error('Erro ao reconciliar fluxo da sessão:', error);
    }
  }

  async function carregarSessao(opcoes = {}) {
    try {
      setErro('');

      if (opcoes.reconciliar) {
        await safeReconciliarFluxo();
      }

      const [dadosSessao, comandos, comandoBiometria, comandoFalho] = await Promise.all([
        buscarSessaoPorId(sessaoId),
        listarComandosRecentesDaSessao(sessaoId, 20),
        buscarUltimoComandoBiometrico(sessaoId),
        buscarUltimoComandoFalhoDaSessao(sessaoId),
      ]);

      setSessao(dadosSessao);
      setComandosRecentes(comandos);
      setComandoBiometrico(comandoBiometria);
      setUltimoComandoFalho(comandoFalho);
    } catch (error) {
      console.error(error);
      setErro('Não foi possivel carregar a sessão.');
    } finally {
      setCarregando(false);
    }
  }

  useEffect(() => {
    carregarSessao({ reconciliar: true });

    const intervalo = setInterval(() => {
      carregarSessao({ reconciliar: true });
    }, 3000);

    return () => clearInterval(intervalo);
  }, [sessaoId]);

  async function executarAcao(tipo) {
    if (tipo === 'voltar_home') {
      navigate('/home');
      return;
    }

    try {
      setProcessando(true);
      setErro('');

      const usuario = await obterUsuarioAtual();

      if (!usuario) {
        navigate('/login');
        return;
      }

      if (tipo === 'confirmar_deposito') {
        await confirmarDeposito(usuario.id, sessaoId);
        await safeReconciliarFluxo();
      }

      if (tipo === 'solicitar_encerramento') {
        await solicitarEncerramento(usuario.id, sessaoId);
        await safeReconciliarFluxo();
      }

      if (tipo === 'confirmar_finalizacao') {
        await confirmarFinalizacao(usuario.id, sessaoId);
        await safeReconciliarFluxo();
      }

      if (tipo === 'tentar_novamente_abertura') {
        await tentarNovamenteAbertura(usuario.id, sessaoId);
        await safeReconciliarFluxo();
      }

      if (tipo === 'tentar_novamente_biometria') {
        await tentarNovamenteBiometria(usuario.id, sessaoId);
        await safeReconciliarFluxo();
      }

      await carregarSessao({ reconciliar: true });
    } catch (error) {
      console.error(error);
      setErro(error.message || 'Nao foi possivel executar a acao.');
    } finally {
      setProcessando(false);
    }
  }

  if (carregando) {
    return (
      <Layout>
        <div className="page-stack">
          <div className="card empty-state">
            <h2>Carregando sessao...</h2>
            <p>Estamos atualizando o andamento do seu armario.</p>
          </div>
        </div>
      </Layout>
    );
  }

  if (!sessao) {
    return (
      <Layout>
        <div className="page-stack">
          <div className="card empty-state">
            <h2>Sessao nao encontrada</h2>
            <p>Ela pode ter sido encerrada ou nao estar mais disponivel.</p>
            <Link className="pill-link" to="/home">
              Voltar para inicio
            </Link>
          </div>
        </div>
      </Layout>
    );
  }

  return (
    <Layout>
      <div className="page-stack">
        <div className="page-header">
          <span className="page-eyebrow">Sua jornada no armario</span>
          <h1>Sessao atual</h1>
          <p className="page-subtitle">
            O fluxo abaixo mostra a etapa atual e quais acoes estao
            disponiveis para concluir sua sessao com seguranca.
          </p>
        </div>

        {erro && <div className="feedback feedback--error">{erro}</div>}

        <SessaoStatusCard
          sessao={sessao}
          armario={sessao.armarios}
          comandoBiometrico={comandoBiometrico}
          comandosRecentes={comandosRecentes}
          ultimoComandoFalho={ultimoComandoFalho}
          processando={processando}
          onAction={executarAcao}
        />
      </div>
    </Layout>
  );
}

export default Sessao;

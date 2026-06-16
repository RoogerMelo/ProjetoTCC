import { useState } from 'react';
import { useNavigate } from 'react-router-dom';

import StatusBadge from './StatusBadge';
import { obterUsuarioAtual } from '../services/authService';
import { criarSolicitacaoUso } from '../services/sessionService';

function ArmarioCard({ armario, localizacao }) {
  const navigate = useNavigate();

  const [carregando, setCarregando] = useState(false);
  const [erro, setErro] = useState('');

  const disponivel = armario.status === 'disponivel';

  async function handleUsarAgora() {
    try {
      setCarregando(true);
      setErro('');

      const usuario = await obterUsuarioAtual();

      if (!usuario) {
        navigate('/login');
        return;
      }

      const resultado = await criarSolicitacaoUso(usuario.id, armario.id);

      const sessaoId =
        resultado?.sessao_id ||
        resultado?.id ||
        resultado?.[0]?.sessao_id ||
        resultado?.[0]?.id;

      if (!sessaoId) {
        console.log('Retorno da RPC criar_solicitacao_uso:', resultado);
        throw new Error('A RPC nao retornou o ID da sessao.');
      }

      navigate(`/sessao/${sessaoId}`);
    } catch (error) {
      console.error(error);
      setErro(error.message || 'Nao foi possivel iniciar o uso do armario.');
    } finally {
      setCarregando(false);
    }
  }

  return (
    <article className="card locker-card">
      <div className="page-header" style={{ marginBottom: 0 }}>
        <span className="page-eyebrow">Armario</span>
        <h2>{armario.identificador}</h2>
      </div>

      {localizacao?.nome && (
        <p>{localizacao.nome}</p>
      )}

      <div className="locker-card__meta">
        <p>
          <strong>Status:</strong>{' '}
          <StatusBadge status={armario.status} />
        </p>

        <p>
          <strong>Porta:</strong>{' '}
          <StatusBadge status={armario.estado_fisico} />
        </p>
      </div>

      {erro && <p className="feedback feedback--error">{erro}</p>}

      <div className="locker-card__footer">
        <span className="page-eyebrow">
          {disponivel ? 'Disponivel para uso imediato' : 'Aguardando liberacao'}
        </span>

        <button
          onClick={handleUsarAgora}
          disabled={!disponivel || carregando}
        >
          {carregando
            ? 'Solicitando...'
            : disponivel
              ? 'Usar agora'
              : 'Indisponivel'}
        </button>
      </div>
    </article>
  );
}

export default ArmarioCard;

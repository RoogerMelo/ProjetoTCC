import { useEffect, useState } from 'react';
import { Link, useParams } from 'react-router-dom';

import Layout from '../components/Layout';
import ArmarioCard from '../components/ArmarioCard';
import {
  buscarLocalizacaoPorId,
  listarArmariosPorLocalizacao,
} from '../services/lockerService';

function Armarios() {
  const { localizacaoId } = useParams();

  const [localizacao, setLocalizacao] = useState(null);
  const [armarios, setArmarios] = useState([]);
  const [carregando, setCarregando] = useState(true);
  const [erro, setErro] = useState('');

  useEffect(() => {
    async function carregarDados() {
      try {
        setCarregando(true);
        setErro('');

        const [dadosLocalizacao, dadosArmarios] = await Promise.all([
          buscarLocalizacaoPorId(localizacaoId),
          listarArmariosPorLocalizacao(localizacaoId),
        ]);

        setLocalizacao(dadosLocalizacao);
        setArmarios(dadosArmarios);
      } catch (error) {
        console.error(error);
        setErro('Nao foi possivel carregar os armarios desta localizacao.');
      } finally {
        setCarregando(false);
      }
    }

    carregarDados();
  }, [localizacaoId]);

  return (
    <Layout>
      <div className="page-stack">
        <Link className="section-link" to="/localizacoes">
          Voltar para localizacoes
        </Link>

        <header className="page-header">
          <span className="page-eyebrow">Armarios</span>
          <h1>Escolha um armario</h1>

          {localizacao && (
            <p className="page-subtitle">
              {localizacao.nome}
              {localizacao.endereco ? ` - ${localizacao.endereco}` : ''}
              {localizacao.cidade ? ` - ${localizacao.cidade}` : ''}
              {localizacao.estado ? `/${localizacao.estado}` : ''}
            </p>
          )}
        </header>

        {carregando && <p>Carregando armarios...</p>}
        {erro && <p className="feedback feedback--error">{erro}</p>}

        {!carregando && !erro && armarios.length === 0 && (
          <div className="card empty-state">
            Nenhum armario cadastrado nesta localizacao.
          </div>
        )}

        {!carregando && !erro && (
          <div className="grid-cards">
            {armarios.map((armario) => (
              <ArmarioCard
                key={armario.id}
                armario={armario}
                localizacao={localizacao}
              />
            ))}
          </div>
        )}
      </div>
    </Layout>
  );
}

export default Armarios;

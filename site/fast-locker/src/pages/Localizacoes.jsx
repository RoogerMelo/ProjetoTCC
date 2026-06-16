import { useEffect, useState } from 'react';
import Layout from '../components/Layout';
import LocalizacaoCard from '../components/LocalizacaoCard';
import { listarLocalizacoes } from '../services/lockerService';

function Localizacoes() {
  const [localizacoes, setLocalizacoes] = useState([]);
  const [carregando, setCarregando] = useState(true);
  const [erro, setErro] = useState('');

  useEffect(() => {
    async function carregarLocalizacoes() {
      try {
        setCarregando(true);
        setErro('');

        const dados = await listarLocalizacoes();
        setLocalizacoes(dados);
      } catch (error) {
        console.error(error);
        setErro('Nao foi possivel carregar as localizacoes.');
      } finally {
        setCarregando(false);
      }
    }

    carregarLocalizacoes();
  }, []);

  return (
    <Layout>
      <div className="page-stack">
        <header className="page-header">
          <h1>Localizacoes</h1>
        </header>

        {carregando && <p>Carregando localizacoes...</p>}
        {erro && <p className="feedback feedback--error">{erro}</p>}

        {!carregando && !erro && localizacoes.length === 0 && (
          <div className="card empty-state">
            Nenhuma localizacao disponivel no momento.
          </div>
        )}

        {!carregando && !erro && (
          <div className="grid-cards">
            {localizacoes.map((localizacao) => (
              <LocalizacaoCard
                key={localizacao.id}
                localizacao={localizacao}
              />
            ))}
          </div>
        )}
      </div>
    </Layout>
  );
}

export default Localizacoes;

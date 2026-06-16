import { useNavigate } from 'react-router-dom';

function LocalizacaoCard({ localizacao }) {
  const navigate = useNavigate();

  function handleSelecionar() {
    navigate(`/localizacoes/${localizacao.id}/armarios`);
  }

  return (
    <article className="card location-card">
      <div className="page-header" style={{ marginBottom: 0 }}>
        <span className="page-eyebrow">Localizacao</span>
        <h2>{localizacao.nome}</h2>
      </div>

      {localizacao.descricao && (
        <p>{localizacao.descricao}</p>
      )}

      <div className="location-card__meta">
        <p>
          {localizacao.endereco}
          {localizacao.cidade && ` - ${localizacao.cidade}`}
          {localizacao.estado && `/${localizacao.estado}`}
        </p>

        {localizacao.cep && <p>CEP: {localizacao.cep}</p>}
      </div>

      <div className="location-card__footer">
        <span className="page-eyebrow">Pronto para escolher</span>
        <button onClick={handleSelecionar}>Ver armarios</button>
      </div>
    </article>
  );
}

export default LocalizacaoCard;

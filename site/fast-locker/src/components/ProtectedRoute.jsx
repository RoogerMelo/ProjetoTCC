import { useEffect, useState } from 'react';
import { Navigate } from 'react-router-dom';
import { obterSessaoAtual } from '../services/authService';

function ProtectedRoute({ children }) {
  const [carregando, setCarregando] = useState(true);
  const [autenticado, setAutenticado] = useState(false);

  useEffect(() => {
    async function verificarSessao() {
      const sessao = await obterSessaoAtual();

      setAutenticado(!!sessao);
      setCarregando(false);
    }

    verificarSessao();
  }, []);

  if (carregando) {
    return <p style={{ padding: 24 }}>Carregando...</p>;
  }

  if (!autenticado) {
    return <Navigate to="/login" replace />;
  }

  return children;
}

export default ProtectedRoute;
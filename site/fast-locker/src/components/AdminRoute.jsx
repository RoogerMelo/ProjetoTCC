import { useEffect, useState } from 'react';
import { Navigate } from 'react-router-dom';
import { obterSessaoAtual, obterPerfilUsuario } from '../services/authService';

function AdminRoute({ children }) {
  const [carregando, setCarregando] = useState(true);
  const [autenticado, setAutenticado] = useState(false);
  const [admin, setAdmin] = useState(false);

  useEffect(() => {
    async function verificarPermissao() {
      try {
        const sessao = await obterSessaoAtual();

        if (!sessao) {
          setAutenticado(false);
          setAdmin(false);
          setCarregando(false);
          return;
        }

        const perfil = await obterPerfilUsuario();

        setAutenticado(true);
        setAdmin(perfil?.perfil === 'admin');
      } catch (error) {
        console.error(error);
        setAutenticado(false);
        setAdmin(false);
      } finally {
        setCarregando(false);
      }
    }

    verificarPermissao();
  }, []);

  if (carregando) {
    return <p style={{ padding: 24 }}>Verificando permissão...</p>;
  }

  if (!autenticado) {
    return <Navigate to="/login" replace />;
  }

  if (!admin) {
    return <Navigate to="/home" replace />;
  }

  return children;
}

export default AdminRoute;
import { useEffect, useState } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import BrandLockup from './BrandLockup';
import {
  logout,
  obterPerfilUsuario,
  obterSessaoAtual,
} from '../services/authService';

function Navbar() {
  const navigate = useNavigate();
  const [ehAdmin, setEhAdmin] = useState(false);

  useEffect(() => {
    async function carregarPerfil() {
      try {
        const sessao = await obterSessaoAtual();

        if (!sessao) {
          setEhAdmin(false);
          return;
        }

        const perfil = await obterPerfilUsuario();
        setEhAdmin(perfil?.perfil === 'admin');
      } catch (error) {
        console.error('Erro ao carregar perfil do navbar:', error);
        setEhAdmin(false);
      }
    }

    carregarPerfil();
  }, []);

  async function handleLogout() {
    try {
      await logout();
      setEhAdmin(false);
      navigate('/login');
    } catch (error) {
      console.error('Erro ao sair:', error);
    }
  }

  return (
    <nav className="topbar">
      <div className="topbar__inner">
        <Link className="topbar__brand" to="/home" aria-label="Ir para a home">
          <BrandLockup size="md" tagline="" />
        </Link>

        <div className="topbar__links">
          <Link className="nav-link" to="/home">Inicio</Link>
          <Link className="nav-link" to="/localizacoes">Localizacoes</Link>
          <Link className="nav-link" to="/historico">Historico</Link>
          {ehAdmin && <Link className="nav-link" to="/admin">Admin</Link>}
        </div>

        <div className="topbar__actions">
          <button className="topbar__button button-secondary" onClick={handleLogout}>
            Sair
          </button>
        </div>
      </div>
    </nav>
  );
}

export default Navbar;

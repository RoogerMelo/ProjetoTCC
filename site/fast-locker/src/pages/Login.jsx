import { useState } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import Layout from '../components/Layout';
import BrandLockup from '../components/BrandLockup';
import { login } from '../services/authService';

function Login() {
  const navigate = useNavigate();

  const [email, setEmail] = useState('');
  const [senha, setSenha] = useState('');
  const [carregando, setCarregando] = useState(false);
  const [erro, setErro] = useState('');

  async function handleSubmit(event) {
    event.preventDefault();

    setErro('');
    setCarregando(true);

    try {
      await login(email, senha);
      navigate('/home');
    } catch (error) {
      console.error(error);
      setErro('Nao foi possivel fazer login. Verifique e-mail e senha.');
    } finally {
      setCarregando(false);
    }
  }

  return (
    <Layout>
      <div className="auth-shell">
        <section className="auth-card panel">
          <div className="auth-card__brand">
            <BrandLockup
              size="lg"
              variant="light"
            />

            <div className="page-stack">
              <div className="page-header">
                <span className="page-eyebrow page-eyebrow--inverse">
                  Bem-vindo
                </span>
                <h1>Entre na sua conta</h1>
                <p>
                </p>
              </div>

              <p>
              </p>
            </div>
          </div>

          <div className="auth-card__form">
            <div className="page-header">
              <span className="page-eyebrow">Acesso</span>
              <h2>Login</h2>
              <p className="page-subtitle">
                Use seu e-mail cadastrado para entrar no sistema.
              </p>
            </div>

            <form className="auth-form" onSubmit={handleSubmit}>
              <div className="form-row">
                <label htmlFor="email">E-mail</label>
                <input
                  id="email"
                  type="email"
                  value={email}
                  onChange={(event) => setEmail(event.target.value)}
                  placeholder="voce@exemplo.com"
                  required
                />
              </div>

              <div className="form-row">
                <label htmlFor="senha">Senha</label>
                <input
                  id="senha"
                  type="password"
                  value={senha}
                  onChange={(event) => setSenha(event.target.value)}
                  placeholder="Digite sua senha"
                  required
                />
              </div>

              {erro && <p className="feedback feedback--error">{erro}</p>}

              <div className="form-actions">
                <button type="submit" disabled={carregando}>
                  {carregando ? 'Entrando...' : 'Entrar'}
                </button>
              </div>
            </form>

            <p>
              Não tem conta?{' '}
              <Link className="pill-link" to="/cadastro">
                Criar cadastro
              </Link>
            </p>
          </div>
        </section>
      </div>
    </Layout>
  );
}

export default Login;

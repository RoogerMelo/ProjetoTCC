import { useState } from 'react';
import { Link, useNavigate } from 'react-router-dom';
import Layout from '../components/Layout';
import BrandLockup from '../components/BrandLockup';
import { cadastro } from '../services/authService';

function Cadastro() {
  const navigate = useNavigate();

  const [nome, setNome] = useState('');
  const [telefone, setTelefone] = useState('');
  const [email, setEmail] = useState('');
  const [senha, setSenha] = useState('');
  const [confirmarSenha, setConfirmarSenha] = useState('');
  const [carregando, setCarregando] = useState(false);
  const [erro, setErro] = useState('');
  const [mensagem, setMensagem] = useState('');

  async function handleSubmit(event) {
    event.preventDefault();

    setErro('');
    setMensagem('');

    if (!nome.trim()) {
      setErro('Informe seu nome.');
      return;
    }

    if (!email.trim()) {
      setErro('Informe seu e-mail.');
      return;
    }

    if (senha !== confirmarSenha) {
      setErro('As senhas nao sao iguais.');
      return;
    }

    if (senha.length < 6) {
      setErro('A senha precisa ter pelo menos 6 caracteres.');
      return;
    }

    setCarregando(true);

    try {
      await cadastro(email, senha, nome, telefone);
      setMensagem('Cadastro criado com sucesso. Redirecionando...');

      setTimeout(() => {
        navigate('/login');
      }, 1500);
    } catch (error) {
      console.error(error);
      setErro('Nao foi possivel criar o cadastro. Verifique os dados e tente novamente.');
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
              size="sz"
              variant="light"
            />

            <div className="page-stack">
              <div className="page-header">
                <span className="page-eyebrow page-eyebrow--inverse">
                  Novo acesso
                </span>
                <h1>Crie sua conta</h1>
                <p>
                </p>
              </div>
              <p>
              </p>
            </div>
          </div>

          <div className="auth-card__form">
            <div className="page-header">
              <span className="page-eyebrow">Cadastro</span>
              <h2>Criar conta</h2>
              <p className="page-subtitle">
                Preencha os dados abaixo para concluir seu acesso.
              </p>
            </div>

            <form className="auth-form" onSubmit={handleSubmit}>
              <div className="form-row">
                <label htmlFor="nome">Nome</label>
                <input
                  id="nome"
                  type="text"
                  value={nome}
                  onChange={(event) => setNome(event.target.value)}
                  required
                />
              </div>

              <div className="form-row">
                <label htmlFor="telefone">Telefone</label>
                <input
                  id="telefone"
                  type="tel"
                  value={telefone}
                  onChange={(event) => setTelefone(event.target.value)}
                  placeholder="Opcional"
                />
              </div>

              <div className="form-row">
                <label htmlFor="email">E-mail</label>
                <input
                  id="email"
                  type="email"
                  value={email}
                  onChange={(event) => setEmail(event.target.value)}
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
                  required
                />
              </div>

              <div className="form-row">
                <label htmlFor="confirmarSenha">Confirmar senha</label>
                <input
                  id="confirmarSenha"
                  type="password"
                  value={confirmarSenha}
                  onChange={(event) => setConfirmarSenha(event.target.value)}
                  required
                />
              </div>

              {erro && <p className="feedback feedback--error">{erro}</p>}
              {mensagem && <p className="feedback feedback--success">{mensagem}</p>}

              <div className="form-actions">
                <button type="submit" disabled={carregando}>
                  {carregando ? 'Cadastrando...' : 'Criar conta'}
                </button>
              </div>
            </form>

            <p>
              Ja tem conta?{' '}
              <Link className="pill-link" to="/login">
                Entrar
              </Link>
            </p>
          </div>
        </section>
      </div>
    </Layout>
  );
}

export default Cadastro;

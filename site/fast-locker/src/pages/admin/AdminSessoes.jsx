import { useEffect, useState } from 'react';

import Layout from '../../components/Layout';
import AdminTable from '../../components/AdminTable';
import StatusBadge from '../../components/StatusBadge';
import { adminCancelarSessao, listarAdminSessoes } from '../../services/adminService';

const TERMINAL_STATUSES = ['finalizada', 'cancelada', 'falha'];

function AdminSessoes() {
  const [dados, setDados] = useState([]);
  const [erro, setErro] = useState('');
  const [mensagem, setMensagem] = useState('');
  const [carregando, setCarregando] = useState(true);
  const [processandoId, setProcessandoId] = useState(null);

  async function carregar() {
    try {
      setErro('');
      const resultado = await listarAdminSessoes();
      setDados(resultado);
    } catch (error) {
      console.error(error);
      setErro('Erro ao carregar sessoes.');
    } finally {
      setCarregando(false);
    }
  }

  useEffect(() => {
    carregar();
  }, []);

  async function handleCancelarSessao(sessao) {
    const motivo = window.prompt(
      `Informe o motivo para cancelar/liberar a sessao ${sessao.id}:`,
      'Liberacao manual pelo administrador',
    );

    if (motivo === null) {
      return;
    }

    try {
      setErro('');
      setMensagem('');
      setProcessandoId(sessao.id);

      await adminCancelarSessao(sessao.id, motivo);
      setMensagem('Sessao cancelada/liberada com sucesso.');
      await carregar();
    } catch (error) {
      console.error(error);
      setErro(error.message || 'Erro ao cancelar/liberar sessao.');
    } finally {
      setProcessandoId(null);
    }
  }

  const columns = [
    {
      key: 'usuario',
      label: 'Usuario',
      render: (item) => item.usuarios?.nome || item.usuarios?.email || '-',
    },
    { key: 'id', label: 'Sessao ID' },
    { key: 'armario_id', label: 'Armario ID' },
    {
      key: 'armario',
      label: 'Armario',
      render: (item) => item.armarios?.identificador || '-',
    },
    {
      key: 'status',
      label: 'Status',
      render: (item) => <StatusBadge status={item.status} />,
    },
    { key: 'ciclos_tentar_novamente', label: 'Tentativas' },
    {
      key: 'criado_em',
      label: 'Criado em',
      render: (item) => new Date(item.criado_em).toLocaleString('pt-BR'),
    },
    {
      key: 'acoes',
      label: 'Acoes',
      render: (item) => {
        if (TERMINAL_STATUSES.includes(item.status)) {
          return '-';
        }

        return (
          <button
            type="button"
            className="button-danger button-inline"
            disabled={processandoId === item.id}
            onClick={() => handleCancelarSessao(item)}
          >
            {processandoId === item.id
              ? 'Cancelando...'
              : 'Cancelar/liberar sessao'}
          </button>
        );
      },
    },
  ];

  return (
    <Layout>
      <div className="page-stack admin-shell">
        <div className="page-header">
          <span className="page-eyebrow">Operacao assistida</span>
          <h1>Admin - Sessoes</h1>
          <p className="page-subtitle">
          </p>
        </div>

        {erro && <div className="feedback feedback--error">{erro}</div>}
        {mensagem && <div className="feedback feedback--success">{mensagem}</div>}

        <section className="card admin-table-card">
          <div className="page-header">
            <span className="page-eyebrow">Acompanhamento</span>
            <h2>Sessoes registradas</h2>
          </div>

          {carregando && <p>Carregando...</p>}
          {!carregando && !erro && <AdminTable columns={columns} data={dados} />}
        </section>
      </div>
    </Layout>
  );
}

export default AdminSessoes;

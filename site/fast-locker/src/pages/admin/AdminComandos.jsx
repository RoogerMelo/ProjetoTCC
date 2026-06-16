import { useEffect, useState } from 'react';

import Layout from '../../components/Layout';
import AdminTable from '../../components/AdminTable';
import StatusBadge from '../../components/StatusBadge';
import { listarAdminComandos } from '../../services/adminService';

function resumirJson(valor) {
  if (!valor) {
    return '-';
  }

  try {
    const texto = typeof valor === 'string' ? valor : JSON.stringify(valor);
    return texto.length > 80 ? `${texto.slice(0, 80)}...` : texto;
  } catch (error) {
    console.error('Erro ao resumir JSON de comando:', error);
    return '[json]';
  }
}

function AdminComandos() {
  const [dados, setDados] = useState([]);
  const [erro, setErro] = useState('');
  const [carregando, setCarregando] = useState(true);

  useEffect(() => {
    async function carregar() {
      try {
        const resultado = await listarAdminComandos();
        setDados(resultado);
      } catch (error) {
        console.error(error);
        setErro('Erro ao carregar comandos.');
      } finally {
        setCarregando(false);
      }
    }

    carregar();
  }, []);

  const columns = [
    { key: 'tipo', label: 'Tipo' },
    {
      key: 'status',
      label: 'Status',
      render: (item) => <StatusBadge status={item.status} />,
    },
    { key: 'sessao_id', label: 'Sessao ID' },
    { key: 'armario_id', label: 'Armario ID' },
    { key: 'dispositivo_id', label: 'Dispositivo ID' },
    {
      key: 'armario',
      label: 'Armario',
      render: (item) => item.armarios?.identificador || '-',
    },
    {
      key: 'dispositivo',
      label: 'Dispositivo',
      render: (item) => item.dispositivos?.identificador || '-',
    },
    {
      key: 'tentativas',
      label: 'Tentativas',
      render: (item) => `${item.tentativas}/${item.max_tentativas}`,
    },
    { key: 'mensagem_erro', label: 'Erro' },
    {
      key: 'payload',
      label: 'Payload',
      render: (item) => resumirJson(item.payload),
    },
    {
      key: 'diagnostico',
      label: 'Diagnostico',
      render: (item) => resumirJson(item.diagnostico),
    },
    {
      key: 'criado_em',
      label: 'Criado em',
      render: (item) =>
        item.criado_em ? new Date(item.criado_em).toLocaleString('pt-BR') : '-',
    },
    {
      key: 'atualizado_em',
      label: 'Atualizado em',
      render: (item) =>
        item.atualizado_em ? new Date(item.atualizado_em).toLocaleString('pt-BR') : '-',
    },
    {
      key: 'executado_em',
      label: 'Executado em',
      render: (item) =>
        item.executado_em ? new Date(item.executado_em).toLocaleString('pt-BR') : '-',
    },
  ];

  return (
    <Layout>
      <div className="page-stack admin-shell">
        <div className="page-header">
          <span className="page-eyebrow">Diagnostico operacional</span>
          <h1>Admin - Comandos</h1>
          <p className="page-subtitle">
          </p>
        </div>

        {erro && <div className="feedback feedback--error">{erro}</div>}

        <section className="card admin-table-card">
          <div className="page-header">
            <span className="page-eyebrow">Fila e historico</span>
            <h2>Comandos registrados</h2>
          </div>

          {carregando && <p>Carregando...</p>}
          {!carregando && !erro && <AdminTable columns={columns} data={dados} />}
        </section>
      </div>
    </Layout>
  );
}

export default AdminComandos;

import { useEffect, useState } from 'react';

import Layout from '../../components/Layout';
import AdminTable from '../../components/AdminTable';
import { listarAdminEventos } from '../../services/adminService';

function AdminEventos() {
  const [dados, setDados] = useState([]);
  const [erro, setErro] = useState('');
  const [carregando, setCarregando] = useState(true);

  useEffect(() => {
    async function carregar() {
      try {
        const resultado = await listarAdminEventos();
        setDados(resultado);
      } catch (error) {
        console.error(error);
        setErro('Erro ao carregar eventos.');
      } finally {
        setCarregando(false);
      }
    }

    carregar();
  }, []);

  const columns = [
    { key: 'tipo', label: 'Tipo' },
    { key: 'origem', label: 'Origem' },
    { key: 'descricao', label: 'Descricao' },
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
      key: 'criado_em',
      label: 'Criado em',
      render: (item) =>
        item.criado_em ? new Date(item.criado_em).toLocaleString('pt-BR') : '-',
    },
  ];

  return (
    <Layout>
      <div className="page-stack admin-shell">
        <div className="page-header">
          <span className="page-eyebrow">Auditoria tecnica</span>
          <h1>Admin - Eventos e diagnostico</h1>
          <p className="page-subtitle">
          </p>
        </div>

        {erro && <div className="feedback feedback--error">{erro}</div>}

        <section className="card admin-table-card">
          <div className="page-header">
            <span className="page-eyebrow">Linha do tempo</span>
            <h2>Eventos registrados</h2>
          </div>

          {carregando && <p>Carregando...</p>}
          {!carregando && !erro && <AdminTable columns={columns} data={dados} />}
        </section>
      </div>
    </Layout>
  );
}

export default AdminEventos;

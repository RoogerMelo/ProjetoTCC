import { useEffect, useState } from 'react';

import Layout from '../../components/Layout';
import AdminTable from '../../components/AdminTable';
import StatusBadge from '../../components/StatusBadge';
import {
  cadastrarDispositivo,
  listarAdminDispositivos,
  listarAdminLocalizacoes,
} from '../../services/adminService';

function AdminDispositivos() {
  const [dados, setDados] = useState([]);
  const [localizacoes, setLocalizacoes] = useState([]);
  const [localizacaoId, setLocalizacaoId] = useState('');
  const [identificador, setIdentificador] = useState('');
  const [macId, setMacId] = useState('');
  const [versaoFirmware, setVersaoFirmware] = useState('');
  const [erro, setErro] = useState('');
  const [mensagem, setMensagem] = useState('');
  const [carregando, setCarregando] = useState(true);
  const [salvando, setSalvando] = useState(false);

  async function carregarDados() {
    try {
      setErro('');

      const [dispositivos, locais] = await Promise.all([
        listarAdminDispositivos(),
        listarAdminLocalizacoes(),
      ]);

      setDados(dispositivos);
      setLocalizacoes(locais);
    } catch (error) {
      console.error(error);
      setErro('Erro ao carregar dispositivos.');
    } finally {
      setCarregando(false);
    }
  }

  useEffect(() => {
    carregarDados();
  }, []);

  async function handleCadastrar(event) {
    event.preventDefault();

    setErro('');
    setMensagem('');

    if (!localizacaoId) {
      setErro('Selecione uma localizacao.');
      return;
    }

    if (!identificador.trim()) {
      setErro('Informe o identificador do dispositivo.');
      return;
    }

    try {
      setSalvando(true);

      await cadastrarDispositivo({
        localizacaoId,
        identificador,
        macId,
        versaoFirmware,
      });

      setMensagem('Dispositivo cadastrado com sucesso.');
      setLocalizacaoId('');
      setIdentificador('');
      setMacId('');
      setVersaoFirmware('');

      await carregarDados();
    } catch (error) {
      console.error(error);
      setErro(error.message || 'Erro ao cadastrar dispositivo.');
    } finally {
      setSalvando(false);
    }
  }

  const columns = [
    { key: 'identificador', label: 'Dispositivo' },
    { key: 'mac_id', label: 'MAC ID' },
    { key: 'tipo', label: 'Tipo' },
    { key: 'localizacao_id', label: 'Localizacao ID' },
    {
      key: 'localizacao',
      label: 'Localizacao',
      render: (item) => item.localizacoes?.nome || '-',
    },
    {
      key: 'status',
      label: 'Status',
      render: (item) => <StatusBadge status={item.status} />,
    },
    { key: 'rssi', label: 'RSSI' },
    { key: 'versao_firmware', label: 'Firmware' },
    {
      key: 'ultimo_contato_em',
      label: 'Ultimo contato',
      render: (item) =>
        item.ultimo_contato_em
          ? new Date(item.ultimo_contato_em).toLocaleString('pt-BR')
          : '-',
    },
  ];

  return (
    <Layout>
      <div className="page-stack admin-shell">
        <div className="page-header">
          <span className="page-eyebrow">Infraestrutura</span>
          <h1>Admin - Dispositivos</h1>
          <p className="page-subtitle">
            
          </p>
        </div>

        <section className="card admin-form-card">
          <div className="page-header">
            <span className="page-eyebrow">Novo controlador</span>
            <h2>Cadastrar dispositivo</h2>
          </div>

          <form className="admin-form" onSubmit={handleCadastrar}>
            <div className="admin-form__grid">
              <div>
                <label htmlFor="dispositivo-localizacao">Localizacao</label>
                <select
                  id="dispositivo-localizacao"
                  value={localizacaoId}
                  onChange={(event) => setLocalizacaoId(event.target.value)}
                  required
                >
                  <option value="">Selecione uma localizacao</option>
                  {localizacoes.map((localizacao) => (
                    <option key={localizacao.id} value={localizacao.id}>
                      {localizacao.nome}
                      {localizacao.cidade ? ` - ${localizacao.cidade}` : ''}
                      {localizacao.estado ? `/${localizacao.estado}` : ''}
                    </option>
                  ))}
                </select>
              </div>

              <div>
                <label htmlFor="dispositivo-identificador">Identificador</label>
                <input
                  id="dispositivo-identificador"
                  type="text"
                  value={identificador}
                  onChange={(event) => setIdentificador(event.target.value)}
                  placeholder="Ex: ESP32-LOCKER-01"
                  required
                />
              </div>

              <div>
                <label htmlFor="dispositivo-mac">MAC ID</label>
                <input
                  id="dispositivo-mac"
                  type="text"
                  value={macId}
                  onChange={(event) => setMacId(event.target.value)}
                  placeholder="Ex: A0:B1:C2:D3:E4:F5"
                />
              </div>

              <div>
                <label htmlFor="dispositivo-firmware">Versao do firmware</label>
                <input
                  id="dispositivo-firmware"
                  type="text"
                  value={versaoFirmware}
                  onChange={(event) => setVersaoFirmware(event.target.value)}
                  placeholder="Ex: 1.0.0"
                />
              </div>
            </div>

            {erro && <div className="feedback feedback--error">{erro}</div>}
            {mensagem && <div className="feedback feedback--success">{mensagem}</div>}

            <div className="page-actions">
              <button type="submit" disabled={salvando}>
                {salvando ? 'Cadastrando...' : 'Cadastrar dispositivo'}
              </button>
            </div>
          </form>
        </section>

        <section className="card admin-table-card">
          <div className="page-header">
            <span className="page-eyebrow">Monitoramento</span>
            <h2>Dispositivos cadastrados</h2>
          </div>

          {carregando && <p>Carregando...</p>}
          {!carregando && !erro && <AdminTable columns={columns} data={dados} />}
        </section>
      </div>
    </Layout>
  );
}

export default AdminDispositivos;

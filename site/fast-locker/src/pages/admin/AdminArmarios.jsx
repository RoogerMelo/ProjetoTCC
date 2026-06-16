import { useEffect, useState } from 'react';

import Layout from '../../components/Layout';
import AdminTable from '../../components/AdminTable';
import StatusBadge from '../../components/StatusBadge';
import {
  ARMARIO_STATUS_OPTIONS,
  ESTADO_FISICO_OPTIONS,
  getStatusLabel,
} from '../../constants/statusLabels';
import {
  atualizarArmario,
  cadastrarArmario,
  listarAdminArmarios,
  listarAdminDispositivos,
  listarAdminLocalizacoes,
} from '../../services/adminService';

const INITIAL_FORM = {
  localizacaoId: '',
  identificador: '',
  dispositivoId: '',
  lockerLocalId: '1',
  status: 'disponivel',
  estadoFisico: 'fechado',
};

function AdminArmarios() {
  const [dados, setDados] = useState([]);
  const [dispositivos, setDispositivos] = useState([]);
  const [localizacoes, setLocalizacoes] = useState([]);
  const [form, setForm] = useState(INITIAL_FORM);
  const [editandoId, setEditandoId] = useState(null);
  const [erro, setErro] = useState('');
  const [mensagem, setMensagem] = useState('');
  const [carregando, setCarregando] = useState(true);
  const [salvando, setSalvando] = useState(false);

  async function carregarDados() {
    try {
      setErro('');

      const [armarios, locais, dispositivosLista] = await Promise.all([
        listarAdminArmarios(),
        listarAdminLocalizacoes(),
        listarAdminDispositivos(),
      ]);

      setDados(armarios);
      setLocalizacoes(locais);
      setDispositivos(dispositivosLista);
    } catch (error) {
      console.error(error);
      setErro('Erro ao carregar armarios.');
    } finally {
      setCarregando(false);
    }
  }

  useEffect(() => {
    carregarDados();
  }, []);

  function atualizarCampo(campo, valor) {
    setForm((estadoAtual) => ({
      ...estadoAtual,
      [campo]: valor,
    }));
  }

  function resetarFormulario() {
    setEditandoId(null);
    setForm(INITIAL_FORM);
  }

  function iniciarEdicao(armario) {
    setMensagem('');
    setErro('');
    setEditandoId(armario.id);
    setForm({
      localizacaoId: armario.localizacao_id || '',
      identificador: armario.identificador || '',
      dispositivoId: armario.dispositivo_id || '',
      lockerLocalId: String(armario.locker_local_id || '1'),
      status: armario.status || 'disponivel',
      estadoFisico: armario.estado_fisico || 'fechado',
    });
  }

  function cancelarEdicao() {
    resetarFormulario();
    setMensagem('');
    setErro('');
  }

  async function handleSubmit(event) {
    event.preventDefault();

    setErro('');
    setMensagem('');

    if (!form.localizacaoId) {
      setErro('Selecione uma localizacao.');
      return;
    }

    if (!form.identificador.trim()) {
      setErro('Informe o identificador do armario.');
      return;
    }

    if (!form.lockerLocalId) {
      setErro('Informe o locker local.');
      return;
    }

    try {
      setSalvando(true);

      const payload = {
        localizacaoId: form.localizacaoId,
        identificador: form.identificador.trim(),
        dispositivoId: form.dispositivoId || null,
        lockerLocalId: form.lockerLocalId,
        status: form.status,
        estadoFisico: form.estadoFisico,
      };

      if (editandoId) {
        await atualizarArmario(editandoId, payload);
        setMensagem('Armario atualizado com sucesso.');
      } else {
        await cadastrarArmario(payload);
        setMensagem('Armario cadastrado com sucesso.');
      }

      resetarFormulario();
      await carregarDados();
    } catch (error) {
      console.error(error);
      setErro(error.message || 'Erro ao salvar armario.');
    } finally {
      setSalvando(false);
    }
  }

  const columns = [
    { key: 'identificador', label: 'Armario' },
    {
      key: 'localizacao',
      label: 'Localizacao',
      render: (item) => item.localizacoes?.nome || '-',
    },
    {
      key: 'dispositivo',
      label: 'Dispositivo',
      render: (item) => item.dispositivos?.identificador || '-',
    },
    { key: 'locker_local_id', label: 'Locker local' },
    {
      key: 'status',
      label: 'Status',
      render: (item) => <StatusBadge status={item.status} />,
    },
    {
      key: 'estado_fisico',
      label: 'Estado fisico',
      render: (item) => <StatusBadge status={item.estado_fisico} />,
    },
    {
      key: 'acoes',
      label: 'Acoes',
      render: (item) => (
        <button type="button" className="button-secondary" onClick={() => iniciarEdicao(item)}>
          Editar
        </button>
      ),
    },
  ];

  return (
    <Layout>
      <div className="page-stack admin-shell">
        <div className="page-header">
          <span className="page-eyebrow">Gestao operacional</span>
          <h1>Admin - Armarios</h1>
          <p className="page-subtitle">
          </p>
        </div>

        <section className="card admin-form-card">
          <div className="page-header">
            <span className="page-eyebrow">{editandoId ? 'Edicao' : 'Novo cadastro'}</span>
            <h2>{editandoId ? 'Editar armario' : 'Cadastrar armario'}</h2>
            <p className="page-subtitle">
              Configure a localizacao, o dispositivo controlador e o locker local
              usado no hardware.
            </p>
          </div>

          <form className="admin-form" onSubmit={handleSubmit}>
            <div className="admin-form__grid">
              <div>
                <label htmlFor="armario-localizacao">Localizacao</label>
                <select
                  id="armario-localizacao"
                  value={form.localizacaoId}
                  onChange={(event) => atualizarCampo('localizacaoId', event.target.value)}
                  required
                >
                  <option value="">Selecione uma localizacao</option>
                  {localizacoes.map((localizacao) => (
                    <option key={localizacao.id} value={localizacao.id}>
                      {localizacao.nome}
                    </option>
                  ))}
                </select>
              </div>

              <div>
                <label htmlFor="armario-identificador">Identificador</label>
                <input
                  id="armario-identificador"
                  type="text"
                  value={form.identificador}
                  onChange={(event) => atualizarCampo('identificador', event.target.value)}
                  required
                />
              </div>

              <div>
                <label htmlFor="armario-dispositivo">Dispositivo controlador</label>
                <select
                  id="armario-dispositivo"
                  value={form.dispositivoId}
                  onChange={(event) => atualizarCampo('dispositivoId', event.target.value)}
                >
                  <option value="">Nenhum dispositivo</option>
                  {dispositivos.map((dispositivo) => (
                    <option key={dispositivo.id} value={dispositivo.id}>
                      {dispositivo.identificador}
                      {dispositivo.localizacoes?.nome
                        ? ` - ${dispositivo.localizacoes.nome}`
                        : ''}
                    </option>
                  ))}
                </select>
              </div>

              <div>
                <label htmlFor="armario-locker-local">Locker local</label>
                <select
                  id="armario-locker-local"
                  value={form.lockerLocalId}
                  onChange={(event) => atualizarCampo('lockerLocalId', event.target.value)}
                >
                  <option value="1">1</option>
                  <option value="2">2</option>
                </select>
              </div>

              <div>
                <label htmlFor="armario-status">Status</label>
                <select
                  id="armario-status"
                  value={form.status}
                  onChange={(event) => atualizarCampo('status', event.target.value)}
                >
                  {ARMARIO_STATUS_OPTIONS.map((status) => (
                    <option key={status} value={status}>
                      {getStatusLabel(status)}
                    </option>
                  ))}
                </select>
              </div>

              <div>
                <label htmlFor="armario-estado-fisico">Estado fisico</label>
                <select
                  id="armario-estado-fisico"
                  value={form.estadoFisico}
                  onChange={(event) => atualizarCampo('estadoFisico', event.target.value)}
                >
                  {ESTADO_FISICO_OPTIONS.map((status) => (
                    <option key={status} value={status}>
                      {getStatusLabel(status)}
                    </option>
                  ))}
                </select>
              </div>
            </div>

            {erro && <div className="feedback feedback--error">{erro}</div>}
            {mensagem && <div className="feedback feedback--success">{mensagem}</div>}

            <div className="page-actions">
              <button type="submit" disabled={salvando}>
                {salvando
                  ? 'Salvando...'
                  : editandoId
                    ? 'Salvar alteracoes'
                    : 'Cadastrar armario'}
              </button>

              {editandoId && (
                <button
                  type="button"
                  className="button-secondary"
                  onClick={cancelarEdicao}
                  disabled={salvando}
                >
                  Cancelar
                </button>
              )}
            </div>
          </form>
        </section>

        <section className="card admin-table-card">
          <div className="page-header">
            <span className="page-eyebrow">Inventario</span>
            <h2>Armarios cadastrados</h2>
          </div>

          {carregando && <p>Carregando...</p>}
          {!carregando && !erro && <AdminTable columns={columns} data={dados} />}
        </section>
      </div>
    </Layout>
  );
}

export default AdminArmarios;
